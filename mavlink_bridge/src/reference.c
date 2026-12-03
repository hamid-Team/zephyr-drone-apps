#include "reference.h"
#include "mavlink_bridge.h"
#include "telemetry.h"
#include "fc.h"
#include "motor.h"
#include <zephyr/kernel.h>
#include <zephyr/drivers/uart.h>   /* for uart_poll_out */

static uint8_t params_requested = 0;
static uint8_t params_print_pending = 0;
static uint64_t params_print_time = 0;
static uint64_t last_log_time = 0;
static uint64_t request_delay_time = 0;

void reference_init(void) {
    params_requested = 0;
    params_print_pending = 0;
    params_print_time = 0;
    last_log_time = 0;
    request_delay_time = 0;
    printk("Reference module initialized. Requesting a single parameter after 2s...\n");
}

void reference_print_params(void) {
    printk("\n===== STORED PARAMETERS (%d) =====\n", param_count);
    for (int i = 0; i < param_count; i++) {
        printk("%s = %d\n", param_table[i].name, (int)(param_table[i].value * 1000));
    }
    printk("===================================\n");
}

/* Send a request for a specific parameter */
void request_single_param(const char *param_name) {
    mavlink_message_t msg;
    mavlink_msg_param_request_read_pack(SYS_ID, COMP_ID, &msg,
                                        TARGET_SYS, TARGET_COMP,
                                        param_name, -1);
    uint8_t buf[MAVLINK_MAX_PACKET_LEN];
    uint16_t len = mavlink_msg_to_send_buffer(buf, &msg);
    for (uint16_t i = 0; i < len; i++)
        uart_poll_out(uart_dev_local, buf[i]);
    printk("Requested param: %s\n", param_name);
}

void reference_update(void) {
    if (!params_requested) {
        if (request_delay_time == 0) {
            request_delay_time = k_uptime_get() + 2000;
        }
        if (k_uptime_get() >= request_delay_time) {
            /* Try requesting a single parameter instead of the whole list */
            request_single_param("SYSID_SW_MGR");
            params_requested = 1;
            params_print_pending = 1;
            params_print_time = k_uptime_get() + 500;
        }
    }

    if (params_print_pending && k_uptime_get() >= params_print_time) {
        reference_print_params();
        params_print_pending = 0;
    }

    uint64_t now = k_uptime_get();
    if (now - last_log_time >= 20) {
        float roll = telemetry.roll;
        float pitch = telemetry.pitch;
        float yaw = telemetry.yaw;
        float roll_sp = fc.roll_setpoint;
        float pitch_sp = fc.pitch_setpoint;
        float yaw_sp = fc.yaw_setpoint;
        float throttle = fc.throttle_setpoint;

        printk("%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d,%d\n",
               (int)now,
               (int)(roll * 1000),
               (int)(pitch * 1000),
               (int)(yaw * 1000),
               (int)(roll_sp * 1000),
               (int)(pitch_sp * 1000),
               (int)(yaw_sp * 1000),
               (int)(throttle * 1000),
               (int)(motor[0] * 1000),
               (int)(motor[1] * 1000),
               (int)(motor[2] * 1000),
               (int)(motor[3] * 1000));
        last_log_time = now;
    }
}
