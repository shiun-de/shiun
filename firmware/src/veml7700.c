/*
 * veml7700.c — Vishay VEML7700 ambient light sensor.
 *
 * Datasheet "VEML7700 — High Accuracy Ambient Light Sensor" + application
 * note "Designing the VEML7700 Into an Application".
 *
 * Configuration: gain 1×, integration time 100 ms → resolution
 * 0.0576 lx/count. We carry lux as fixed-point ×100 (centi-lux) so
 * resolution 0.0576 -> 5.76 in our units, stored as 576 / 10000.
 */
#include "veml7700.h"
#include "i2c.h"

#define VEML7700_ADDR   0x10

#define REG_ALS_CONF_0  0x00
#define REG_ALS_WH      0x01      /* high threshold window */
#define REG_ALS_WL      0x02      /* low threshold window  */
#define REG_PSM         0x03
#define REG_ALS         0x04

/* ALS_CONF_0 fields per datasheet §6: gain 1×, IT 100 ms, persistence 1,
 * interrupt enable, power-on. */
#define ALS_CONF_DEFAULT  0x0002   /* TODO(RM0351): verify bit layout */

static int veml_write(uint8_t reg, uint16_t value)
{
    /* VEML7700 expects little-endian payload on the wire (datasheet §5.1). */
    uint8_t buf[3] = {
        reg,
        (uint8_t)(value & 0xFF),
        (uint8_t)(value >> 8),
    };
    return i2c_write(VEML7700_ADDR, buf, 3);
}

static int veml_read(uint8_t reg, uint16_t *out)
{
    uint8_t rx[2];
    if (i2c_write_read(VEML7700_ADDR, &reg, 1, rx, 2) < 0) return -1;
    *out = ((uint16_t)rx[1] << 8) | rx[0];
    return 0;
}

void veml7700_init(void)
{
    /* Bring up: write 0x0001 (shutdown) first to clear state, then the
     * desired config, per application-note bring-up recipe. */
    (void)veml_write(REG_ALS_CONF_0, 0x0001);
    (void)veml_write(REG_ALS_CONF_0, ALS_CONF_DEFAULT);
}

uint32_t veml7700_read_lux_x100(void)
{
    uint16_t raw = 0;
    if (veml_read(REG_ALS, &raw) < 0) return 0;
    /* At gain 1×, IT 100 ms: resolution = 0.0576 lx/count.
     * lux_x100 = raw * 5.76 ≈ raw * 576 / 100. */
    return ((uint32_t)raw * 576U) / 100U;
}

void veml7700_set_threshold(uint32_t low_lux_x100, uint32_t high_lux_x100)
{
    /* Convert back to counts. raw = lux_x100 * 100 / 576. */
    uint16_t low  = (uint16_t)((low_lux_x100  * 100U) / 576U);
    uint16_t high = (uint16_t)((high_lux_x100 * 100U) / 576U);
    (void)veml_write(REG_ALS_WL, low);
    (void)veml_write(REG_ALS_WH, high);
}
