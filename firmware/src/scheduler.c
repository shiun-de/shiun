/*
 * scheduler.c — Shiun main loop.
 *
 * Wake → assess light → maybe display → if a measurement is due, power
 * on SCD41, measure, power off, feed calibration + adaptive sampler →
 * pick next wake interval → STOP2.
 *
 * EXTI wake from the VEML7700 INT does not trigger a measurement — it
 * just updates the display state (e.g. switch off the morning summary
 * once room light drops) and goes back to sleep.
 */
#include "scheduler.h"
#include "power.h"
#include "rtc.h"
#include "scd41.h"
#include "veml7700.h"
#include "display.h"
#include "calibration.h"
#include "adaptive_sampling.h"
#include "exti.h"

#include <stdint.h>

#define LIGHT_NIGHT_THRESHOLD_X100   500U   /* < 5 lx → night */
#define LIGHT_MORNING_THRESHOLD_X100 5000U  /* > 50 lx → bedside-lamp / morning */

static calibration_t        s_cal;
static adaptive_sampler_t   s_samp;

/* Aggregated stats since boot for the morning-summary display. */
static uint16_t s_peak_ppm;
static uint32_t s_sum_ppm;
static uint16_t s_n_samples;
static uint16_t s_current_ppm;

static void do_measurement(uint32_t now_s)
{
    scd41_power_on();
    uint16_t co2 = 0;
    int16_t  t   = 0;
    uint16_t rh  = 0;
    int rc = scd41_measure_single_shot(&co2, &t, &rh);
    scd41_power_off();
    if (rc < 0 || co2 == 0) {
        return;
    }

    /* Apply calibration offset before reporting. */
    int32_t adj = (int32_t)co2 - (int32_t)calibration_offset(&s_cal);
    if (adj < 0) adj = 0;
    if (adj > 65535) adj = 65535;
    s_current_ppm = (uint16_t)adj;

    calibration_observe(&s_cal, co2, now_s);
    (void)adaptive_observe(&s_samp, s_current_ppm, now_s);

    if (s_current_ppm > s_peak_ppm) {
        s_peak_ppm = s_current_ppm;
    }
    s_sum_ppm += s_current_ppm;
    s_n_samples++;
}

void scheduler_run(void)
{
    calibration_init(&s_cal);
    adaptive_init(&s_samp);

    /* Day starts in "unknown" light, no measurements yet. */
    s_peak_ppm    = 0;
    s_sum_ppm     = 0;
    s_n_samples   = 0;
    s_current_ppm = 0;

    /* Schedule the first measurement immediately. */
    uint32_t next_meas_s = rtc_get_seconds_since_boot();

    for (;;) {
        uint32_t now_s = rtc_get_seconds_since_boot();

        /* Light gate: night mode biases the sampler toward STABLE. */
        uint32_t lux_x100 = veml7700_read_lux_x100();
        int is_night = (lux_x100 < LIGHT_NIGHT_THRESHOLD_X100) ? 1 : 0;
        adaptive_set_night_mode(&s_samp, is_night);

        /* Display rules:
         *   - bright morning light → push the morning summary
         *   - daytime / unknown    → glance with current ppm
         *   - night                → display stays dark (no refresh)
         */
        if (lux_x100 >= LIGHT_MORNING_THRESHOLD_X100 && s_n_samples > 0) {
            uint16_t avg = (uint16_t)(s_sum_ppm / (uint32_t)s_n_samples);
            display_show_morning_summary(s_peak_ppm, avg, s_current_ppm);
        } else if (!is_night && s_current_ppm > 0) {
            display_show_glance(s_current_ppm);
        }

        if (now_s >= next_meas_s) {
            do_measurement(now_s);
            next_meas_s = now_s + adaptive_next_interval_s(&s_samp);
        }

        /* Sleep until the next measurement OR an EXTI light edge. */
        uint32_t sleep_s = (next_meas_s > now_s) ? (next_meas_s - now_s) : 1;

        /* EXTI3 = VEML INT (pin 27 / PB3 per hardware/pinout.md). */
        power_enter_stop2(sleep_s, (1U << 3));
    }
}
