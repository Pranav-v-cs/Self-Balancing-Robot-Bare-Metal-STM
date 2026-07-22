#pragma once

#include "stm32f103xx.h"

extern volatile uint32_t ticks;

void systick_init(void);

void delay(uint32_t ms);
