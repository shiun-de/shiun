#ifndef SHIUN_ADAPTIVE_SAMPLING_H
#define SHIUN_ADAPTIVE_SAMPLING_H

#include <stdint.h>

typedef int32_t q16_t;     /* Q16.16 fixed-point */
#define Q16_ONE        (1 << 16)
#define Q16_FROM_INT(x) ((q16_t)((int32_t)(x) << 16))
#define Q16_TO_INT(x)   ((int32_t)((x) >> 16))

typedef enum {
    TIER_STABLE,
    TIER_DRIFTING,
    TIER_RAPID
} sampling_tier_t;

#define SAMPLING_INTERVAL_STABLE_S    600U
#define SAMPLING_INTERVAL_DRIFTING_S  120U
#define SAMPLING_INTERVAL_RAPID_S      30U

/* Slope thresholds in ppm/min (Q16.16). */
#define SAMPLING_SLOPE_STABLE_LIMIT    Q16_FROM_INT(20)
#define SAMPLING_SLOPE_DRIFTING_LIMIT  Q16_FROM_INT(100)

#define SAMPLING_NIGHT_BREACH_PPM   2000

typedef struct adaptive_sampler {
    sampling_tier_t  tier;
    /* Last observation for slope computation. */
    uint16_t         last_ppm;
    uint32_t         last_t_s;
    uint8_t          have_last;
    /* Hysteresis counter — how many consecutive readings have
     * matched a *lower* tier (toward STABLE) while we're sitting in
     * a higher tier. Only transitions DOWN need hysteresis; UP is
     * immediate (we want to react to a CO2 climb instantly). */
    uint8_t          relax_streak;
    sampling_tier_t  pending_lower;
    /* Night-mode bias flag. Set externally by the scheduler. */
    uint8_t          night_mode;
} adaptive_sampler_t;

void              adaptive_init(adaptive_sampler_t *a);
void              adaptive_set_night_mode(adaptive_sampler_t *a, int on);
sampling_tier_t   adaptive_observe(adaptive_sampler_t *a,
                                   uint16_t co2_ppm,
                                   uint32_t now_s);
uint32_t          adaptive_next_interval_s(const adaptive_sampler_t *a);

#endif
