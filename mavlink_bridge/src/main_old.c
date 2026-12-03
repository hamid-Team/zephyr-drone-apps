#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/uart.h>
#include <stm32f3xx_ll_bus.h>

#include "mavlink_bridge.h"
#include "motor.h"
#include "fc.h"
#include "reference.h"
#include "state_machine.h"
#include "telemetry.h"
#include "pid.h"

#define PWM_DEVICE_NODE DT_NODELABEL(pwm3)
#define GPIO_DEVICE_NODE DT_NODELABEL(gpioa)

static struct pid_controller pid_roll;
static struct pid_controller pid_pitch;
static struct pid_controller pid_yaw;

int main(void) {
    const struct device *pwm_dev = DEVICE_DT_GET(PWM_DEVICE_NODE);
    const struct device *gpio_dev = DEVICE_DT_GET(GPIO_DEVICE_NODE);

    if (!device_is_ready(pwm_dev) || !device_is_ready(gpio_dev)) {
        printk("Devices not ready\n");
        return 0;
    }

    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);
    printk("TIM3 clock enabled\n");

    const struct device *mavlink_uart = DEVICE_DT_GET(DT_NODELABEL(usart2));
    if (!device_is_ready(mavlink_uart)) {
        printk("MAVLink UART not ready\n");
        return 0;
    }
    printk("MAVLink UART name: %s\n", mavlink_uart->name);

    mavlink_init(mavlink_uart);
    uart_irq_callback_set(mavlink_uart, mavlink_uart_cb);
    uart_irq_rx_enable(mavlink_uart);
    printk("MAVLink initialised on USART2\n");

    motor_init(pwm_dev);
    printk("Motor init done\n");

    pid_init(&pid_roll,  0.5f, 0.0f, 0.1f, 10.0f, 0.5f);
    pid_init(&pid_pitch, 0.5f, 0.0f, 0.1f, 10.0f, 0.5f);
    pid_init(&pid_yaw,   0.2f, 0.0f, 0.05f, 5.0f, 0.3f);
    printk("PID controllers initialised\n");

    reference_init();
    state_machine_init();

    uint64_t last_control_time = 0;
    const uint64_t CONTROL_INTERVAL_MS = 20;
    uint64_t last_heartbeat_time = 0;
    const uint64_t HEARTBEAT_INTERVAL_MS = 2000;
    uint64_t last_request_time = 0;
    uint64_t request_interval_ms = 3000;
    int arm_sent = 0;

    printk("System ready. Sending heartbeats and stream requests...\n");

    while (1) {
        uint64_t now = k_uptime_get();
        reference_update();
        state_machine_update(now);

        // Send heartbeat every 2 seconds
        if (now - last_heartbeat_time >= HEARTBEAT_INTERVAL_MS) {
            send_heartbeat();
            last_heartbeat_time = now;
            printk("H");
        }

        // Send stream requests every 3 seconds
        if (now - last_request_time >= request_interval_ms) {
            uint32_t interval_us = 100000; // 10 Hz
            send_command_long(MAV_CMD_SET_MESSAGE_INTERVAL, 0,
                              TARGET_SYS, TARGET_COMP,
                              0.0f, (float)MAVLINK_MSG_ID_ATTITUDE, (float)interval_us,
                              0.0f, 0.0f, 0.0f, 0.0f);
            send_command_long(MAV_CMD_SET_MESSAGE_INTERVAL, 0,
                              TARGET_SYS, TARGET_COMP,
                              0.0f, (float)MAVLINK_MSG_ID_GLOBAL_POSITION_INT, (float)interval_us,
                              0.0f, 0.0f, 0.0f, 0.0f);
            send_command_long(MAV_CMD_SET_MESSAGE_INTERVAL, 0,
                              TARGET_SYS, TARGET_COMP,
                              0.0f, (float)MAVLINK_MSG_ID_BATTERY_STATUS, (float)interval_us,
                              0.0f, 0.0f, 0.0f, 0.0f);
            send_command_long(MAV_CMD_REQUEST_MESSAGE, 0,
                              TARGET_SYS, TARGET_COMP,
                              (float)MAVLINK_MSG_ID_ATTITUDE, 0, 0, 0, 0, 0, 0);
            send_command_long(MAV_CMD_REQUEST_MESSAGE, 0,
                              TARGET_SYS, TARGET_COMP,
                              (float)MAVLINK_MSG_ID_GLOBAL_POSITION_INT, 0, 0, 0, 0, 0, 0);
            last_request_time = now;
            printk("R");
        }

        // ---- Send parameter sets and arm command after 10 seconds ----
        if (!arm_sent && now >= 10000) {
            printk("Sending parameter sets and arm command...\n");

            // Set MAV_GCS_SYSID = 255
            send_param_set("MAV_GCS_SYSID", 255.0f);

            // Disable arming checks (if parameter exists)
            send_param_set("ARMING_CHECK", 0.0f);

            // Set mode to Stabilize (custom_mode = 0 for Copter)
            send_command_long(MAV_CMD_DO_SET_MODE, 0, TARGET_SYS, TARGET_COMP,
                              MAV_MODE_FLAG_CUSTOM_MODE_ENABLED, 0.0f, 0,0,0,0,0);

            // Save parameters
            send_command_long(MAV_CMD_PREFLIGHT_STORAGE, 0, TARGET_SYS, TARGET_COMP,
                              0.0f, 0, 0, 0, 0, 0, 0);

            // Arm
            send_command_long(MAV_CMD_COMPONENT_ARM_DISARM, 0, TARGET_SYS, TARGET_COMP,
                              1.0f, 0, 0, 0, 0, 0, 0);

            arm_sent = 1;
            printk("Arm command sent.\n");
        }

        // PID control loop (20 ms)
        if (now - last_control_time >= CONTROL_INTERVAL_MS) {
            float dt = (float)(now - last_control_time) / 1000.0f;
            last_control_time = now;

            float roll_meas  = telemetry.roll;
            float pitch_meas = telemetry.pitch;
            float yaw_meas   = telemetry.yaw;

            float roll_sp  = fc.roll_setpoint;
            float pitch_sp = fc.pitch_setpoint;
            float yaw_sp   = fc.yaw_setpoint;
            float throttle = fc.throttle_setpoint;

            float roll_out  = pid_compute(&pid_roll,  roll_sp,  roll_meas,  dt);
            float pitch_out = pid_compute(&pid_pitch, pitch_sp, pitch_meas, dt);
            float yaw_out   = pid_compute(&pid_yaw,   yaw_sp,   yaw_meas,   dt);

            mix_motors(roll_out, pitch_out, yaw_out, throttle);
            update_motors();
        }
        k_sleep(K_MSEC(1));
    }
}
