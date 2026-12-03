#ifndef MOTOR_H
#define MOTOR_H

#include <zephyr/device.h>

void motor_init(const struct device *pwm_dev);
void motor_set_pwm(uint16_t pwm1, uint16_t pwm2, uint16_t pwm3, uint16_t pwm4);
void motor_stop(void);   // set all channels to 1000 µs

#endif
