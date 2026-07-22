#include <stdint.h>

/*=========================================================
 * External Symbols from Linker Script
 *=========================================================*/

extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;

extern uint32_t _sbss;
extern uint32_t _ebss;

extern uint32_t _estack;

/*=========================================================
 * External Functions
 *=========================================================*/

extern int main(void);
extern void SysTick_Handler(void);

/*=========================================================
 * Reset Handler
 *=========================================================*/

__attribute__((noreturn))
void _reset(void)
{
    /* Copy initialized data (.data) from Flash to RAM */

    uint32_t *src = &_sidata;
    uint32_t *dst = &_sdata;

    while (dst < &_edata)
    {
        *dst++ = *src++;
    }

    /* Zero initialize the .bss section */

    dst = &_sbss;

    while (dst < &_ebss)
    {
        *dst++ = 0;
    }

    /* Jump to main */

    main();

    while (1)
    {
    }
}

/*=========================================================
 * Vector Table
 *=========================================================*/

void *const vector_table[16 + 91]
__attribute__((section(".vectors"), used))
=
{
    [0]  = (void *)&_estack,
    [1]  = (void *)&_reset,

    /* Cortex-M Exceptions */

    [15] = (void *)&SysTick_Handler,
};
