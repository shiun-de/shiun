# Calibration: rolling-minimum baseline

The SCD41 is an NDIR-equivalent CO₂ sensor with a non-trivial baseline
drift over weeks and months. Every NDIR-style CO₂ sensor needs a
periodic anchor against a known reference, because the optical or
chemical path it uses to estimate CO₂ concentration shifts with
temperature, humidity, age, and contamination.

The standard answer is **ABC** — Automatic Baseline Correction. ABC
assumes the sensor sees outdoor air (~420 ppm in 2026) at least once
every few days, and it slowly pulls the reported zero toward the lowest
recent observation. For a phone-clipped, badge-worn, or commuter-bag
device, ABC works fine because the device naturally cycles through
outdoor environments.

**For a bedside monitor, ABC fails.** The device sits on a nightstand.
It does not commute, it does not get carried to the kitchen, it does
not see outdoor air on any timescale shorter than "the user opened the
window". Worse, if the user does not ventilate, the lowest observation
in the last few days is not 420 ppm — it might be 700 ppm or worse.
ABC will happily anchor the reported zero to 700 ppm, and from then on
every reading is offset wrong.

Shiun's answer is a **rolling-minimum baseline over a 7-day window**.

## The algorithm

State, in firmware:

```c
typedef struct {
    uint16_t daily_min[CALIBRATION_WINDOW_DAYS]; /* 7 entries */
    uint8_t  cursor;                              /* current day slot */
    uint32_t last_obs_s;                          /* last sample time */
    uint32_t day_start_s;                         /* start of current day */
    uint8_t  any_observed;                        /* seeded yet? */
} calibration_t;
```

14 bytes for the ring of minima, a handful of bytes for bookkeeping.
The entire calibration unit fits in under 32 bytes of state, and all
math runs in `int32_t`. There are no floats anywhere in the calibration
path — slope and offset arithmetic is done in ppm × 100 to give two
digits of resolution headroom without an FPU spin-up.

On every valid observation:

1. **Reject obvious garbage.** If `co2_ppm < 380` (below the outdoor
   floor, almost certainly a sensor fault) or `co2_ppm > 5000` (sensor
   saturation), the sample does not enter the window. The reject count
   is itself a useful health signal — a sudden jump in rejects is a
   sensor-failure indicator.
2. **Update the current-day slot.** `daily_min[cursor] = min(daily_min[cursor], co2_ppm)`.
3. **Advance the cursor on day boundaries.** Once 86 400 RTC seconds
   have elapsed since `day_start_s`, advance `cursor` modulo 7 and
   reset that slot to `UINT16_MAX`.

The baseline is then `min(daily_min[0..6])`, ignoring slots that still
hold `UINT16_MAX` (i.e. days we have not observed yet).

The reported CO₂ is `raw_reading - (baseline - 420)`, clamped at zero.

That is the whole algorithm. There is no PID loop, no learning rate, no
hyperparameter to tune. The window is fixed at 7 days, the floor is
fixed at 380 ppm, the ceiling at 5000, the outdoor anchor at 420.

## Why 7 days

The choice of window length is the only meaningful design parameter,
and it comes from a tension between three failure modes:

- **Too short** (< 3 days). A bedroom can plausibly go a long weekend
  without being ventilated — visitors, illness, weather, jet lag. If
  the window is 3 days and a long weekend falls inside it, the window
  contains no outdoor-air observation and the baseline drifts upward
  with the room.
- **Too long** (> 14 days). Sensor drift, especially in the first weeks
  after a power cycle, is real. A 14-day window responds slowly to
  drift correction — by the time it catches up, the user has been
  shown two weeks of biased numbers.
- **7 days** is the sweet spot empirically. Bedrooms reliably ventilate
  over the course of a week — morning routines, weekends, weather
  events, cleaning. The probability of *zero* outdoor-air contact over
  7 consecutive days is small enough that the firmware can treat it as
  an alarm condition (see "calibration uncertain" below) rather than
  the default case.

`CALIBRATION_WINDOW_DAYS` is a `#define` in `firmware/src/calibration.h`.
It is a 7. Changing it is a deliberate engineering decision, not a
runtime configuration.

## The 420 ppm anchor

Outdoor CO₂ in 2026 is approximately 420 ppm (NOAA Mauna Loa,
~5 ppm/year rising). The firmware uses 420 as a literal:

```c
#define CALIBRATION_OUTDOOR_PPM  420U
```

This is the only number in the calibration path that needs to be
revised over the product's lifetime — once every two or three years.
It is intentionally a compile-time constant rather than a settable
preference; the user is not asked to think about outdoor CO₂.

The reported offset is:

```
offset = max(0, observed_baseline - 420)
```

If the rolling minimum sits at 420 (typical for a regularly-ventilated
bedroom), the offset is zero and the sensor's raw output is reported
verbatim. If the rolling minimum sits at 480 — a room that ventilates
to a slightly stuffy hallway rather than to outdoor air — the offset
is 60 ppm and the displayed number is the raw reading minus 60.

## Failure modes

### Permanently closed room

A user who never ventilates is the case ABC handles wrong and the
rolling-minimum baseline handles *partially* wrong.

The firmware caps the auto-adjusted offset at +200 ppm. Above that, the
rolling minimum is no longer trusted as a calibration source. The
calibration module exposes a `calibration_uncertain` flag that the
display module reads on the morning summary — when it is set, the
summary shows "ventilation recommended" in addition to the usual stats.

The +200 ppm cap is empirical. A baseline above 620 ppm in a residential
bedroom is implausibly bad and almost certainly indicates a sensor
problem or a structurally unventilated room.

### Sensor saturation

Sustained readings above 5000 ppm are rejected from the window and
counted. The count is exposed as a health signal. If the saturated-
reading count crosses a threshold (e.g. > 10 % of recent samples),
the device suggests a sensor check.

### Fresh out of the box

Until the first 24 hours of data have been observed, the baseline is
seeded with the 420 ppm outdoor default. The `any_observed` flag
distinguishes "we have not seen a full day yet" from "we have seen a
day and the minimum was 420". This matters for the first morning a new
device is turned on — the displayed CO₂ is the raw reading, not a
delta against some adversarial first-sample minimum.

### Sensor cold start

The SCD41 datasheet notes elevated readings for the first ~10 minutes
after power-on of a long-cold sensor. The firmware does not yet
implement a startup blackout — early readings flow into the window
like any other. Empirically the startup transient is on the order of
60–100 ppm above truth for ten minutes, which produces an artificially
high *maximum* (irrelevant to a minimum-based algorithm) and only
nudges the *minimum* upward if the first day of operation happens to
include the device's first power-on. The window naturally outgrows
this within a day.

## Validation plan

Two layers:

1. **Bench-side simulator.** `tools/calibration_simulator.py` generates
   synthetic 14-day CO₂ traces with controllable ventilation patterns
   and feeds them through a Python port of the firmware's algorithm.
   The simulator reports whether the simulated baseline tracks within
   ±40 ppm of the true outdoor zero across all scenarios, and what the
   worst-case lag is between a true baseline change and the firmware
   noticing.

   Three canned scenarios:
   - `standard` — window opens for 15 minutes every morning at 07:30.
     The expected result: baseline locks onto 420 ppm within 2–3 days.
   - `worst-case` — window opens for 5 minutes every other day.
     Baseline should still lock on, but with a higher noise floor.
   - `never-ventilated` — window never opens. The firmware should set
     the `calibration_uncertain` flag and the offset should clamp at
     +200 ppm regardless of how high the rolling minimum drifts.

2. **Field test against a reference.** At DVT we run an Shiun and an
   Aranet4 (independent NDIR reference) side-by-side in a single
   bedroom for two weeks. Expected: after the first ~3 days, the
   reported Shiun CO₂ tracks the Aranet4 within ±50 ppm over the
   range 400–2500 ppm, and within ±10 % above that.

The simulator is what gates the firmware change; the field test is
what gates the campaign claim.
