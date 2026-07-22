#pragma once

#include "common.h"
#include "pid.h"

#define UART_SYNC_TX  0xAA
#define UART_SYNC_RX  0xBB

void uart_init(void);

uint8_t uart_data_available(void);

void read_gain(PIDController *pid);

void write_data(uint32_t timestamp,
                float accel_angle,
                float pid_output,
                float kalman_angle);
