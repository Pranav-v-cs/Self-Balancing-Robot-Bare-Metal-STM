#include <stdint.h>

// ============================================================================
// 1. HARDWARE REGISTER STRUCTURES
// These structs map exactly to the memory layout of the STM32 hardware blocks.
// 'volatile' ensures the compiler doesn't optimize away memory accesses, 
// as hardware registers can change outside of the software's control.
// ============================================================================

typedef struct {
  volatile uint32_t CONTROL, LOAD, VAL, CALIB;
} SysTick_Reg;

typedef struct {
  volatile uint32_t CR1, CR2, OAR1, OAR2, DR, SR1, SR2, CCR, TRISE;
} I2C_Reg;

typedef struct {
  volatile uint32_t CRL, CRH, IDR, ODR, BSRR, BRR, LCKR;
} GPIO_Reg;

// NEW: Timer structure required for hardware PWM generation
typedef struct {
  volatile uint32_t CR1, CR2, SMCR, DIER, SR, EGR, CCMR1, CCMR2, 
                    CCER, CNT, PSC, ARR, RCR, CCR1, CCR2, CCR3, CCR4;
} TIM_Reg;

typedef struct {
  float ACCEL_X, ACCEL_Y, ACCEL_Z, GYRO_X, GYRO_Y, GYRO_Z;
} MPU_Reading;

// ============================================================================
// 2. GLOBAL VARIABLES
// ============================================================================
int32_t accel_x_offset = 0;
int32_t accel_y_offset = 0;
int32_t accel_z_offset = 0;

int32_t gyro_x_offset = 0;
int32_t gyro_y_offset = 0;
int32_t gyro_z_offset = 0;

volatile uint32_t ticks = 0; // Incremented by SysTick interrupt every 1ms

// ============================================================================
// 3. MEMORY MAP DEFINITIONS (STM32F103)
// ============================================================================
#define RCC_BASE_ADDRESS     0x40021000
#define GPIOA_BASE_ADDRESS   0x40010800 // Added for PWM (PA0)
#define GPIOB_BASE_ADDRESS   0x40010C00
#define GPIOC_BASE_ADDRESS   0x40011000
#define I2C1_BASE_ADDRESS    0x40005400
#define TIM2_BASE_ADDRESS    0x40000000 // Added for PWM (Timer 2)
#define SYSTICK_BASE_ADDRESS 0xE000E010UL

// Reset and Clock Control (RCC) Registers
#define RCC_APB1ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x1C))
#define RCC_APB2ENR (*(volatile uint32_t *)(RCC_BASE_ADDRESS + 0x18))

// Hardware Peripheral Pointers
#define SYSTICK_PTR (*(volatile SysTick_Reg *)(SYSTICK_BASE_ADDRESS))
#define I2C1        (*(volatile I2C_Reg *)(I2C1_BASE_ADDRESS))
#define GPIOA       (*(volatile GPIO_Reg *)(GPIOA_BASE_ADDRESS))
#define GPIOB       (*(volatile GPIO_Reg *)(GPIOB_BASE_ADDRESS))
#define GPIOC       (*(volatile GPIO_Reg *)(GPIOC_BASE_ADDRESS))
#define TIM2        (*(volatile TIM_Reg *)(TIM2_BASE_ADDRESS))

// MPU6050 Registers
#define MPU6050_ADDR 0x68
#define PWR_MGMT_1   0x6B
#define ACCEL_XOUT_H 0x3B

// ============================================================================
// 4. TIMING FUNCTIONS
// ============================================================================

// Interrupt Service Routine for SysTick. Fires every time the counter reaches 0.
void SysTick_Handler(void) { 
  ticks++; 
}

// Blocking delay function based on the 1ms SysTick increments.
void delay(uint32_t count) {
  uint32_t start = ticks;
  while ((ticks - start) < count)
    __asm__ volatile("nop"); // "No operation" prevents aggressive compiler optimization
}

// Configures the ARM Cortex-M system timer to fire an interrupt every 1ms
void systick_init() {
  SYSTICK_PTR.CONTROL = 0;       // Disable timer during setup
  SYSTICK_PTR.LOAD = 7999U;      // Assuming 8MHz clock: 8000 ticks = 1 millisecond
  SYSTICK_PTR.VAL = 0;           // Clear current value
  SYSTICK_PTR.CONTROL = (1 << 2) | (1 << 1) | (1 << 0); // Core clock | Interrupt Enable | Enable
}

// ============================================================================
// 5. INITIALIZATION FUNCTIONS
// ============================================================================

void gpio_init() {
  // Enable clock for GPIOC (Bit 4 on APB2 bus)
  RCC_APB2ENR |= (1U << 4);

  // Configure PC13 (typically the onboard LED) as Push-Pull Output (Max 2MHz)
  GPIOC.CRH &= ~(0xFU << 20); // Clear configuration bits for Pin 13
  GPIOC.CRH |= (0x2U << 20);  // 0010: General purpose output push-pull, 2MHz
}

void i2c_init() {
  // Enable clock for GPIOB (Bit 3) and I2C1 (Bit 21 on APB1)
  RCC_APB2ENR |= (1U << 3);
  RCC_APB1ENR |= (1U << 21);

  // Configure PB6 (SCL) and PB7 (SDA) as Alternate Function Open-Drain
  GPIOB.CRL &= ~(0xFFU << 24); // Clear bits 24-31
  GPIOB.CRL |= (0xFFU << 24);  // 1111 1111: AF Open Drain, 50MHz speed for both pins

  // Reset I2C peripheral
  I2C1.CR1 |= (1U << 15);
  I2C1.CR1 &= ~(1U << 15);

  // Configure I2C speed (Assumes 8MHz peripheral clock)
  I2C1.CR2 = 8;        // 8MHz APB1 clock frequency
  I2C1.CCR = 40;       // Clock control register (100kHz standard mode calculation)
  I2C1.TRISE = 9;      // Maximum rise time
  
  // Enable I2C peripheral
  I2C1.CR1 |= (1U << 0);
}

// ============================================================================
// 6. NEW: PWM FUNCTIONS
// ============================================================================

void pwm_init() {
  // 1. Enable Clocks: Timer 2 (APB1 bit 0) and GPIOA (APB2 bit 2)
  RCC_APB1ENR |= (1U << 0);
  RCC_APB2ENR |= (1U << 2);

  // 2. Configure PA0 (Timer 2 Channel 1) as Alternate Function Push-Pull
  GPIOA.CRL &= ~(0xFU << 0); // Clear configuration for PA0
  GPIOA.CRL |= (0xBU << 0);  // 1011: AF Push-Pull, 50MHz

  // 3. Configure Timer Frequency and Period
  // Assuming 8MHz system clock:
  TIM2.PSC = 7;      // Prescaler: 8MHz / (7 + 1) = 1MHz timer clock (1 tick = 1us)
  TIM2.ARR = 1000;   // Auto-reload: 1000 ticks = 1ms period (1000Hz PWM frequency)

  // 4. Configure PWM Mode
  // CCMR1 configures Channel 1. Bits 6:4 = 110 (PWM mode 1). Bit 3 = 1 (Preload enable)
  TIM2.CCMR1 &= ~(0x7U << 4); 
  TIM2.CCMR1 |= (0x6U << 4) | (1U << 3);

  // 5. Enable the output on Channel 1
  TIM2.CCER |= (1U << 0); // CC1E: Capture/Compare 1 output enable

  // 6. Start the Timer
  TIM2.CR1 |= (1U << 0);  // CEN: Counter enable
}

void pwm_set_duty_cycle(uint16_t pulse_width_us) {
  // Duty cycle is determined by comparing the counter (CNT) against this register.
  // Because our ARR is 1000, passing 500 yields a 50% duty cycle.
  if(pulse_width_us > 1000) pulse_width_us = 1000; // Cap at max period
  TIM2.CCR1 = pulse_width_us; 
}

// ============================================================================
// 7. I2C COMMUNICATION & MPU6050
// ============================================================================

// Writes a single byte to a specific register on the I2C slave
void i2c_write(uint8_t addr, uint8_t reg, uint8_t data) {
  I2C1.CR1 |= (1U << 8); // Generate START condition
  while (!(I2C1.SR1 & (1U << 0))); // Wait until START is sent

  I2C1.DR = (addr << 1); // Send slave address (Write mode = bit 0 clear)
  while (!(I2C1.SR1 & (1U << 1))); // Wait until address is matched (ADDR flag)
  while (!(I2C1.SR1 & (1U << 7))); // Wait for Transmit Empty (TXE)
  (void)I2C1.SR2; // Reading SR2 clears the ADDR flag

  I2C1.DR = reg; // Send the register address we want to write to
  while (!(I2C1.SR1 & (1U << 7))); 

  I2C1.DR = data; // Send the actual data byte
  while (!(I2C1.SR1 & (1U << 2))); // Wait for Byte Transfer Finished (BTF)

  I2C1.CR1 |= (1U << 9); // Generate STOP condition
}

// Reads multiple bytes sequentially without releasing the I2C bus
void i2c1_read_burst(uint8_t slave_addr, uint8_t reg_addr, uint8_t *buffer, uint16_t size) {
  // Phase 1: Tell slave which register we want to read from
  I2C1.CR1 |= (1U << 8); 
  while (!(I2C1.SR1 & (1U << 0)));
  
  I2C1.DR = (slave_addr << 1); 
  while (!(I2C1.SR1 & (1U << 1)));
  (void)I2C1.SR2;
  
  while (!(I2C1.SR1 & (1U << 7)));
  I2C1.DR = reg_addr; 
  while (!(I2C1.SR1 & (1U << 2))); 

  // Phase 2: Restart bus in Read Mode
  I2C1.CR1 |= (1U << 8); 
  while (!(I2C1.SR1 & (1U << 0)));
  
  I2C1.DR = (slave_addr << 1) | 1; // Read Flag (1)
  while (!(I2C1.SR1 & (1U << 1)));
  (void)I2C1.SR2;

  I2C1.CR1 |= (1U << 10); // Enable hardware ACKing

  for (uint16_t i = 0; i < size; i++) {
    if (i == (size - 1)) {
      I2C1.CR1 &= ~(1U << 10); // NACK the last byte to tell slave to stop sending
      I2C1.CR1 |= (1U << 9);   // Generate STOP condition
    }
    while (!(I2C1.SR1 & (1U << 6))); // Wait for Receive Buffer Not Empty (RXNE)
    buffer[i] = I2C1.DR; 
  }
}

// ... calibrate_sensors() and read_sensor_value() remain largely the same, 
// they parse raw 16-bit I2C data into float values based on sensor sensitivity.

// ============================================================================
// 8. MAIN EXECUTION
// ============================================================================
int main(void) {
  systick_init(); // Boot the timing engine
  gpio_init();    // Setup LED pin
  i2c_init();     // Setup I2C hardware
  pwm_init();     // NEW: Boot up the timer for PWM
  delay(50);

  // Wake up MPU6050 (clears sleep mode bit)
  i2c_write(MPU6050_ADDR, PWR_MGMT_1, 0x00);
  delay(50);

  // calibrate_sensors(); // (Function hidden for brevity, assumes it's defined above)

  MPU_Reading reading;
  uint16_t pwm_val = 0;

  while (1) {
    // read_sensor_value(&reading);

    // Fade an LED connected to PA0 by sweeping the PWM duty cycle
    pwm_set_duty_cycle(pwm_val);
    pwm_val += 100;
    if(pwm_val > 1000) pwm_val = 0;

    // Toggle PC13 LED
    GPIOC.BSRR = (1U << 13); // Set pin high
    delay(100);
    GPIOC.BSRR = (1U << 29); // Reset pin low (Bit 13 + 16)
    delay(100);
  }
}

// ============================================================================
// 9. STARTUP & VECTOR TABLE
// These map the memory and boot the processor before main() ever runs.
// ============================================================================
extern uint32_t _sidata, _sdata, _edata, _sbss, _ebss, _estack;

__attribute__((noreturn)) void _reset(void) {
  // Copy initialized variables (.data) from Flash to RAM
  uint32_t *src = &_sidata;
  uint32_t *dst = &_sdata;
  while (dst < &_edata) { *dst++ = *src++; }

  // Zero out uninitialized variables (.bss) in RAM
  dst = &_sbss;
  while (dst < &_ebss) { *dst++ = 0; }
  
  main();
  while (1);
}

// The Vector Table tells the CPU where to find interrupt handlers
void *const tab[16 + 91] __attribute__((section(".vectors"), used)) = {
    [0] = (void *)&_estack,
    [1] = (void *)&_reset,
    [15] = (void *)&SysTick_Handler // Links our C function to the hardware interrupt
};