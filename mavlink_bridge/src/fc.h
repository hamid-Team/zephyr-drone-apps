#ifndef FC_H
#define FC_H

#include <zephyr/kernel.h>   // provides uint8_t, uint64_t, etc.

struct flight_controller {
    float roll_setpoint;
    float pitch_setpoint;
    float yaw_setpoint;
    float throttle_setpoint;
    float roll;          // current measured roll
    float pitch;         // current measured pitch
    float yaw;           // current measured yaw
    uint8_t armed;       // 0 = disarmed, 1 = armed
    uint8_t failsafe;    // 0 = normal, 1 = failsafe active
};

extern struct flight_controller fc;

#endif
