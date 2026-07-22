#pragma once

#include "common.h"

/* =========================
   Register Structures
   ========================= */

typedef struct
{
    volatile uint32_t CONTROL;
    volatile uint32_t LOAD;
    volatile uint32_t VAL;
    volatile uint32_t CALIB;
} SysTick_Reg;

typedef struct
{
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t OAR1;
    volatile uint32_t OAR2;
    volatile uint32_t DR;
    volatile uint32_t SR1;
    volatile uint32_t SR2;
    volatile uint32_t CCR;
    volatile uint32_t TRISE;
} I2C_Reg;

typedef struct
{
    volatile uint32_t CRL;
    volatile uint32_t CRH;
    volatile uint32_t IDR;
    volatile uint32_t ODR;
    volatile uint32_t BSRR;
    volatile uint32_t BRR;
    volatile uint32_t LCKR;
} GPIO_Reg;

typedef struct
{
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t SMCR;
    volatile uint32_t DIER;
    volatile uint32_t SR;
    volatile uint32_t EGR;
    volatile uint32_t CCMR1;
    volatile uint32_t CCMR2;
    volatile uint32_t CCER;
    volatile uint32_t CNT;
    volatile uint32_t PSC;
    volatile uint32_t ARR;
    volatile uint32_t RCR;
    volatile uint32_t CCR1;
    volatile uint32_t CCR2;
    volatile uint32_t CCR3;
    volatile uint32_t CCR4;
} TIM_Reg;

typedef struct
{
    volatile uint32_t SR;
    volatile uint32_t DR;
    volatile uint32_t BRR;
    volatile uint32_t CR1;
    volatile uint32_t CR2;
    volatile uint32_t CR3;
    volatile uint32_t GTPR;
} USART_Reg;

/* =========================
   Base Addresses
   ========================= */

#define RCC_BASE_ADDRESS     0x40021000
#define GPIOA_BASE_ADDRESS   0x40010800
#define GPIOB_BASE_ADDRESS   0x40010C00
#define GPIOC_BASE_ADDRESS   0x40011000
#define I2C1_BASE_ADDRESS    0x40005400
#define TIM2_BASE_ADDRESS    0x40000000
#define USART1_BASE_ADDRESS  0x40013800
#define SYSTICK_BASE_ADDRESS 0xE000E010UL

/* =========================
   RCC Registers
   ========================= */

#define RCC_APB1ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x1C))
#define RCC_APB2ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x18))

/* =========================
   Peripheral Pointers
   ========================= */

#define GPIOA (*(volatile GPIO_Reg *)(GPIOA_BASE_ADDRESS))
#define GPIOB (*(volatile GPIO_Reg *)(GPIOB_BASE_ADDRESS))
#define GPIOC (*(volatile GPIO_Reg *)(GPIOC_BASE_ADDRESS))

#define I2C1 (*(volatile I2C_Reg *)(I2C1_BASE_ADDRESS))

#define USART1 (*(volatile USART_Reg *)(USART1_BASE_ADDRESS))

#define TIM2 (*(volatile TIM_Reg *)(TIM2_BASE_ADDRESS))

#define SYSTICK_PTR (*(volatile SysTick_Reg *)(SYSTICK_BASE_ADDRESS))

/* =========================
   MPU6050 Registers
   ========================= */

#define MPU6050_ADDR 0x68

#define PWR_MGMT_1 0x6B
#define ACCEL_XOUT_H 0x3B
