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

typedef struct {
  float ACCEL_X, ACCEL_Y, ACCEL_Z, GYRO_X, GYRO_Y, GYRO_Z;
} MPU_Reading;

// Global calibration offsets
int32_t accel_x_offset = 0;
int32_t accel_y_offset = 0;
int32_t accel_z_offset = 0;

int32_t gyro_x_offset = 0;
int32_t gyro_y_offset = 0;
int32_t gyro_z_offset = 0;

#define RCC_BASE_ADDRESS 0x40021000
#define GPIOB_BASE_ADDRESS 0x40010C00
#define GPIOC_BASE_ADDRESS 0x40011000
#define I2C1_BASE_ADDRESS 0x40005400
#define SYSTICK_BASE_ADDRESS 0xE000E010UL

#define RCC_APB1ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x1C))
#define RCC_APB2ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x18))

#define SYSTICK_PTR (*(volatile SysTick_Reg *)(SYSTICK_BASE_ADDRESS))
#define I2C1 (*(volatile I2C_Reg *)(I2C1_BASE_ADDRESS))
#define GPIOB (*(volatile GPIO_Reg *)(GPIOB_BASE_ADDRESS))
#define GPIOC (*(volatile GPIO_Reg *)(GPIOC_BASE_ADDRESS))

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

  GPIOB.CRL &= ~(0xFFU << 24);
  GPIOB.CRL |= (0xFFU << 24);

  I2C1.CR1 |= (1U << 15);
  I2C1.CR1 &= ~(1U << 15);

  I2C1.CR2 = 8;
  I2C1.CCR = 40;
  I2C1.TRISE = 9;
  I2C1.CR1 |= (1U << 0);
}

void i2c_write(uint8_t addr, uint8_t reg, uint8_t data) {
  I2C1.CR1 |= (1U << 8);
  while (!(I2C1.SR1 & (1U << 0)))
    ;

  I2C1.DR = (addr << 1);
  while (!(I2C1.SR1 & (1U << 1)))
    ;
  while (!(I2C1.SR1 & (1U << 7))) // Wait for TXE (Transmit Empty) first!
    ;
  (void)I2C1.SR2;

  while (!(I2C1.SR1 & (1U << 7)))
    ;
  I2C1.DR = reg;

  while (!(I2C1.SR1 & (1U << 7)))
    ;
  I2C1.DR = data;

  while (!(I2C1.SR1 & (1U << 2)))
    ;
  I2C1.CR1 |= (1U << 9);
}

void i2c1_read_burst(uint8_t slave_addr, uint8_t reg_addr, uint8_t *buffer,
                     uint16_t size) {
  // Phase 1: Tell the slave what internal register address we want
  I2C1.CR1 |= (1U << 8); // Generate START
  while (!(I2C1.SR1 & (1U << 0)))
    ;
  I2C1.DR = (slave_addr << 1); // Write Flag (0)
  while (!(I2C1.SR1 & (1U << 1)))
    ;
  (void)I2C1.SR2;
  while (!(I2C1.SR1 & (1U << 7)))
    ;
  I2C1.DR = reg_addr; // Send requested memory index
  while (!(I2C1.SR1 & (1U << 2)))
    ; // Wait for byte transfer to finish

  // Phase 2: Restart the bus in Read Mode
  I2C1.CR1 |= (1U << 8); // Generate Repeated START
  while (!(I2C1.SR1 & (1U << 0)))
    ;
  I2C1.DR = (slave_addr << 1) | 1; // Read Flag (1)
  while (!(I2C1.SR1 & (1U << 1)))
    ;
  (void)I2C1.SR2;

  I2C1.CR1 |= (1U << 10); // Enable ACKing on reads

  for (uint16_t i = 0; i < size; i++) {
    if (i == (size - 1)) {
      I2C1.CR1 &= ~(1U << 10); // Disable ACK on the very last byte (NACK)
      I2C1.CR1 |= (1U << 9); // Generate STOP right before pulling the last byte
    }
    while (!(I2C1.SR1 & (1U << 6)))
      ;                  // Wait for RXNE (Receive Buffer Not Empty)
    buffer[i] = I2C1.DR; // Move data out of register to buffer
  }
}

void calibrate_sensors() {
  uint8_t raw_buffer[14];
  int16_t r_ax, r_ay, r_az, r_gx, r_gy, r_gz;

  int32_t sum_ax = 0, sum_ay = 0, sum_az = 0;
  int32_t sum_gx = 0, sum_gy = 0, sum_gz = 0;

  uint16_t num_samples = 200;

  for (uint16_t i = 0; i < num_samples; i++) {
    i2c1_read_burst(MPU6050_ADDR, 0x3B, raw_buffer, 14);

    r_ax = (int16_t)((raw_buffer[0] << 8) | raw_buffer[1]);
    r_ay = (int16_t)((raw_buffer[2] << 8) | raw_buffer[3]);
    r_az = (int16_t)((raw_buffer[4] << 8) | raw_buffer[5]);

    r_gx = (int16_t)((raw_buffer[8] << 8) | raw_buffer[9]);
    r_gy = (int16_t)((raw_buffer[10] << 8) | raw_buffer[11]);
    r_gz = (int16_t)((raw_buffer[12] << 8) | raw_buffer[13]);

    sum_ax += r_ax;
    sum_ay += r_ay;
    sum_az += r_az;
    sum_gx += r_gx;
    sum_gy += r_gy;
    sum_gz += r_gz;

    delay(2);
  }

  // Calculate averages
  accel_x_offset = sum_ax / num_samples;
  accel_y_offset = sum_ay / num_samples;
  // CRITICAL: Accel Z experiences 1g gravity at rest.
  // We only offset the deviation away from perfect 1g (16384).
  accel_z_offset = (sum_az / num_samples) - 16384;

  gyro_x_offset = sum_gx / num_samples;
  gyro_y_offset = sum_gy / num_samples;
  gyro_z_offset = sum_gz / num_samples;
}

void read_sensor_value(MPU_Reading *reading) {
  uint8_t data_buffer[14];
  i2c1_read_burst(MPU6050_ADDR, ACCEL_XOUT_H, data_buffer, 14);

  reading->ACCEL_X =
      (float)(((data_buffer[0] << 8) | data_buffer[1]) - accel_x_offset) /
      16384.0f;
  reading->ACCEL_Y =
      (float)(((data_buffer[2] << 8) | data_buffer[3]) - accel_y_offset) /
      16384.0f;
  reading->ACCEL_Z =
      (float)(((data_buffer[4] << 8) | data_buffer[5]) - accel_z_offset) /
      16384.0f;

  reading->GYRO_X =
      (float)(((data_buffer[8] << 8) | data_buffer[9]) - gyro_x_offset) /
      131.0f;
  reading->GYRO_Y =
      (float)(((data_buffer[10] << 8) | data_buffer[11]) - gyro_y_offset) /
      131.0f;
  reading->GYRO_Z =
      (float)(((data_buffer[12] << 8) | data_buffer[13]) - gyro_z_offset) /
      131.0f;

  delay(1);
}

int main(void) {
  gpio_init();
  i2c_init();
  delay(50);

  i2c_write(MPU6050_ADDR, PWR_MGMT_1, 0x00);
  delay(50);

  calibrate_sensors();

  MPU_Reading reading;

  while (1) {
    read_sensor_value(&reading);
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
  main();
  while (1)
    ;
}

void *const tab[16 + 91] __attribute__((section(".vectors"), used)) = {
    [0] = (void *)&_estack,
    [1] = (void *)&_reset,
    [15] = (void *)&SysTick_Handler};
