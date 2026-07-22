#include "kalman.h"
#include "config.h"

/*=========================================================
 * Kalman Filter Initialization
 *=========================================================*/

void kalman_filter_init(KalmanFilter *kf)
{
    /* Initial State */
    kf->angle = 0.0f;
    kf->bias  = 0.0f;

    /* Initial Covariance Matrix */
    kf->P[0][0] = 0.0f;
    kf->P[0][1] = 0.0f;
    kf->P[1][0] = 0.0f;
    kf->P[1][1] = 0.0f;

    /* Process Noise */
    kf->Q_angle = 0.001f;
    kf->Q_bias  = 0.003f;

    /* Measurement Noise */
    kf->R_measure = 0.03f;
}

/*=========================================================
 * Kalman Filter Update
 *=========================================================*/

float kalman_filter_update(KalmanFilter *kf,
                           float accelAngle,
                           float gyroRate,
                           float dt)
{
    /* Predict */

    gyroRate -= kf->bias;

    kf->angle += gyroRate * dt;

    kf->P[0][0] += dt *
                   (
                       dt * kf->P[1][1]
                       - kf->P[0][1]
                       - kf->P[1][0]
                       + kf->Q_angle
                   );

    kf->P[0][1] -= dt * kf->P[1][1];
    kf->P[1][0] -= dt * kf->P[1][1];
    kf->P[1][1] += kf->Q_bias * dt;

    /* Innovation */

    float y = accelAngle - kf->angle;

    /* Innovation Covariance */

    float S = kf->P[0][0] + kf->R_measure;

    /* Kalman Gain */

    float K0 = kf->P[0][0] / S;
    float K1 = kf->P[1][0] / S;

    /* Correct State */

    kf->angle += K0 * y;
    kf->bias  += K1 * y;

    /* Save Covariance */

    float P00 = kf->P[0][0];
    float P01 = kf->P[0][1];

    /* Correct Covariance Matrix */

    kf->P[0][0] -= K0 * P00;
    kf->P[0][1] -= K0 * P01;
    kf->P[1][0] -= K1 * P00;
    kf->P[1][1] -= K1 * P01;

    return kf->angle;
}
