#include "usart.h"
#include "stm32f103xx.h"

/*=========================================================
 * UART Initialization (USART1, 9600 baud @ 8 MHz)
 *=========================================================*/

void uart_init(void)
{
    /* Enable clocks for GPIOA and USART1 */

    RCC_APB2ENR |= (1U << 2);
    RCC_APB2ENR |= (1U << 14);

    /*
     * Configure PA9 (TX):
     *   Alternate Function Push-Pull
     *   Output Speed = 50 MHz
     */

    GPIOA.CRH &= ~(0xFU << 4);
    GPIOA.CRH |=  (0xBU << 4);

    /*
     * Configure PA10 (RX):
     *   Floating Input
     */

    GPIOA.CRH &= ~(0xFU << 8);
    GPIOA.CRH |=  (0x1U << 8);

    /* 9600 baud @ 8 MHz: USARTDIV = 52.083 → BRR = 0x341 */

    USART1.BRR = 0x341;

    /* Enable USART, Transmitter, Receiver */

    USART1.CR1 = (1U << 13) |
                 (1U << 3)  |
                 (1U << 2);
}

/*=========================================================
 * Check if RX data is available (non-blocking)
 *=========================================================*/

uint8_t uart_data_available(void)
{
    return (USART1.SR & (1U << 5)) != 0;
}

/*=========================================================
 * Read PID Gains (PC → MCU)
 *
 * Packet: [0xBB][Kp:4][Ki:4][Kd:4][checksum:1]
 *=========================================================*/

void read_gain(PIDController *pid)
{
    uint8_t buf[14];

    for (uint32_t i = 0; i < 14; i++)
    {
        while (!(USART1.SR & (1U << 5)));

        buf[i] = USART1.DR;
    }

    /* Verify sync byte */

    if (buf[0] != UART_SYNC_RX)
        return;

    /* Verify checksum (XOR of bytes 0..12) */

    uint8_t checksum = 0;

    for (uint32_t i = 0; i < 13; i++)
        checksum ^= buf[i];

    if (checksum != buf[13])
        return;

    /* Unpack floats (little-endian, same as ARM) */

    float kp, ki, kd;

    for (uint32_t i = 0; i < 4; i++)
    {
        ((uint8_t *)&kp)[i] = buf[1 + i];
        ((uint8_t *)&ki)[i] = buf[5 + i];
        ((uint8_t *)&kd)[i] = buf[9 + i];
    }

    pid->Kp = kp;
    pid->Ki = ki;
    pid->Kd = kd;
}

/*=========================================================
 * Write Telemetry (MCU → PC)
 *
 * Packet: [0xAA][ticks:4][accel:4][output:4][kalman:4][checksum:1]
 *=========================================================*/

void write_data(uint32_t timestamp,
                float accel_angle,
                float pid_output,
                float kalman_angle)
{
    uint8_t buf[18];

    buf[0] = UART_SYNC_TX;

    /* Pack timestamp (little-endian) */

    buf[1] = (uint8_t)(timestamp);
    buf[2] = (uint8_t)(timestamp >> 8);
    buf[3] = (uint8_t)(timestamp >> 16);
    buf[4] = (uint8_t)(timestamp >> 24);

    /* Pack floats (little-endian, same as ARM) */

    for (uint32_t i = 0; i < 4; i++)
    {
        buf[5 + i]  = ((uint8_t *)&accel_angle)[i];
        buf[9 + i]  = ((uint8_t *)&pid_output)[i];
        buf[13 + i] = ((uint8_t *)&kalman_angle)[i];
    }

    /* Compute checksum (XOR of bytes 0..16) */

    uint8_t checksum = 0;

    for (uint32_t i = 0; i < 17; i++)
        checksum ^= buf[i];

    buf[17] = checksum;

    /* Send packet */

    for (uint32_t i = 0; i < 18; i++)
    {
        while (!(USART1.SR & (1U << 7)));

        USART1.DR = buf[i];
    }
}
