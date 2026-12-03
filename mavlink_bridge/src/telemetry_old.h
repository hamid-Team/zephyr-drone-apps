#ifndef TELEMETRY_H
#define TELEMETRY_H

#include <stdint.h>

typedef struct {
    float roll, pitch, yaw;
    int32_t lat, lon;
    int32_t alt;
    uint16_t vx, vy, vz;
    uint16_t heading;
    float battery_voltage;
    int8_t battery_remaining;
} telemetry_t;

extern volatile telemetry_t telemetry;

#endif
