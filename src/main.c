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

    gpio_init();

    i2c_init();

    pwm_init();

    delay(50);

    /* Wake up MPU6050 */

    i2c_write(MPU6050_ADDR,
              PWR_MGMT_1,
              0x00);

    delay(50);

    /* Sensor Calibration */

    calibrate_sensors();

    /* Kalman Filter */

    kalman_filter_init(&kalman);

    /* PID Controller */

    pid_init(&pid,
             PID_KP,
             PID_KI,
             PID_KD,
             PID_OUTPUT_MIN,
             PID_OUTPUT_MAX);

    MPU_Reading reading;

    read_sensor_value(&reading);

    float accelAngle =
        atan2f(reading.ACCEL_Y,
               reading.ACCEL_Z)
        * 180.0f / PI;

    kalman.angle = accelAngle;

    uint16_t pwm_val = 0;

    /*=====================================================*/

    while (1)
    {
        read_sensor_value(&reading);

        /*
         * Temporary PWM Demo
         */

        pwm_set_duty_cycle(pwm_val);

        pwm_val += 100;

        if (pwm_val > 1000)
            pwm_val = 0;

        /*
         * Blink PC13 LED
         */

        gpio_led_on();

        delay(100);

        gpio_led_off();

        delay(100);
    }
}
