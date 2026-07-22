#pragma once

#include "stm32f103xx.h"

void i2c_init(void);

void i2c_write(uint8_t addr,
               uint8_t reg,
               uint8_t data);

void i2c1_read_burst(uint8_t slave_addr,
                     uint8_t reg_addr,
                     uint8_t *buffer,
                     uint16_t size);
