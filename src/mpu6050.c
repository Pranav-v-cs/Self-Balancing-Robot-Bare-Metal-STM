#include "mpu6050.h"
#include "i2c.h"
#include "systick.h"

/*=========================================================
 * Private Calibration Offsets
 *=========================================================*/

static int32_t accel_x_offset = 0;
static int32_t accel_y_offset = 0;
static int32_t accel_z_offset = 0;

static int32_t gyro_x_offset = 0;
static int32_t gyro_y_offset = 0;
static int32_t gyro_z_offset = 0;

/*=========================================================
 * Sensor Calibration
 *=========================================================*/

void calibrate_sensors(void)
{
    uint8_t raw_buffer[14];

    int16_t r_ax, r_ay, r_az;
    int16_t r_gx, r_gy, r_gz;

    int32_t sum_ax = 0;
    int32_t sum_ay = 0;
    int32_t sum_az = 0;

    int32_t sum_gx = 0;
    int32_t sum_gy = 0;
    int32_t sum_gz = 0;

    const uint16_t num_samples = 200;

    for(uint16_t i = 0; i < num_samples; i++)
    {
        i2c1_read_burst(MPU6050_ADDR,
                        ACCEL_XOUT_H,
                        raw_buffer,
                        14);

        r_ax = (int16_t)((raw_buffer[0] << 8) | raw_buffer[1]);
        r_ay = (int16_t)((raw_buffer[2] << 8) | raw_buffer[3]);
        r_az = (int16_t)((raw_buffer[4] << 8) | raw_buffer[5]);

        r_gx = (int16_t)((raw_buffer[8] << 8) | raw_buffer[9]);
        r_gy = (int16_t)((raw_buffer[10] << 8) | raw_buffer[11]);
        r_gz = (int16_t)((raw_buffer[12] << 8) | raw_buffer[13]);

        sum_ax += r_ax;
        sum_ay += r_ay;
        sum_az += r_az;

        sum_gx += r_gx;
        sum_gy += r_gy;
        sum_gz += r_gz;

        delay(2);
    }

    accel_x_offset = sum_ax / num_samples;
    accel_y_offset = sum_ay / num_samples;

    /* Remove gravity contribution */
    accel_z_offset = (sum_az / num_samples) - 16384;

    gyro_x_offset = sum_gx / num_samples;
    gyro_y_offset = sum_gy / num_samples;
    gyro_z_offset = sum_gz / num_samples;
}

/*=========================================================
 * Read Sensor Values
 *=========================================================*/

void read_sensor_value(MPU_Reading *reading)
{
    uint8_t data_buffer[14];

    i2c1_read_burst(MPU6050_ADDR,
                    ACCEL_XOUT_H,
                    data_buffer,
                    14);

    reading->ACCEL_X =
        (float)(((data_buffer[0] << 8) | data_buffer[1]) - accel_x_offset)
        / 16384.0f;

    reading->ACCEL_Y =
        (float)(((data_buffer[2] << 8) | data_buffer[3]) - accel_y_offset)
        / 16384.0f;

    reading->ACCEL_Z =
        (float)(((data_buffer[4] << 8) | data_buffer[5]) - accel_z_offset)
        / 16384.0f;

    reading->GYRO_X =
        (float)(((data_buffer[8] << 8) | data_buffer[9]) - gyro_x_offset)
        / 131.0f;

    reading->GYRO_Y =
        (float)(((data_buffer[10] << 8) | data_buffer[11]) - gyro_y_offset)
        / 131.0f;

    reading->GYRO_Z =
        (float)(((data_buffer[12] << 8) | data_buffer[13]) - gyro_z_offset)
        / 131.0f;

    delay(1);
}
