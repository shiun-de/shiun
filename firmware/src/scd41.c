/*
 * scd41.c — Sensirion SCD41 driver.
 *
 * Datasheet "SCD4x – Sensor for CO2 and RH/T". Commands are 16-bit
 * big-endian; words on the wire are uint16 + CRC-8 (poly 0x31, init
 * 0xFF, no final xor — SCD41 datasheet §3.11).
 *
 * Sampling model for Shiun: single-shot. Power-gate the sensor between
 * samples through the TPS22916 enable on PA8 (SCD41_EN, pin 26).
 */
#include "scd41.h"
#include "i2c.h"
#include "stm32l4.h"

#include <stdint.h>

#define SCD41_ADDR             0x62
#define SCD41_CMD_MEASURE_SS   0x219D    /* measure_single_shot */
#define SCD41_CMD_READ_MEAS    0xEC05    /* read_measurement   */
#define SCD41_CMD_SET_TOFF     0x241D    /* set_temperature_offset */

/* PA8 drives the load switch enable (SCD41_EN). */
#define SCD41_EN_PORT          GPIOA_BASE
#define SCD41_EN_PIN           8

static uint8_t crc8(const uint8_t *p, uint16_t n)
{
    uint8_t c = 0xFF;
    for (uint16_t i = 0; i < n; i++) {
        c ^= p[i];
        for (int b = 0; b < 8; b++) {
            c = (c & 0x80) ? (uint8_t)((c << 1) ^ 0x31) : (uint8_t)(c << 1);
        }
    }
    return c;
}

/* Crude millisecond delay using nop loops at MSI 4 MHz. Acceptable here
 * because the only wait we do is the SCD41 conversion wait (5050 ms),
 * during which we are *not* asleep — the CPU is just blocking. In a
 * later revision we move this to a STOP1 wait with RTC subseconds. */
static void delay_ms(uint32_t ms)
{
    /* MSI @ 4 MHz, ~4 cycles/loop -> 1000 iter ≈ 1 ms. Empirical, refine. */
    volatile uint32_t i;
    while (ms--) {
        for (i = 0; i < 1000; i++) {
            __nop();
        }
    }
}

void scd41_power_on(void)
{
    /* Configure PA8 as push-pull output if not already. */
    uint32_t moder = GPIO_MODER(SCD41_EN_PORT);
    moder &= ~(3U << (SCD41_EN_PIN * 2));
    moder |=  (GPIO_MODE_OUT << (SCD41_EN_PIN * 2));
    GPIO_MODER(SCD41_EN_PORT) = moder;

    GPIO_BSRR(SCD41_EN_PORT) = (1U << SCD41_EN_PIN);     /* assert high */

    /* SCD41 datasheet §3.1.1: ~1000 ms for the sensor to enter idle
     * after power-on before it will ACK on I²C. */
    delay_ms(1000);
}

void scd41_power_off(void)
{
    GPIO_BSRR(SCD41_EN_PORT) = (1U << (SCD41_EN_PIN + 16));   /* drive low */
}

static int send_cmd(uint16_t cmd)
{
    uint8_t buf[2] = { (uint8_t)(cmd >> 8), (uint8_t)cmd };
    return i2c_write(SCD41_ADDR, buf, 2);
}

int scd41_measure_single_shot(uint16_t *co2_ppm,
                              int16_t  *temp_c_x100,
                              uint16_t *rh_x100)
{
    if (send_cmd(SCD41_CMD_MEASURE_SS) < 0) return -1;

    /* Datasheet §3.5.2: 5050 ms maximum measurement time for
     * measure_single_shot. We must not poll the sensor during this
     * window — it NACKs. */
    delay_ms(5050);

    /* read_measurement then expects 9 bytes: 3 × (word + CRC). */
    uint8_t cmd[2] = { 0xEC, 0x05 };
    uint8_t rx[9];
    if (i2c_write_read(SCD41_ADDR, cmd, 2, rx, 9) < 0) return -2;

    if (crc8(&rx[0], 2) != rx[2]) return -3;
    if (crc8(&rx[3], 2) != rx[5]) return -4;
    if (crc8(&rx[6], 2) != rx[8]) return -5;

    uint16_t co2  = ((uint16_t)rx[0] << 8) | rx[1];
    uint16_t traw = ((uint16_t)rx[3] << 8) | rx[4];
    uint16_t hraw = ((uint16_t)rx[6] << 8) | rx[7];

    /* SCD41 datasheet §3.5.2 conversions, kept integer:
     *   T [°C] = -45 + 175 * traw / 65535
     *   RH [%] = 100 * hraw / 65535
     * We return *_x100 — scale before dividing to keep precision. */
    int32_t t_x100  = -4500 + (int32_t)((17500 * (uint32_t)traw) / 65535U);
    uint32_t h_x100 = (10000U * (uint32_t)hraw) / 65535U;

    if (co2_ppm)     *co2_ppm     = co2;
    if (temp_c_x100) *temp_c_x100 = (int16_t)t_x100;
    if (rh_x100)     *rh_x100     = (uint16_t)h_x100;
    return 0;
}

int scd41_set_temperature_offset(int16_t offset_c_x100)
{
    /* Encoding per datasheet §3.6.1:
     *   raw = offset_c * 65535 / 175, transmitted big-endian + CRC. */
    if (offset_c_x100 < 0) offset_c_x100 = 0;
    uint32_t raw = ((uint32_t)offset_c_x100 * 65535U) / 17500U;

    uint8_t payload[5];
    payload[0] = (uint8_t)(SCD41_CMD_SET_TOFF >> 8);
    payload[1] = (uint8_t)(SCD41_CMD_SET_TOFF);
    payload[2] = (uint8_t)(raw >> 8);
    payload[3] = (uint8_t)(raw);
    payload[4] = crc8(&payload[2], 2);
    return i2c_write(SCD41_ADDR, payload, 5);
}
