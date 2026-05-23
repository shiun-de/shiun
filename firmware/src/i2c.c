/*
 * i2c.c — I2C1 master, 100 kHz, blocking.
 *
 * Pins: PB8 = SCL (AF4), PB9 = SDA (AF4). RM0351 §39 + DS10198 Table 17.
 *
 * Timing word for 100 kHz with the I2C kernel clock = SYSCLK = MSI 4 MHz.
 * Per RM0351 §39.4.9 worked example for 4 MHz / 100 kHz:
 *   PRESC=0, SCLDEL=4, SDADEL=2, SCLH=15, SCLL=19. /* TODO(RM0351): verify */
 */
#include "i2c.h"
#include "stm32l4.h"

#define I2C_TIMEOUT_LOOPS  100000U

static int wait_isr(uint32_t mask)
{
    for (uint32_t i = 0; i < I2C_TIMEOUT_LOOPS; i++) {
        uint32_t isr = I2C_ISR(I2C1_BASE);
        if (isr & I2C_ISR_NACKF) {
            I2C_ICR(I2C1_BASE) = I2C_ICR_NACKCF;
            return -1;
        }
        if (isr & mask) {
            return 0;
        }
    }
    return -2;
}

void i2c_init(void)
{
    /* Clock the peripheral. */
    RCC_APB1ENR1 |= RCC_APB1ENR1_I2C1EN;

    /* PB8 (SCL) and PB9 (SDA) -> AF4, open-drain, pull-up (board also has
     * 4.7k externals — internal pulls just keep idle clean during boot). */
    uint32_t moder = GPIO_MODER(GPIOB_BASE);
    moder &= ~((3U << (8*2)) | (3U << (9*2)));
    moder |=  ((GPIO_MODE_AF << (8*2)) | (GPIO_MODE_AF << (9*2)));
    GPIO_MODER(GPIOB_BASE) = moder;

    GPIO_OTYPER(GPIOB_BASE) |= (1U << 8) | (1U << 9);

    uint32_t afrh = GPIO_AFRH(GPIOB_BASE);
    afrh &= ~((0xFU << ((8-8)*4)) | (0xFU << ((9-8)*4)));
    afrh |=  ((4U   << ((8-8)*4)) | (4U   << ((9-8)*4)));
    GPIO_AFRH(GPIOB_BASE) = afrh;

    /* Disable, configure, re-enable. */
    I2C_CR1(I2C1_BASE) = 0;
    I2C_TIMINGR(I2C1_BASE) =
        (0U  << 28) |   /* PRESC  */
        (4U  << 20) |   /* SCLDEL */
        (2U  << 16) |   /* SDADEL */
        (15U <<  8) |   /* SCLH   */
        (19U <<  0);    /* SCLL   */
    I2C_CR1(I2C1_BASE) = I2C_CR1_PE;
}

static int i2c_xfer(uint8_t addr7, uint16_t n, int read, int autoend)
{
    /* Build CR2: address, NBYTES, START, optional AUTOEND. */
    uint32_t cr2 =
        ((uint32_t)(addr7 & 0x7F) << 1) |
        ((uint32_t)n << 16) |
        I2C_CR2_START;
    if (read)    cr2 |= I2C_CR2_RD_WRN;
    if (autoend) cr2 |= I2C_CR2_AUTOEND;
    I2C_CR2(I2C1_BASE) = cr2;
    return 0;
}

int i2c_write(uint8_t addr7, const uint8_t *buf, uint16_t len)
{
    if (i2c_xfer(addr7, len, 0, 1) < 0) return -1;
    for (uint16_t i = 0; i < len; i++) {
        if (wait_isr(I2C_ISR_TXIS) < 0) return -2;
        I2C_TXDR(I2C1_BASE) = buf[i];
    }
    if (wait_isr(I2C_ISR_STOPF) < 0) return -3;
    I2C_ICR(I2C1_BASE) = I2C_ICR_STOPCF;
    return 0;
}

int i2c_read(uint8_t addr7, uint8_t *buf, uint16_t len)
{
    if (i2c_xfer(addr7, len, 1, 1) < 0) return -1;
    for (uint16_t i = 0; i < len; i++) {
        if (wait_isr(I2C_ISR_RXNE) < 0) return -2;
        buf[i] = (uint8_t)I2C_RXDR(I2C1_BASE);
    }
    if (wait_isr(I2C_ISR_STOPF) < 0) return -3;
    I2C_ICR(I2C1_BASE) = I2C_ICR_STOPCF;
    return 0;
}

int i2c_write_read(uint8_t addr7, const uint8_t *tx, uint16_t txn,
                   uint8_t *rx, uint16_t rxn)
{
    /* Write phase: no AUTOEND so we can RESTART into the read. */
    if (i2c_xfer(addr7, txn, 0, 0) < 0) return -1;
    for (uint16_t i = 0; i < txn; i++) {
        if (wait_isr(I2C_ISR_TXIS) < 0) return -2;
        I2C_TXDR(I2C1_BASE) = tx[i];
    }
    if (wait_isr(I2C_ISR_TC) < 0) return -3;

    /* Repeated start into read with AUTOEND. */
    if (i2c_xfer(addr7, rxn, 1, 1) < 0) return -4;
    for (uint16_t i = 0; i < rxn; i++) {
        if (wait_isr(I2C_ISR_RXNE) < 0) return -5;
        rx[i] = (uint8_t)I2C_RXDR(I2C1_BASE);
    }
    if (wait_isr(I2C_ISR_STOPF) < 0) return -6;
    I2C_ICR(I2C1_BASE) = I2C_ICR_STOPCF;
    return 0;
}
