#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>

typedef struct {
    float roll;
    float pitch;
    float yaw;
    int32_t lat;
    int32_t lon;
    int32_t alt;
    uint16_t heading;
    float battery_voltage;
    int8_t battery_remaining;
    float airspeed;
    float groundspeed;
    float climb;
    uint16_t vfr_heading;
} telemetry_t;

extern volatile telemetry_t telemetry;

#endif
