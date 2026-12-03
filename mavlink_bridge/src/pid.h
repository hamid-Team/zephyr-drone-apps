#ifndef PID_H
#define PID_H

struct pid_controller {
    float kp, ki, kd;
    float integral;
    float prev_error;
    float integral_limit;
    float output_limit;
};

void pid_init(struct pid_controller *pid,
              float kp, float ki, float kd,
              float integral_limit, float output_limit);

float pid_compute(struct pid_controller *pid,
                  float setpoint, float measurement, float dt);

#endif
