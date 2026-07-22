#include "pwm.h"

/*=========================================================
 * PWM Initialization
 *=========================================================*/

void pwm_init(void)
{
    /* Enable clocks for TIM2 and GPIOA */

    RCC_APB1ENR |= (1U << 0);
    RCC_APB2ENR |= (1U << 2);

    /*
     * Configure PA0 (TIM2 Channel 1)
     * Alternate Function Push-Pull
     * Output Speed = 50 MHz
     */

    GPIOA.CRL &= ~(0xFU << 0);
    GPIOA.CRL |=  (0xBU << 0);

    /*
     * Timer Configuration
     *
     * System Clock : 8 MHz
     * Prescaler    : 7
     * Timer Clock  : 1 MHz
     * Tick         : 1 µs
     */

    TIM2.PSC = 7;

    /*
     * PWM Frequency
     *
     * ARR = 1000
     * Period = 1000 µs
     * Frequency = 1 kHz
     */

    TIM2.ARR = 1000;

    /*
     * PWM Mode 1
     * Enable preload register
     */

    TIM2.CCMR1 &= ~(0x7U << 4);
    TIM2.CCMR1 |=  (0x6U << 4) | (1U << 3);

    /* Enable Channel 1 Output */

    TIM2.CCER |= (1U << 0);

    /* Start Timer */

    TIM2.CR1 |= (1U << 0);
}

/*=========================================================
 * Set PWM Duty Cycle
 *=========================================================*/

void pwm_set_duty_cycle(uint16_t pulse_width_us)
{
    /* Prevent values larger than the timer period */

    if (pulse_width_us > 1000)
    {
        pulse_width_us = 1000;
    }

    TIM2.CCR1 = pulse_width_us;
}
