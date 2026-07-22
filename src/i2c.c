#include "i2c.h"

/*=========================================================
 * I2C Initialization
 *=========================================================*/

void i2c_init(void)
{
    /* Enable clocks for GPIOB and I2C1 */
    RCC_APB2ENR |= (1U << 3);
    RCC_APB1ENR |= (1U << 21);

    /*
     * Configure PB6 (SCL) and PB7 (SDA)
     * Alternate Function Open-Drain
     * Output Speed = 50 MHz
     */

    GPIOB.CRL &= ~(0xFFU << 24);
    GPIOB.CRL |=  (0xFFU << 24);

    /* Reset I2C Peripheral */

    I2C1.CR1 |=  (1U << 15);
    I2C1.CR1 &= ~(1U << 15);

    /* Configure for 100 kHz (assuming APB1 = 8 MHz) */

    I2C1.CR2   = 8;
    I2C1.CCR   = 40;
    I2C1.TRISE = 9;

    /* Enable I2C */

    I2C1.CR1 |= (1U << 0);
}

/*=========================================================
 * Write One Byte
 *=========================================================*/

void i2c_write(uint8_t addr,
               uint8_t reg,
               uint8_t data)
{
    /* Generate START */

    I2C1.CR1 |= (1U << 8);

    while (!(I2C1.SR1 & (1U << 0)));

    /* Send slave address (Write) */

    I2C1.DR = (addr << 1);

    while (!(I2C1.SR1 & (1U << 1)));

    while (!(I2C1.SR1 & (1U << 7)));

    (void)I2C1.SR2;

    /* Register Address */

    I2C1.DR = reg;

    while (!(I2C1.SR1 & (1U << 7)));

    /* Data */

    I2C1.DR = data;

    while (!(I2C1.SR1 & (1U << 2)));

    /* STOP */

    I2C1.CR1 |= (1U << 9);
}

/*=========================================================
 * Burst Read
 *=========================================================*/

void i2c1_read_burst(uint8_t slave_addr,
                     uint8_t reg_addr,
                     uint8_t *buffer,
                     uint16_t size)
{
    /*------------- Write Register Address -------------*/

    I2C1.CR1 |= (1U << 8);

    while (!(I2C1.SR1 & (1U << 0)));

    I2C1.DR = (slave_addr << 1);

    while (!(I2C1.SR1 & (1U << 1)));

    (void)I2C1.SR2;

    while (!(I2C1.SR1 & (1U << 7)));

    I2C1.DR = reg_addr;

    while (!(I2C1.SR1 & (1U << 2)));

    /*------------- Repeated START -------------*/

    I2C1.CR1 |= (1U << 8);

    while (!(I2C1.SR1 & (1U << 0)));

    I2C1.DR = (slave_addr << 1) | 1;

    while (!(I2C1.SR1 & (1U << 1)));

    (void)I2C1.SR2;

    /* Enable ACK */

    I2C1.CR1 |= (1U << 10);

    /*------------- Read Bytes -------------*/

    for (uint16_t i = 0; i < size; i++)
    {
        if (i == (size - 1))
        {
            /* Last byte */

            I2C1.CR1 &= ~(1U << 10);

            I2C1.CR1 |= (1U << 9);
        }

        while (!(I2C1.SR1 & (1U << 6)));

        buffer[i] = I2C1.DR;
    }
}

