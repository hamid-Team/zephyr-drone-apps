#include "state_machine.h"
#include "mavlink_bridge.h"
#include "telemetry.h"
#include "fc.h"
#include <zephyr/kernel.h>

uint8_t current_state = STATE_IDLE;
uint64_t state_timer = 0;

static int gps_has_valid_position(void) {
    int32_t lat = telemetry.lat;
    return (lat != 0 && lat > -900000000 && lat < 900000000);
}

void state_machine_init(void) {
    current_state = STATE_IDLE;
    state_timer = 0;
    fc.failsafe = 0;  // initialise failsafe flag
}

void state_machine_update(uint64_t now) {
    // If failsafe is active, reset state machine to IDLE and stay there
    if (fc.failsafe) {
        if (current_state != STATE_IDLE) {
            printk("State machine reset due to failsafe.\n");
            current_state = STATE_IDLE;
            state_timer = now;
        }
        return;
    }

    switch (current_state) {
        case STATE_IDLE:
            if (gps_has_valid_position()) {
                if (now - state_timer > 5000) {
                    printk("GPS position acquired. Sending ARM\n");
                    send_command_long(MAV_CMD_COMPONENT_ARM_DISARM, 0,
                                      TARGET_SYS, TARGET_COMP,
                                      1.0f, 0, 0, 0, 0, 0, 0);
                    current_state = STATE_ARMED;
                    state_timer = now;
                }
            } else {
                state_timer = now;  // reset timer when GPS lost
            }
            break;
        case STATE_ARMED:
            if (now - state_timer > 5000) {
                printk("Sending TAKEOFF (5m)\n");
                send_command_long(MAV_CMD_NAV_TAKEOFF, 0,
                                  TARGET_SYS, TARGET_COMP,
                                  0, 0, 0, 0, 0, 0, 5.0f);
                current_state = STATE_TAKEOFF;
                state_timer = now;
            }
            break;
        case STATE_TAKEOFF:
            if (now - state_timer > 8000) {
                printk("Sending DISARM\n");
                send_command_long(MAV_CMD_COMPONENT_ARM_DISARM, 0,
                                  TARGET_SYS, TARGET_COMP,
                                  0.0f, 0, 0, 0, 0, 0, 0);
                current_state = STATE_DISARMED;
                state_timer = now;
            }
            break;
        default:
            break;
    }
}
