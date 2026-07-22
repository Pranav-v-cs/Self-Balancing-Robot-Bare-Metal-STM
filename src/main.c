#include "common.h"
#include "config.h"

#include "stm32f103xx.h"

#include "systick.h"
#include "gpio.h"
#include "i2c.h"
#include "pwm.h"
#include "mpu6050.h"
#include "kalman.h"
#include "pid.h"
#include "usart.h"

/*=========================================================
 * Debug: send a telemetry packet with known values
 *=========================================================*/

static void debug_tx(const char *label)
{
    write_data(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, ticks);
    (void)label;
}

/*=========================================================
 * Global Objects
 *=========================================================*/

KalmanFilter kalman;
PIDController pid;

/*=========================================================
 * Main
 *=========================================================*/

int main(void)
{
    /* Initialize Hardware */

    systick_init();
    debug_tx("systick");

    gpio_init();
    debug_tx("gpio");

    i2c_init();
    debug_tx("i2c");

    pwm_init();
    debug_tx("pwm");

    uart_init();
    debug_tx("uart");

    delay(50);

    /* Wake up MPU6050 */

    i2c_write(MPU6050_ADDR,
              PWR_MGMT_1,
              0x00);

    delay(50);

    debug_tx("mpu6050_wake");

    /* Sensor Calibration */

    calibrate_sensors();

    debug_tx("calibration");

    /* Kalman Filter */

    kalman_filter_init(&kalman);

    /* PID Controller */

    pid_init(&pid,
             PID_KP,
             PID_KI,
             PID_KD,
             PID_OUTPUT_MIN,
             PID_OUTPUT_MAX);

    /* Seed Kalman with first accel reading */

    MPU_Reading reading;

    read_sensor_value(&reading);

    float accelAngle =
        atan2f(reading.ACCEL_Y,
               reading.ACCEL_Z)
        * 180.0f / PI;

    kalman.angle = accelAngle;

    debug_tx("ready");

    /*=====================================================*/

    uint32_t prev_ticks = ticks;

    while (1)
    {
        /* --- dt --- */

        uint32_t now = ticks;

        float dt = (now - prev_ticks) / 1000.0f;

        prev_ticks = now;

        /* --- Read sensor --- */

        read_sensor_value(&reading);

        /* --- Accel angle --- */

        accelAngle =
            atan2f(reading.ACCEL_Y,
                   reading.ACCEL_Z)
            * 180.0f / PI;

        /* --- Kalman filter --- */

        float kalmanAngle =
            kalman_filter_update(&kalman,
                                 accelAngle,
                                 reading.GYRO_X,
                                 dt);

        /* --- PID (setpoint = 0, upright) --- */

        float pidOutput =
            pid_update(&pid,
                       0.0f,
                       kalmanAngle,
                       dt);

        /* --- Send telemetry via UART --- */

        write_data(accelAngle,
                   reading.GYRO_X,
                   kalmanAngle,
                   pidOutput,
                   0.0f,
                   ticks);

        /* --- Live PID tuning (non-blocking) --- */

        if (uart_data_available())
            read_gain(&pid);

        /* --- 10 ms loop --- */

        delay(10);
    }
}
