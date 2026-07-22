#pragma once

#include "common.h"

typedef struct
{
    float angle;
    float bias;

    float P[2][2];

    float Q_angle;
    float Q_bias;
    float R_measure;

} KalmanFilter;

void kalman_filter_init(KalmanFilter *kf);

float kalman_filter_update(KalmanFilter *kf,
                           float accelAngle,
                           float gyroRate,
                           float dt);
