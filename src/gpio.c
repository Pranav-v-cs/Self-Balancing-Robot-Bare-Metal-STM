#include "gpio.h"

/*=========================================================
 * GPIO Initialization
 *=========================================================*/

void gpio_init(void)
{
    /* Enable clock for GPIOC */
    RCC_APB2ENR |= (1U << 4);

    /*
     * Configure PC13 as:
     * General Purpose Output Push-Pull
     * Output Speed = 2 MHz
     */

    GPIOC.CRH &= ~(0xFU << 20);
    GPIOC.CRH |=  (0x2U << 20);
}

/*=========================================================
 * LED Control (PC13 - Active Low)
 *=========================================================*/

void gpio_led_on(void)
{
    GPIOC.BSRR = (1U << 29);
}

void gpio_led_off(void)
{
    GPIOC.BSRR = (1U << 13);
}
