#include <zephyr/kernel.h>
#include <zephyr/device.h>
#include <zephyr/drivers/gpio.h>
#include <zephyr/drivers/pwm.h>
#include <zephyr/drivers/uart.h>
#include <zephyr/drivers/i2c.h>          // for scanner
#include <stm32f3xx_ll_bus.h>

#include "mavlink_bridge.h"
#include "motor.h"
#include "fc.h"
#include "reference.h"
#include "state_machine.h"
#include "telemetry.h"
#include "pid.h"

// BMS module
#include "bms/bms.h"

#define PWM_DEVICE_NODE DT_NODELABEL(pwm3)
#define GPIO_DEVICE_NODE DT_NODELABEL(gpioa)

static struct pid_controller pid_roll, pid_pitch, pid_yaw;

#define HEARTBEAT_TIMEOUT_MS  20000   // 20 seconds
#define LOW_BATTERY_VOLTAGE   10.0f   // Now used with bms.pack_voltage
#define ARM_TIMEOUT_MS        5000    // wait 5s for ACK

extern uint64_t last_heartbeat_time;
extern int mode_ack_received;
extern int arm_ack_received;

enum arm_state {
    ARM_IDLE,
    ARM_SET_MODE,
    ARM_SET_PARAMS,
    ARM_SEND_ARM,
    ARM_DONE
};

// ------------------------------------------------------------------
// I2C Scanner – helpful for debugging
// ------------------------------------------------------------------
static void i2c_scan(const struct device *i2c_dev)
{
    printk("Scanning I2C bus on %s...\n", i2c_dev->name);
    uint8_t found = 0;
    for (uint8_t addr = 1; addr < 127; addr++) {
        uint8_t dummy;
        int ret = i2c_burst_read(i2c_dev, addr, 0x00, &dummy, 1);
        if (ret == 0) {
            printk("  Device found at 0x%02X\n", addr);
            found++;
        }
    }
    if (found == 0) {
        printk("  No I2C devices found – check wiring/pull‑ups.\n");
    }
    printk("Scan complete.\n");
}

// ------------------------------------------------------------------
// Main
// ------------------------------------------------------------------
int main(void)
{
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
    // state_machine_init();  // disabled

    // ------------------------------------------------------------------
    // ---- BMS Initialisation with retries and scanner ----
    // ------------------------------------------------------------------
    const struct device *i2c_dev = DEVICE_DT_GET(DT_NODELABEL(i2c1));
    bool bms_ok = false;

    if (!device_is_ready(i2c_dev)) {
        printk("I2C device not ready\n");
    } else {
        // First, run the scanner to see what's on the bus
        i2c_scan(i2c_dev);

        // Try to initialise the INA219 up to 3 times
        for (int attempt = 1; attempt <= 3; attempt++) {
            if (bms_init(i2c_dev)) {
                bms_ok = true;
                printk("BMS initialised successfully (attempt %d)\n", attempt);
                break;
            } else {
                printk("BMS init attempt %d failed – retrying...\n", attempt);
                k_sleep(K_MSEC(100));
            }
        }
        if (!bms_ok) {
            printk("BMS init failed after 3 attempts – check INA219 wiring, pull‑ups, and address.\n");
            // Set default safe values to avoid low‑battery trips
            bms.pack_voltage = 12.6f;   // assume nominal 3S/4S
            bms.pack_current = 0.0f;
            bms.soc = 100.0f;
            bms.fault = false;
        }
    }

    // ------------------------------------------------------------------
    // Main loop variables
    // ------------------------------------------------------------------
    uint64_t last_control_time = 0;
    const uint64_t CONTROL_INTERVAL_MS = 20;
    uint64_t last_heartbeat_sent = 0;
    const uint64_t HEARTBEAT_INTERVAL_MS = 2000;
    uint64_t last_request_time = 0;
    uint64_t request_interval_ms = 3000;

    uint64_t heartbeat_alive_since = 0;
    int heartbeat_was_alive = 0;

    enum arm_state arm_state = ARM_IDLE;
    uint64_t arm_start_time = 0;
    int arming_in_progress = 0;
    int arming_started = 0;   // set to 1 once we leave IDLE

    // BMS update timer – only used if BMS is available
    uint64_t last_bms_update = 0;
    const uint64_t BMS_UPDATE_INTERVAL_MS = 100;   // 10 Hz

    #define TEST_MODE 1
    float test_roll_sp = 0.1f;
    float test_pitch_sp = -0.05f;
    float test_throttle = 0.2f;

    printk("System ready. Sending heartbeats and stream requests...\n");

    while (1) {
        uint64_t now = k_uptime_get();
        reference_update();
        // state_machine_update(now);

        // ---- Send heartbeats and stream requests ----
        if (now - last_heartbeat_sent >= HEARTBEAT_INTERVAL_MS) {
            send_heartbeat();
            last_heartbeat_sent = now;
            printk("H");
        }

        if (now - last_request_time >= request_interval_ms) {
            uint32_t interval_us = 100000;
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

        // ---- Heartbeat detection ----
        int heartbeat_alive = (now - last_heartbeat_time) <= HEARTBEAT_TIMEOUT_MS;
        if (heartbeat_alive && !heartbeat_was_alive) {
            heartbeat_alive_since = now;
            heartbeat_was_alive = 1;
            printk("Heartbeat resumed.\n");
        } else if (!heartbeat_alive && heartbeat_was_alive) {
            heartbeat_was_alive = 0;
            printk("Heartbeat lost.\n");
        }

        // ---- Failsafe (only if NOT arming) ----
        if (!heartbeat_alive) {
            printk("Failsafe: Heartbeat lost! (timeout)\n");
            if (!arming_in_progress) {
                if (fc.armed) {
                    printk("Disarming due to heartbeat loss.\n");
                    send_command_long(MAV_CMD_COMPONENT_ARM_DISARM, 0, TARGET_SYS, TARGET_COMP,
                                      0.0f, 0, 0, 0, 0, 0, 0);
                    fc.armed = 0;
                }
                fc.failsafe = 1;
            } else {
                printk("Arming in progress – suppressing failsafe reset.\n");
                // fc.failsafe remains 0, throttle zeroed in PID loop
            }
        } else {
            if (!arming_in_progress) {
                fc.failsafe = 0;
            }
        }

        // ---- BMS update (only if initialised) ----
        if (bms_ok && (now - last_bms_update >= BMS_UPDATE_INTERVAL_MS)) {
            bms_update();
            last_bms_update = now;
            // Optional: print status every few updates
            // static int counter = 0;
            // if (++counter % 10 == 0) {
            //     printk("BMS: V=%.2fV I=%.2fA SoC=%.0f%%\n",
            //            bms.pack_voltage, bms.pack_current, bms.soc);
            // }
        }

        // ---- Low battery failsafe (only if BMS data is valid) ----
        if (bms_ok && bms.pack_voltage > 0.1f && bms.pack_voltage < LOW_BATTERY_VOLTAGE) {
            if (fc.armed) {
                printk("Failsafe: Low battery (%.1fV, SoC=%.0f%%)! Disarming.\n",
                       bms.pack_voltage, bms.soc);
                send_command_long(MAV_CMD_COMPONENT_ARM_DISARM, 0, TARGET_SYS, TARGET_COMP,
                                  0.0f, 0, 0, 0, 0, 0, 0);
                fc.armed = 0;
                fc.failsafe = 1;
            }
        }

        // ---- Arming state machine ----
        if (!arming_started && !fc.armed) {
            arming_started = 1;
            arming_in_progress = 1;
            arm_state = ARM_IDLE;
            printk("Heartbeat stable for 2s – starting arming sequence.\n");
        }

        if (arming_started && !fc.armed && arm_state != ARM_DONE) {
            arming_in_progress = 1;
            switch (arm_state) {
                case ARM_IDLE:
                    printk("Arming: step 1 – set mode to Stabilize\n");
                    send_command_long(MAV_CMD_DO_SET_MODE, 0, TARGET_SYS, TARGET_COMP,
                                      MAV_MODE_FLAG_CUSTOM_MODE_ENABLED, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                    arm_start_time = now;
                    arm_state = ARM_SET_MODE;
                    mode_ack_received = 0;
                    break;

                case ARM_SET_MODE:
                    if (mode_ack_received) {
                        printk("Arming: mode change ACK received.\n");
                        printk("Arming: setting parameters\n");
                        send_param_set("MAV_GCS_SYSID", 255.0f);
                        send_param_set("ARMING_CHECK", 0.0f);
                        arm_state = ARM_SET_PARAMS;
                    } else if (now - arm_start_time > ARM_TIMEOUT_MS) {
                        printk("Arming: timeout waiting for mode ACK, continuing anyway.\n");
                        arm_state = ARM_SET_PARAMS;
                    }
                    break;

                case ARM_SET_PARAMS:
                    if (now - arm_start_time > 1500) {
                        printk("Arming: sending arm command\n");
                        send_command_long(MAV_CMD_COMPONENT_ARM_DISARM, 0, TARGET_SYS, TARGET_COMP,
                                          1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
                        arm_start_time = now;
                        arm_state = ARM_SEND_ARM;
                        arm_ack_received = 0;
                    }
                    break;

                case ARM_SEND_ARM:
                    if (arm_ack_received) {
                        printk("Arming: arm ACK received! System armed.\n");
                        fc.armed = 1;
                        arm_state = ARM_DONE;
                        arming_in_progress = 0;
                        arming_started = 0;
                    } else if (now - arm_start_time > ARM_TIMEOUT_MS) {
                        printk("Arming: timeout waiting for arm ACK. Will retry later.\n");
                        arm_state = ARM_IDLE;
                        arming_in_progress = 0;
                        arming_started = 0;
                    }
                    break;

                default:
                    break;
            }
        } else {
            if (arm_state == ARM_DONE) {
                arming_in_progress = 0;
                arming_started = 0;
            }
        }

        // ---- PID control loop ----
        if (now - last_control_time >= CONTROL_INTERVAL_MS) {
            float dt = (float)(now - last_control_time) / 1000.0f;
            last_control_time = now;

            float roll_meas  = telemetry.roll;
            float pitch_meas = telemetry.pitch;
            float yaw_meas   = telemetry.yaw;

            float roll_sp, pitch_sp, yaw_sp, throttle;

            #if TEST_MODE
                roll_sp = test_roll_sp;
                pitch_sp = test_pitch_sp;
                yaw_sp = 0.0f;
                throttle = test_throttle;
            #else
                roll_sp  = fc.roll_setpoint;
                pitch_sp = fc.pitch_setpoint;
                yaw_sp   = fc.yaw_setpoint;
                throttle = fc.throttle_setpoint;
            #endif

            // Failsafe override
            if (fc.failsafe || (!heartbeat_alive && arming_in_progress)) {
                throttle = 0.0f;
            }

            float roll_out  = pid_compute(&pid_roll,  roll_sp,  roll_meas,  dt);
            float pitch_out = pid_compute(&pid_pitch, pitch_sp, pitch_meas, dt);
            float yaw_out   = pid_compute(&pid_yaw,   yaw_sp,   yaw_meas,   dt);

            mix_motors(roll_out, pitch_out, yaw_out, throttle);
            update_motors();
        }
        k_sleep(K_MSEC(1));
    }
}
