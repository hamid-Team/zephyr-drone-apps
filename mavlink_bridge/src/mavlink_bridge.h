#ifndef MAVLINK_BRIDGE_H
#define MAVLINK_BRIDGE_H

#include <zephyr/device.h>

/* ---- MAVLink pre‑processor setup ---- */
#define MAVLINK_H
#define MAVLINK_NO_CONVENIENCE_FUNCTIONS
#undef MAVLINK_USE_CONVENIENCE_FUNCTIONS

#ifndef MAVLINK_STX
#define MAVLINK_STX 0xFD
#endif
#ifndef MAVLINK_STX_MAVLINK1
#define MAVLINK_STX_MAVLINK1 0xFE
#endif

#include "common/common.h"

/* Our system IDs */
#define SYS_ID   255    // Changed to 1  (GCS ID)
#define COMP_ID  1
#define TARGET_SYS  1   // Pixhawk
#define TARGET_COMP 1

/* ---- Parameter storage (exported) ---- */
typedef struct {
    char name[16];
    float value;
} param_entry_t;

extern param_entry_t param_table[];
extern uint16_t param_count;

/* ---- UART device (used by reference module) ---- */
extern const struct device *uart_dev_local;

/* Public functions */
void mavlink_init(const struct device *uart_dev);
void mavlink_uart_cb(const struct device *dev, void *user_data);
void send_heartbeat(void);
void send_command_long(uint16_t command, uint8_t confirmation,
                       uint8_t target_sys, uint8_t target_comp,
                       float p1, float p2, float p3, float p4,
                       float p5, float p6, float p7);
void send_command_ack(uint16_t command, uint8_t result);
void send_battery_status(void);
void request_message_stream(uint32_t msg_id, float rate_hz);
void send_param_request_list(void);

void send_param_set(const char *param_name, float value);
#endif
