#include "systick.h"
#include "config.h"

/*=========================================================
 * Private Variables
 *=========================================================*/

volatile uint32_t ticks = 0;

/*=========================================================
 * Interrupt Service Routine
 *=========================================================*/

void SysTick_Handler(void)
{
    ticks++;
}

/*=========================================================
 * Delay Function
 *=========================================================*/

void delay(uint32_t ms)
{
    uint32_t start = ticks;

    while ((ticks - start) < ms)
    {
        __asm__ volatile("nop");
    }
}

/*=========================================================
 * SysTick Initialization
 *=========================================================*/

void systick_init(void)
{
    /* Disable SysTick during configuration */
    SYSTICK_PTR.CONTROL = 0;

    /* Reload value for 1 ms tick @ 8 MHz */
    SYSTICK_PTR.LOAD = 7999U;

    /* Clear current counter */
    SYSTICK_PTR.VAL = 0;

    /*
     * Bit 2 : Processor Clock
     * Bit 1 : Enable Interrupt
     * Bit 0 : Enable Counter
     */
    SYSTICK_PTR.CONTROL = (1U << 2) |
                          (1U << 1) |
                          (1U << 0);
}
