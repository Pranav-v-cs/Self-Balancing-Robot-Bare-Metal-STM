#pragma once

#include "common.h"

typedef struct
{
    float Kp;
    float Ki;
    float Kd;

    float integral;
    float previousError;

    float outputMin;
    float outputMax;

} PIDController;

void pid_init(PIDController *pid,
              float kp,
              float ki,
              float kd,
              float outputMin,
              float outputMax);

float pid_update(PIDController *pid,
                 float setpoint,
                 float measurement,
                 float dt);
