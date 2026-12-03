#include <zephyr/sys/util.h>
#include "mavlink_bridge.h"
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <string.h>
#include "stm32_config.h"
#include "telemetry.h"
#include "fc.h"

const struct device *uart_dev_local;
static mavlink_status_t mav_status = {0};
static uint32_t byte_counter = 0;

/* ---- Parameter storage ---- */
#define MAX_PARAMS 256
param_entry_t param_table[MAX_PARAMS];
uint16_t param_count = 0;
static uint8_t param_request_sent = 0;

/* ---- Global variables for heartbeat and arming ACK ---- */
uint64_t last_heartbeat_time = 0;
int mode_ack_received = 0;
int arm_ack_received = 0;

/* CRC-16 (MCRF4xx) – kept for legacy use */
static uint16_t crc16_mcrf4xx(const uint8_t *data, uint16_t len) {
    uint16_t crc = 0xFFFF;
    for (uint16_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (uint8_t j = 0; j < 8; j++) {
            if (crc & 1) crc = (crc >> 1) ^ 0x8408;
            else         crc >>= 1;
        }
    }
    return crc;
}

void mavlink_init(const struct device *uart_dev)
{
    uart_dev_local = uart_dev;
    memset(&mav_status, 0, sizeof(mav_status));
}

/* ---------- Packet sending using MAVLink library ---------- */
void send_heartbeat(void) {
    mavlink_message_t msg;
    mavlink_msg_heartbeat_pack(SYS_ID, COMP_ID, &msg,
                               MAV_TYPE_GCS,
                               MAV_AUTOPILOT_GENERIC,
                               0, 0, 0);
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
    for (uint16_t i = 0; i < len; i++)
        uart_poll_out(uart_dev_local, buf[i]);
}

void send_command_long(uint16_t command, uint8_t confirmation,
                       uint8_t target_sys, uint8_t target_comp,
                       float p1, float p2, float p3, float p4,
                       float p5, float p6, float p7) {
    mavlink_message_t msg;
    mavlink_msg_command_long_pack(SYS_ID, COMP_ID, &msg,
                                  target_sys, target_comp,
                                  command, confirmation,
                                  p1, p2, p3, p4, p5, p6, p7);
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
    for (uint16_t i = 0; i < len; i++)
        uart_poll_out(uart_dev_local, buf[i]);
}

void send_param_set(const char *param_name, float value) {
    mavlink_message_t msg;
    mavlink_msg_param_set_pack(SYS_ID, COMP_ID, &msg,
                               TARGET_SYS, TARGET_COMP,
                               param_name, value,
                               MAV_PARAM_TYPE_REAL32);
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
    for (uint16_t i = 0; i < len; i++)
        uart_poll_out(uart_dev_local, buf[i]);
}

void send_command_ack(uint16_t command, uint8_t result) {
    uint8_t packet[280], len=0;
    packet[len++] = 0xFD; packet[len++] = 8; packet[len++] = 0; packet[len++] = 0;
    packet[len++] = 0; packet[len++] = SYS_ID; packet[len++] = COMP_ID;
    packet[len++] = 0x4D; packet[len++] = 0x00; packet[len++] = 0x00;
    packet[len++] = command & 0xFF; packet[len++] = (command >> 8) &0xFF;
    packet[len++] = result;
    packet[len++] = 0; packet[len++] = 0; packet[len++] = 0;
    packet[len++] = COMP_ID; packet[len++] = COMP_ID;
    packet[len++] = 0x6D;
    uint16_t crc = crc16_mcrf4xx(&packet[1], len - 1);
    packet[len++] = crc & 0xFF; packet[len++] = (crc >> 8) & 0xFF;
    for (uint16_t i=0; i<len; i++) uart_poll_out(uart_dev_local, packet[i]);
}

void send_battery_status(void) {
    uint8_t packet[280], len = 0;
    packet[len++] = 0xFD; packet[len++] = 8 + 20;
    packet[len++] = 0; packet[len++] = 0;
    packet[len++] = 0; packet[len++] = SYS_ID; packet[len++] = COMP_ID;
    packet[len++] = 0x93; packet[len++] = 0x00; packet[len++] = 0x00;
    packet[len++] = 0;          /* id */
    packet[len++] = 0;          /* battery_function */
    packet[len++] = 0;          /* type */
    packet[len++] = 0x9C;       /* temperature low */
    packet[len++] = 0x09;       /* temperature high (25.00 °C * 100)*/
    uint16_t voltages[10] = {0};
    voltages[0] = 12000; voltages[1] = 12000;
    for (int i = 0; i < 10; i++) {
        packet[len++] = voltages[i] & 0xFF;
        packet[len++] = (voltages[i] >> 8) & 0xFF;
    }
    packet[len++] = 0xFF; packet[len++] = 0xFF;
    packet[len++] = 0xFF; packet[len++] = 0xFF; packet[len++] = 0xFF; packet[len++] = 0xFF;
    packet[len++] = 0xFF; packet[len++] = 0xFF; packet[len++] = 0xFF; packet[len++] = 0xFF;
    packet[len++] = 0xFF;
    for (int i = 0; i < 4; i++) { packet[len++] = 0; packet[len++] =0; }
    packet[len++] = 0;
    for (int i = 0; i < 4; i++) packet[len++] = 0;
    packet[len++] = 0x63;
    uint16_t crc = crc16_mcrf4xx(&packet[1], len - 1);
    packet[len++] = crc & 0xFF; packet[len++] = (crc >> 8) & 0xFF;
    for (uint16_t i = 0; i < len; i++) uart_poll_out(uart_dev_local,packet[i]);
}

void request_message_stream(uint32_t msg_id, float rate_hz) {
    uint32_t interval_us = (rate_hz > 0) ? (uint32_t)(1000000.0f / rate_hz) : 0;
    send_command_long(MAV_CMD_SET_MESSAGE_INTERVAL, 0,
                      TARGET_SYS, TARGET_COMP,
                      0.0f, (float)msg_id, (float)interval_us,
                      0.0f, 0.0f, 0.0f, 0.0f);
}

void send_param_request_list(void) {
    if (param_request_sent) return;
    mavlink_message_t msg;
    mavlink_msg_param_request_list_pack(SYS_ID, COMP_ID, &msg, TARGET_SYS, TARGET_COMP);
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
    for (uint16_t i = 0; i < len; i++)
        uart_poll_out(uart_dev_local, buf[i]);
    param_request_sent = 1;
    printk("PARAM_REQUEST_LIST sent\n");
}

/* ---------- MAVLink parsing ---------- */
static void process_message(const mavlink_message_t *msg) {
    // Skip messages from our own system ID (to avoid loopback)
    if (msg->sysid == SYS_ID) return;

    // ---- UPDATE HEARTBEAT TIMESTAMP ON EVERY VALID MESSAGE ----
    last_heartbeat_time = k_uptime_get();

    printk("MSG: id=%d len=%d sysid=%d compid=%d\n",
           msg->msgid, msg->len, msg->sysid, msg->compid);

    switch (msg->msgid) {
        case MAVLINK_MSG_ID_COMMAND_ACK: {
            mavlink_command_ack_t ack;
            mavlink_msg_command_ack_decode(msg, &ack);
            printk("COMMAND_ACK: cmd=%d result=%d\n", ack.command, ack.result);
            // Set flags for arming state machine
            if (ack.command == MAV_CMD_DO_SET_MODE) {
                mode_ack_received = 1;
            } else if (ack.command == MAV_CMD_COMPONENT_ARM_DISARM) {
                arm_ack_received = 1;
            }
            break;
        }
        case MAVLINK_MSG_ID_ATTITUDE: {
            const uint8_t *p = _MAV_PAYLOAD(msg);
            float roll, pitch, yaw;
            memcpy(&roll, p + 4, 4);
            memcpy(&pitch, p + 8, 4);
            memcpy(&yaw, p + 12, 4);
            telemetry.roll = roll;
            telemetry.pitch = pitch;
            telemetry.yaw = yaw;
            fc.roll = roll;
            fc.pitch = pitch;
            fc.yaw = yaw;
            printk("ATT: roll=%d pitch=%d yaw=%d\n",
                   (int)(roll*1000), (int)(pitch*1000), (int)(yaw*1000));
            break;
        }
        case MAVLINK_MSG_ID_GLOBAL_POSITION_INT: {
            const uint8_t *p = _MAV_PAYLOAD(msg);
            telemetry.lat = p[4] | (p[5] << 8) | (p[6] << 16) | (p[7] << 24);
            telemetry.lon = p[8] | (p[9] << 8) | (p[10] << 16) | (p[11] << 24);
            telemetry.alt = p[12] | (p[13] << 8) | (p[14] << 16) | (p[15] << 24);
            telemetry.heading = p[32] | (p[33] << 8);
            printk("GPS: lat=%ld lon=%ld alt=%ld heading=%u\n",
                   (long)telemetry.lat, (long)telemetry.lon,
                   (long)telemetry.alt, telemetry.heading);
            break;
        }
        case MAVLINK_MSG_ID_BATTERY_STATUS: {
            mavlink_battery_status_t bat;
            mavlink_msg_battery_status_decode(msg, &bat);
            if (bat.voltages[0] != 0xFFFF) {
                telemetry.battery_voltage = (float)bat.voltages[0] /1000.0f;
                telemetry.battery_remaining = bat.battery_remaining;
            }
            printk("BAT: voltage=%.1fV remaining=%d%%\n",
                   telemetry.battery_voltage, telemetry.battery_remaining);
            break;
        }
        case MAVLINK_MSG_ID_MANUAL_CONTROL: {
            mavlink_manual_control_t mc;
            mavlink_msg_manual_control_decode(msg, &mc);
            float roll_sp = (mc.x - 500) / 500.0f;
            float pitch_sp = (mc.y - 500) / 500.0f;
            float yaw_sp = (mc.z - 500) / 500.0f;
            float throttle = mc.r / 1000.0f;
            fc.roll_setpoint = CLAMP(roll_sp, -1.0f, 1.0f);
            fc.pitch_setpoint = CLAMP(pitch_sp, -1.0f, 1.0f);
            fc.yaw_setpoint = CLAMP(yaw_sp, -1.0f, 1.0f);
            fc.throttle_setpoint = CLAMP(throttle, 0.0f, 1.0f);
            printk("MANUAL: roll=%d pitch=%d yaw=%d thr=%d%%\n",
                   (int)(fc.roll_setpoint*1000), (int)(fc.pitch_setpoint*1000),
                   (int)(fc.yaw_setpoint*1000), (int)(fc.throttle_setpoint*100));
            break;
        }
        /* ---- Parse RC_CHANNELS_RAW (msgid=35) ---- */
        case MAVLINK_MSG_ID_RC_CHANNELS_RAW: {
            mavlink_rc_channels_raw_t rc;
            mavlink_msg_rc_channels_raw_decode(msg, &rc);
            float roll_sp  = (rc.chan1_raw - 1500) / 500.0f;
            float pitch_sp = (rc.chan2_raw - 1500) / 500.0f;
            float yaw_sp   = (rc.chan4_raw - 1500) / 500.0f;
            float throttle = (rc.chan3_raw - 1000) / 1000.0f;
            fc.roll_setpoint  = CLAMP(roll_sp,  -1.0f, 1.0f);
            fc.pitch_setpoint = CLAMP(pitch_sp, -1.0f, 1.0f);
            fc.yaw_setpoint   = CLAMP(yaw_sp,   -1.0f, 1.0f);
            fc.throttle_setpoint = CLAMP(throttle, 0.0f, 1.0f);
            printk("RC_RAW: roll=%d pitch=%d yaw=%d thr=%d%%\n",
                   (int)(fc.roll_setpoint*1000),
                   (int)(fc.pitch_setpoint*1000),
                   (int)(fc.yaw_setpoint*1000),
                   (int)(fc.throttle_setpoint*100));
            break;
        }
        /* ---- Parse RC_CHANNELS (msgid=65) ---- */
        case MAVLINK_MSG_ID_RC_CHANNELS: {
            mavlink_rc_channels_t rc;
            mavlink_msg_rc_channels_decode(msg, &rc);
            float roll_sp  = (rc.chan1_raw - 1500) / 500.0f;
            float pitch_sp = (rc.chan2_raw - 1500) / 500.0f;
            float yaw_sp   = (rc.chan4_raw - 1500) / 500.0f;
            float throttle = (rc.chan3_raw - 1000) / 1000.0f;
            fc.roll_setpoint  = CLAMP(roll_sp,  -1.0f, 1.0f);
            fc.pitch_setpoint = CLAMP(pitch_sp, -1.0f, 1.0f);
            fc.yaw_setpoint   = CLAMP(yaw_sp,   -1.0f, 1.0f);
            fc.throttle_setpoint = CLAMP(throttle, 0.0f, 1.0f);
            printk("RC_CHAN: roll=%d pitch=%d yaw=%d thr=%d%%\n",
                   (int)(fc.roll_setpoint*1000),
                   (int)(fc.pitch_setpoint*1000),
                   (int)(fc.yaw_setpoint*1000),
                   (int)(fc.throttle_setpoint*100));
            break;
        }
        /* ---- Parse VFR_HUD (msgid=74) ---- */
        case MAVLINK_MSG_ID_VFR_HUD: {
            mavlink_vfr_hud_t vfr;
            mavlink_msg_vfr_hud_decode(msg, &vfr);
            telemetry.airspeed = vfr.airspeed;
            telemetry.groundspeed = vfr.groundspeed;
            telemetry.vfr_heading = vfr.heading;
            telemetry.climb = vfr.climb;
            printk("VFR: air=%.1f gnd=%.1f hdg=%d climb=%.1f\n",
                   telemetry.airspeed, telemetry.groundspeed,
                   telemetry.vfr_heading, telemetry.climb);
            break;
        }
        case MAVLINK_MSG_ID_PARAM_VALUE: {
            mavlink_param_value_t pv;
            mavlink_msg_param_value_decode(msg, &pv);
            if (param_count < MAX_PARAMS) {
                strncpy(param_table[param_count].name, pv.param_id, 16);
                param_table[param_count].value = pv.param_value;
                param_count++;
                printk("Param[%d]: %s = %.3f\n",
                       param_count, pv.param_id, (double)pv.param_value);
            }
            break;
        }
        default:
            printk("New msg: %d (len=%d)\n", msg->msgid, msg->len);
            break;
    }
}

void mavlink_uart_cb(const struct device *dev, void *user_data) {
    uint8_t c;
    mavlink_message_t msg;
    while (uart_fifo_read(dev, &c, 1) == 1) {
        byte_counter++;
        // printk("RX[%u]: 0x%02x, state=%d\n", byte_counter, c, mav_status.parse_state);
        int parse_res = mavlink_parse_char(MAVLINK_COMM_0, c, &msg, &mav_status);
        if (parse_res == 1) {
            printk(">>> PARSED MSG <<<\n");
            process_message(&msg);
        } else if (parse_res == -1) {
            printk("PARSE ERROR at byte %u, state=%d\n", byte_counter, mav_status.parse_state);
        }
    }
}
