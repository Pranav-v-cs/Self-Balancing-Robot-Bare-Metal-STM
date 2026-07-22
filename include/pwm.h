#pragma once

#include "stm32f103xx.h"

void pwm_init(void);

void pwm_set_duty_cycle(uint16_t pulse_width_us);
