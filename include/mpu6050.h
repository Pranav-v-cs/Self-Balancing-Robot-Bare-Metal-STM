#pragma once

#include "common.h"

typedef struct
{
    float ACCEL_X;
    float ACCEL_Y;
    float ACCEL_Z;

    float GYRO_X;
    float GYRO_Y;
    float GYRO_Z;

} MPU_Reading;

void calibrate_sensors(void);

void read_sensor_value(MPU_Reading *reading);
