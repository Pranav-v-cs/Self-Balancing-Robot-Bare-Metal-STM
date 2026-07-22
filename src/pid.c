#include "pid.h"

/*=========================================================
 * PID Controller Initialization
 *=========================================================*/

void pid_init(PIDController *pid,
              float kp,
              float ki,
              float kd,
              float outputMin,
              float outputMax)
{
    /* PID Gains */

    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;

    /* Controller State */

    pid->integral = 0.0f;
    pid->previousError = 0.0f;

    /* Output Limits */

    pid->outputMin = outputMin;
    pid->outputMax = outputMax;
}

/*=========================================================
 * PID Controller Update
 *=========================================================*/

float pid_update(PIDController *pid,
                 float setpoint,
                 float measurement,
                 float dt)
{
    /* Current Error */

    float error = setpoint - measurement;

    /* Integral Term */

    pid->integral += error * dt;

    /* Derivative Term */

    float derivative =
        (error - pid->previousError) / dt;

    /* PID Output */

    float output =
        pid->Kp * error +
        pid->Ki * pid->integral +
        pid->Kd * derivative;

    /* Save Error */

    pid->previousError = error;

    /* Output Saturation */

    if (output > pid->outputMax)
        output = pid->outputMax;

    if (output < pid->outputMin)
        output = pid->outputMin;

    return output;
}
