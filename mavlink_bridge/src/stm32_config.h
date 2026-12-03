/*
 * stm32_config.h – Flight controller parameters from Pixhawk
 * Generated from all_params_full.txt
 */

#ifndef STM32_CONFIG_H
#define STM32_CONFIG_H

/* ====================================================
 * Rate PID Gains (from ATC_RAT_*)
 * ==================================================== */
#define ROLL_RATE_KP   0.135000f
#define ROLL_RATE_KI   0.135000f
#define ROLL_RATE_KD   0.003600f
#define ROLL_RATE_IMAX 0.500000f

#define PITCH_RATE_KP  0.135000f
#define PITCH_RATE_KI  0.135000f
#define PITCH_RATE_KD  0.003600f
#define PITCH_RATE_IMAX 0.500000f

#define YAW_RATE_KP    0.180000f
#define YAW_RATE_KI    0.018000f
#define YAW_RATE_KD    0.000000f
#define YAW_RATE_IMAX  0.500000f

/* ====================================================
 * Attitude (Angle) P Gains (from ATC_ANG_*)
 * ==================================================== */
#define ROLL_ANGLE_P   4.500000f
#define PITCH_ANGLE_P  4.500000f
#define YAW_ANGLE_P    4.500000f

/* ====================================================
 * Motor / ESC Settings (from MOT_*)
 * ==================================================== */
#define PWM_MIN        1000
#define PWM_MAX        2000
#define PWM_SPIN_ARM   0.100000f
#define PWM_SPIN_MIN   0.150000f
#define PWM_THST_HOVER 0.350000f
#define PWM_YAW_HEADROOM 200
#define PWM_THST_EXPO  0.650000f
#define PWM_TYPE       0          // 0=normal, 1=oneshot, 2=oneshot125, 3=brushed

/* ====================================================
 * Filter Settings (from INS_*)
 * ==================================================== */
#define GYRO_FILTER_HZ  20.0f
#define ACCEL_FILTER_HZ 20.0f
#define GYRO_RATE_HZ    0        // 0 = sensor default

/* ====================================================
 * Loop Rate (from SCHED_LOOP_RATE)
 * ==================================================== */
#define CONTROL_LOOP_RATE 400    // Hz

/* ====================================================
 * Frame Configuration (from FRAME_*)
 * ==================================================== */
#define FRAME_CLASS 1            // 0=quad, 1=hexa, 2=octa, 3=coax, 4=tri
#define FRAME_TYPE  1            // 0=Plus, 1=X

/* ====================================================
 * Motor Mixing Matrix (X‑configuration)
 * ==================================================== */
// motor1 = throttle - roll - pitch - yaw
// motor2 = throttle - roll + pitch + yaw
// motor3 = throttle + roll + pitch - yaw
// motor4 = throttle + roll - pitch + yaw

/* ====================================================
 * RC / Receiver (from RC*_*)
 * ==================================================== */
#define RC_MIN 1100
#define RC_MAX 1900
#define RC_TRIM 1500
#define RC_DZ 0

/* ====================================================
 * Arming / Safety (from ARMING_*)
 * ==================================================== */
#define ARMING_CHECK_MASK 0      // 0 = disabled (testing), 1 = enable

#endif // STM32_CONFIG_H
