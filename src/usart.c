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
 * Write Telemetry (MCU → ESP)
 *
 * Packet: [0xAA][accel:4][gyro:4][kalman:4][pid:4][pwm:4][ticks:4][checksum:1]
 *=========================================================*/

void write_data(float accel_angle,
                float gyro_angle,
                float kalman_angle,
                float pid_output,
                float pwm_out,
                uint32_t ticks)
{
    uint8_t buf[26];

    buf[0] = UART_SYNC_TX;

    /* Pack floats (little-endian, same as ARM) */

    for (uint32_t i = 0; i < 4; i++)
    {
        buf[1  + i] = ((uint8_t *)&accel_angle)[i];
        buf[5  + i] = ((uint8_t *)&gyro_angle)[i];
        buf[9  + i] = ((uint8_t *)&kalman_angle)[i];
        buf[13 + i] = ((uint8_t *)&pid_output)[i];
        buf[17 + i] = ((uint8_t *)&pwm_out)[i];
    }

    /* Pack ticks (little-endian) */

    buf[21] = (uint8_t)(ticks);
    buf[22] = (uint8_t)(ticks >> 8);
    buf[23] = (uint8_t)(ticks >> 16);
    buf[24] = (uint8_t)(ticks >> 24);

    /* Compute checksum (XOR of bytes 0..24) */

    uint8_t checksum = 0;

    for (uint32_t i = 0; i < 25; i++)
        checksum ^= buf[i];

    buf[25] = checksum;

    /* Send packet */

    for (uint32_t i = 0; i < 26; i++)
    {
        while (!(USART1.SR & (1U << 7)));

        USART1.DR = buf[i];
    }
}
