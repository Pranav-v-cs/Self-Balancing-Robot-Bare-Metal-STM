#pragma once

#include "common.h"
#include "pid.h"

#define UART_SYNC_TX  0xAA
#define UART_SYNC_RX  0xBB

void uart_init(void);

uint8_t uart_data_available(void);

void read_gain(PIDController *pid);

void write_data(float accel_angle,
                float gyro_angle,
                float kalman_angle,
                float pid_output,
                float pwm_out,
                uint32_t ticks);
