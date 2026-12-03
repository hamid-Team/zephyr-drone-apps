#include "pid.h"

void pid_init(struct pid_controller *pid,
              float kp, float ki, float kd,
              float integral_limit, float output_limit)
{
    pid->kp = kp;
    pid->ki = ki;
    pid->kd = kd;
    pid->integral = 0.0f;
    pid->prev_error = 0.0f;
    pid->integral_limit = integral_limit;
    pid->output_limit = output_limit;
}

float pid_compute(struct pid_controller *pid,
                  float setpoint, float measurement, float dt)
{
    float error = setpoint - measurement;
    float proportional = pid->kp * error;

    pid->integral += error * dt;
    if (pid->integral > pid->integral_limit)
        pid->integral = pid->integral_limit;
    else if (pid->integral < -pid->integral_limit)
        pid->integral = -pid->integral_limit;

    float integral = pid->ki * pid->integral;
    float derivative = pid->kd * (-(measurement - pid->prev_error) / dt);
    pid->prev_error = measurement;

    float output = proportional + integral + derivative;
    if (output > pid->output_limit)
        output = pid->output_limit;
    else if (output < -pid->output_limit)
        output = -pid->output_limit;

    return output;
}
