/*
 * calibration.c — rolling-minimum baseline.
 *
 * Maintains the minimum valid CO2 observed on each of the last
 * CALIBRATION_WINDOW_DAYS days. The baseline is the min across that
 * window; the offset is (baseline - 420 ppm). All math is int32_t.
 */
#include "calibration.h"

#include <stdint.h>

void calibration_init(calibration_t *c)
{
    for (int i = 0; i < CALIBRATION_WINDOW_DAYS; i++) {
        c->daily_min[i] = UINT16_MAX;
    }
    c->cursor       = 0;
    c->last_obs_s   = 0;
    c->day_start_s  = 0;
    c->any_observed = 0;
}

void calibration_observe(calibration_t *c, uint16_t co2_ppm, uint32_t now_s)
{
    /* Reject obvious garbage — below outdoor floor or above sensor
     * saturation. These readings do not move the baseline. */
    if (co2_ppm < CALIBRATION_PPM_FLOOR) return;
    if (co2_ppm > CALIBRATION_PPM_CEILING) return;

    /* First observation seeds the window's day-zero start. */
    if (!c->any_observed) {
        c->day_start_s  = now_s;
        c->any_observed = 1;
    }

    /* If we've crossed one or more day boundaries since day_start_s,
     * advance the cursor that many slots and re-anchor day_start_s.
     * Each advance "expires" the oldest slot. */
    while (now_s >= c->day_start_s + CALIBRATION_DAY_SECONDS) {
        c->cursor = (uint8_t)((c->cursor + 1) % CALIBRATION_WINDOW_DAYS);
        c->daily_min[c->cursor] = UINT16_MAX;
        c->day_start_s += CALIBRATION_DAY_SECONDS;
    }

    if (co2_ppm < c->daily_min[c->cursor]) {
        c->daily_min[c->cursor] = co2_ppm;
    }
    c->last_obs_s = now_s;
}

uint16_t calibration_baseline(const calibration_t *c)
{
    uint16_t best = UINT16_MAX;
    for (int i = 0; i < CALIBRATION_WINDOW_DAYS; i++) {
        if (c->daily_min[i] < best) {
            best = c->daily_min[i];
        }
    }
    if (best == UINT16_MAX) {
        /* Empty window — default to the expected outdoor floor so the
         * device behaves like a freshly-calibrated sensor on day 0. */
        return CALIBRATION_FRESH_AIR_PPM;
    }
    return best;
}

int16_t calibration_offset(const calibration_t *c)
{
    int32_t base = (int32_t)calibration_baseline(c);
    int32_t off  = base - (int32_t)CALIBRATION_FRESH_AIR_PPM;
    if (off >  32767) off =  32767;
    if (off < -32768) off = -32768;
    return (int16_t)off;
}
