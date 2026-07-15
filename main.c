#include <stdint.h>

typedef struct {
  volatile uint32_t CONTROL, LOAD, VAL, CALIB;
} SysTick_Reg;

typedef struct {
  volatile uint32_t CR1, CR2, OAR1, OAR2, DR, SR1, SR2, CCR, TRISE;
} I2C_Reg;

typedef struct {
  volatile uint32_t CRL, CRH, IDR, ODR, BSRR, BRR, LCKR;
} GPIO_Reg;

#define RCC_BASE_ADDRESS 0x40021000
#define GPIOB_BASE_ADDRESS 0x40010C00
#define GPIOC_BASE_ADDRESS 0x40011000
#define I2C1_BASE_ADDRESS 0x40005400
#define SYSTICK_BASE_ADDRESS 0xE000E010UL

#define RCC_APB1ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x1C))
#define RCC_APB2ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x18))

#define SYSTICK_PTR (*(SysTick_Reg *)(SYSTICK_BASE_ADDRESS))
#define I2C1 (*(I2C_Reg *)(I2C1_BASE_ADDRESS))
#define GPIOB (*(GPIO_Reg *)(GPIOB_BASE_ADDRESS))
#define GPIOC (*(GPIO_Reg *)(GPIOC_BASE_ADDRESS))

#define MPU6050_ADDR 0x68
#define PWR_MGMT_1 0x6B
#define ACCEL_XOUT_H 0x3B

// #define SCB_VTOR (*(volatile uint32_t *)(0xE000ED08U))
volatile uint32_t ticks = 0;
void SysTick_Handler(void) { ticks++; }

void delay(uint32_t count) {
  uint32_t start = ticks;
  while ((ticks - start) < count)
    __asm__ volatile("nop");
}

void gpio_init() {
  RCC_APB2ENR |= (1U << 4);

  GPIOC.CRH &= ~(0xFU << 20);
  GPIOC.CRH |= (0x2U << 20);
}

void systick_init() {
  SYSTICK_PTR.CONTROL = 0;
  SYSTICK_PTR.LOAD = 7999U;
  SYSTICK_PTR.VAL = 0;
  SYSTICK_PTR.CONTROL = (1 << 2) | (1 << 1) | (1 << 0);
}

void i2c_init() {
  RCC_APB2ENR |= (1U << 3);
  RCC_APB1ENR |= (1U << 21);

  GPIOB.CRL |= (3U << 24) | (3U << 26);

  I2C1.CR1 |= (1U << 15);
  I2C1.CR1 &= ~(1U << 15);

  I2C1.CR2 = 36;
  I2C1.CCR = 180;
  I2C1.TRISE = 37;
  I2C1.CR1 |= (1U << 0);
}

void i2c_write(uint8_t addr, uint8_t reg, uint8_t data) {}

void i2c_read() { ; }

void calibrate_sensors() {}

int main(void) {
  gpio_init();
  i2c_init();

  while (1) {
    GPIOC.BSRR = (1U << 13);
    delay(1000);
    GPIOC.BSRR = (1U << 29);
    delay(1000);
  }
  while (1)
    ;
}
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;

__attribute__((noreturn)) void _reset(void) {

  // 1. Tell the CPU hardware exactly where the Vector Table sits in FLASH
  // SCB_VTOR = 0x08000000U;

  // 2. Pure C Copy Loop: Copy initialized global variables from FLASH to SRAM
  uint32_t *src = &_sidata;
  uint32_t *dst = &_sdata;
  while (dst < &_edata) {
    *dst++ = *src++;
  }

  // 3. Pure C Zero Loop: Clear uninitialized memory variables to 0 in SRAM
  dst = &_sbss;
  while (dst < &_ebss) {
    *dst++ = 0;
  }
  calibrate_sensors();
  main();
  while (1)
    ;
}

void *const tab[16 + 91] __attribute__((section(".vectors"), used)) = {
    [0] = (void *)&_estack,
    [1] = (void *)&_reset,
    [15] = (void *)&SysTick_Handler};
