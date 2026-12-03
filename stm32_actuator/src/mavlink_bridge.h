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

#include "common/common.h"   // MAVLink v2 headers

/* System IDs */
#define SYS_ID    255         // STM32 acts as a GCS (for heartbeat)
#define COMP_ID   1
#define TARGET_SYS  1         // Pixhawk (if we ever send commands)
#define TARGET_COMP 1

/* UART device (used by MAVLink and main) */
extern const struct device *uart_dev_local;

/* Public functions */
void mavlink_init(const struct device *uart_dev);
void mavlink_uart_cb(const struct device *dev, void *user_data);
void send_heartbeat(void);    // optional, to keep link alive

/* Shared data from mavlink.c */
extern uint16_t motor_pwm[4];     // latest PWM values (µs) for motors 1-4
extern uint8_t new_motor_data;    // flag set when new data arrives
extern uint64_t last_servo_time;  // timestamp of last received SERVO_OUTPUT_RAW

#endif
