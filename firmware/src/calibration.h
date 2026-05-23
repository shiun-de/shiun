#ifndef SHIUN_CALIBRATION_H
#define SHIUN_CALIBRATION_H

#include <stdint.h>

/*
 * Rolling-minimum baseline calibration.
 *
 * Shiun lives in a bedroom and never sees outdoor air; Sensirion ABC
 * cannot run. We anchor instead to "the lowest valid reading over the
 * last 7 days" — the closest thing this device sees to a fresh-air
 * floor — and assume that floor approximates 420 ppm outdoor air.
 *
 * Math is entirely int32_t. No floats.
 */

/* Sized for 7 daily minima — one slot per UTC day. */
#define CALIBRATION_WINDOW_DAYS 7

#define CALIBRATION_PPM_FLOOR      380   /* reject anything below */
#define CALIBRATION_PPM_CEILING   5000   /* reject sensor saturation */
#define CALIBRATION_FRESH_AIR_PPM  420   /* expected outdoor floor */
#define CALIBRATION_DAY_SECONDS  86400U

typedef struct calibration {
    /* Per-day minimum (UINT16_MAX = day has no valid samples yet). */
    uint16_t daily_min[CALIBRATION_WINDOW_DAYS];
    /* The "current" day index in the ring (most recently observed). */
    uint8_t  cursor;
    /* now_s of the last observe, so we can rotate the cursor on day-roll. */
    uint32_t last_obs_s;
    /* Wall-clock seconds at the start of the current day in the ring. */
    uint32_t day_start_s;
    /* Has at least one valid observation landed? */
    uint8_t  any_observed;
} calibration_t;

void     calibration_init(calibration_t *c);
void     calibration_observe(calibration_t *c, uint16_t co2_ppm, uint32_t now_s);
uint16_t calibration_baseline(const calibration_t *c);
int16_t  calibration_offset(const calibration_t *c);

#endif
