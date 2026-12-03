#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/uart.h>
#include <stm32f3xx_ll_bus.h>

#include "mavlink_bridge.h"
#include "motor.h"

#define PWM_DEVICE_NODE DT_NODELABEL(pwm3)

#define SERVO_TIMEOUT_MS  1000

int main(void)
{
    const struct device *pwm_dev = DEVICE_DT_GET(PWM_DEVICE_NODE);
    if (!device_is_ready(pwm_dev)) {
        printk("PWM device not ready\n");
        return 0;
    }

    LL_APB1_GRP1_EnableClock(LL_APB1_GRP1_PERIPH_TIM3);
    printk("TIM3 clock enabled\n");

    const struct device *mavlink_uart = DEVICE_DT_GET(DT_NODELABEL(usart2));
    if (!device_is_ready(mavlink_uart)) {
        printk("MAVLink UART not ready\n");
        return 0;
    }

    mavlink_init(mavlink_uart);
    uart_irq_callback_set(mavlink_uart, mavlink_uart_cb);
    uart_irq_rx_enable(mavlink_uart);
    printk("MAVLink initialised on USART2\n");

    motor_init(pwm_dev);
    printk("Motor init done\n");

    // ---- Send a clear test message on USART2 (bypassing printk) ----
    const struct device *uart_test = DEVICE_DT_GET(DT_NODELABEL(usart2));
    if (device_is_ready(uart_test)) {
        char msg[] = "USART2 test: Hello from STM32 actuator!\r\n";
        for (int i = 0; msg[i]; i++) {
            uart_poll_out(uart_test, msg[i]);
        }
    } else {
        // Fallback: if not ready, we still continue.
    }

    uint64_t last_heartbeat_sent = 0;
    const uint64_t HEARTBEAT_INTERVAL_MS = 2000;

    printk("STM32 Actuator ready. Waiting for servo commands...\n");

    while (1) {
        uint64_t now = k_uptime_get();

        if (now - last_heartbeat_sent >= HEARTBEAT_INTERVAL_MS) {
            send_heartbeat();
            last_heartbeat_sent = now;
            printk("H");
        }

        if (new_motor_data) {
            if (now - last_servo_time < SERVO_TIMEOUT_MS) {
                motor_set_pwm(motor_pwm[0], motor_pwm[1],
                              motor_pwm[2], motor_pwm[3]);
                new_motor_data = 0;
            } else {
                motor_stop();
                printk("Failsafe: Servo data timeout. Motors stopped.\n");
                new_motor_data = 0;
            }
        }

        k_sleep(K_MSEC(1));
    }
}
