/*
 * adaptive_sampling.c — slope-driven tier selection.
 *
 * Slope is ppm-per-minute in Q16.16. Tiers escalate immediately; relax
 * transitions require two consecutive lower-tier observations.
 * Night-mode pins the tier to STABLE unless a hard breach threshold
 * (2000 ppm) is crossed.
 */
#include "adaptive_sampling.h"

#include <stdint.h>

void adaptive_init(adaptive_sampler_t *a)
{
    a->tier          = TIER_STABLE;
    a->last_ppm      = 0;
    a->last_t_s      = 0;
    a->have_last     = 0;
    a->relax_streak  = 0;
    a->pending_lower = TIER_STABLE;
    a->night_mode    = 0;
}

void adaptive_set_night_mode(adaptive_sampler_t *a, int on)
{
    a->night_mode = on ? 1 : 0;
}

static sampling_tier_t classify(q16_t abs_slope_ppm_per_min)
{
    if (abs_slope_ppm_per_min < SAMPLING_SLOPE_STABLE_LIMIT)   return TIER_STABLE;
    if (abs_slope_ppm_per_min < SAMPLING_SLOPE_DRIFTING_LIMIT) return TIER_DRIFTING;
    return TIER_RAPID;
}

sampling_tier_t adaptive_observe(adaptive_sampler_t *a,
                                 uint16_t co2_ppm,
                                 uint32_t now_s)
{
    if (!a->have_last) {
        a->last_ppm  = co2_ppm;
        a->last_t_s  = now_s;
        a->have_last = 1;
        return a->tier;
    }

    /* Compute |slope| in ppm/min, Q16.16. */
    int32_t dt = (int32_t)(now_s - a->last_t_s);
    if (dt <= 0) {
        return a->tier;     /* clock didn't move; can't divide */
    }
    int32_t dppm = (int32_t)co2_ppm - (int32_t)a->last_ppm;
    if (dppm < 0) dppm = -dppm;

    /* slope_ppm_per_min = dppm * 60 / dt, then promote to Q16.16. */
    q16_t slope = (q16_t)(((int64_t)dppm * 60 * Q16_ONE) / dt);

    sampling_tier_t raw = classify(slope);

    /* Night mode override: stay STABLE unless we're at a real breach. */
    if (a->night_mode && co2_ppm < SAMPLING_NIGHT_BREACH_PPM) {
        raw = TIER_STABLE;
    }

    /* Transition logic. UP is instant; DOWN requires two consecutive
     * lower-tier observations to debounce one-off ventilation events. */
    if (raw > a->tier) {
        a->tier          = raw;
        a->relax_streak  = 0;
        a->pending_lower = a->tier;
    } else if (raw < a->tier) {
        if (raw == a->pending_lower) {
            a->relax_streak++;
        } else {
            a->pending_lower = raw;
            a->relax_streak  = 1;
        }
        if (a->relax_streak >= 2) {
            a->tier         = raw;
            a->relax_streak = 0;
            a->pending_lower = a->tier;
        }
    } else {
        a->relax_streak  = 0;
        a->pending_lower = a->tier;
    }

    a->last_ppm = co2_ppm;
    a->last_t_s = now_s;
    return a->tier;
}

uint32_t adaptive_next_interval_s(const adaptive_sampler_t *a)
{
    switch (a->tier) {
        case TIER_STABLE:   return SAMPLING_INTERVAL_STABLE_S;
        case TIER_DRIFTING: return SAMPLING_INTERVAL_DRIFTING_S;
        case TIER_RAPID:    return SAMPLING_INTERVAL_RAPID_S;
    }
    return SAMPLING_INTERVAL_STABLE_S;
}
