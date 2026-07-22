#pragma once

/* System */

#define SYSTEM_CLOCK_HZ     8000000UL
#define SYSTICK_FREQ_HZ     1000

/* MPU6050 */

#define MPU_ACCEL_SCALE     16384.0f
#define MPU_GYRO_SCALE      131.0f

/* Kalman */

#define KALMAN_Q_ANGLE      0.001f
#define KALMAN_Q_BIAS       0.003f
#define KALMAN_R_MEASURE    0.03f

/* PID */

#define PID_KP              25.0f
#define PID_KI              0.0f
#define PID_KD              0.8f

#define PID_OUTPUT_MIN     -1000.0f
#define PID_OUTPUT_MAX      1000.0f
