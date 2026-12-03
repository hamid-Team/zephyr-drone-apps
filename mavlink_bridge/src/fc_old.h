#ifndef FC_H
#define FC_H

typedef struct {
    float roll, pitch, yaw;
    float gyro_x, gyro_y, gyro_z;
    float roll_setpoint;
    float pitch_setpoint;
    float yaw_setpoint;
    float throttle_setpoint;
    float prev_roll;
    float prev_pitch;
    float prev_yaw;
} fc_t;

extern volatile fc_t fc;

#endif
