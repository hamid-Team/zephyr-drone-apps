#include <zephyr/sys/util.h>
#include "mavlink_bridge.h"
#include <zephyr/drivers/uart.h>
#include <zephyr/kernel.h>
#include <string.h>
#include <stdio.h>          // for snprintf

const struct device *uart_dev_local;
static mavlink_status_t mav_status = {0};
static uint32_t byte_counter = 0;

uint16_t motor_pwm[4] = {1000, 1000, 1000, 1000};
uint8_t new_motor_data = 0;
uint64_t last_servo_time = 0;

/* ---- Debug output function (sends a string over the UART) ---- */
void debug_puts(const char *str)
{
    if (!uart_dev_local) return;
    for (const char *p = str; *p; p++) {
        uart_poll_out(uart_dev_local, *p);
    }
}

void mavlink_init(const struct device *uart_dev)
{
    uart_dev_local = uart_dev;
    memset(&mav_status, 0, sizeof(mav_status));
    debug_puts("MAVLink: initialised\r\n");
}

void send_heartbeat(void)
{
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

static void process_message(const mavlink_message_t *msg)
{
    if (msg->sysid == SYS_ID) return;

    switch (msg->msgid) {
        case MAVLINK_MSG_ID_SERVO_OUTPUT_RAW: {
            mavlink_servo_output_raw_t servo;
            mavlink_msg_servo_output_raw_decode(msg, &servo);
            motor_pwm[0] = servo.servo1_raw;
            motor_pwm[1] = servo.servo2_raw;
            motor_pwm[2] = servo.servo3_raw;
            motor_pwm[3] = servo.servo4_raw;
            last_servo_time = k_uptime_get();
            new_motor_data = 1;

            // Debug: print received PWM values
            char dbg[80];
            snprintf(dbg, sizeof(dbg), "SERVO: %u %u %u %u\r\n",
                     motor_pwm[0], motor_pwm[1], motor_pwm[2], motor_pwm[3]);
            debug_puts(dbg);
            break;
        }
        default:
            // Optionally, you can print unknown messages for debugging
            // but that would flood the console; we keep it quiet.
            break;
    }
}

void mavlink_uart_cb(const struct device *dev, void *user_data)
{
    uint8_t c;
    mavlink_message_t msg;
    while (uart_fifo_read(dev, &c, 1) == 1) {
        byte_counter++;

        // ---- DEBUG: print each received byte in hex ----
        char dbg[32];
        snprintf(dbg, sizeof(dbg), "RX[%u]: 0x%02x\r\n", byte_counter, c);
        debug_puts(dbg);

        int parse_res = mavlink_parse_char(MAVLINK_COMM_0, c, &msg, &mav_status);
        if (parse_res == 1) {
            debug_puts(">>> PARSED MSG <<<\r\n");
            process_message(&msg);
        } else if (parse_res == -1) {
            debug_puts("PARSE ERROR\r\n");
        }
    }
}
