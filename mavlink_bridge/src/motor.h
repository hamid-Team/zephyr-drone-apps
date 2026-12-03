#ifndef MOTOR_H
#define MOTOR_H

#include <zephyr/device.h>

#define PWM_PERIOD_NS   2000000   // 2 ms (500 Hz)
#define PWM_MIN_US      100
#define PWM_MAX_US      200

extern float motor[4];

void motor_init(const struct device *pwm_dev);
void mix_motors(float roll, float pitch, float yaw, float throttle);
void update_motors(void);

#endif
