# Adaptive sampling

A fixed sampling interval is the wrong shape for a bedside CO₂ monitor.
Pick a long interval — say 60 s — and you miss the fast transients (a
door opens, someone walks in, the number rises by 400 ppm in a minute
and falls again). Pick a short interval — say 10 s — and you pay the
~25 mA × 5 s = 125 mC cost of an SCD41 single-shot every ten seconds,
all night, while the room sits at a flat 480 ppm.

Adaptive sampling is the answer. The sampler watches the slope of the
recent CO₂ trace and picks the appropriate interval from three discrete
tiers. The product story — "Shiun spends energy only when there's
something worth measuring" — falls out of this design.

## The three tiers

| Tier        | Slope                | Sample interval |
|-------------|----------------------|-----------------|
| STABLE      | < 20 ppm/min         | 600 s (10 min)  |
| DRIFTING    | 20 – 100 ppm/min     | 120 s (2 min)   |
| RAPID       | > 100 ppm/min        | 30 s            |

These thresholds are tuned to a typical residential bedroom:

- **20 ppm/min** is the natural noise floor of a single occupant
  breathing into a room with normal air exchange. Below that, the
  number is not moving in a way the user would notice.
- **100 ppm/min** is what you see when a second person enters the
  room, or a door to a high-CO₂ space opens. Above that, the
  environment is actively changing and the user benefits from a
  fast display update.

The intervals are widely separated (5× from each tier to the next) so
that hysteresis works cleanly and so that the energy difference
between tiers is meaningful — adjacent tiers that differ by 10–20 %
do not pay back the complexity of having tiers at all.

## Slope estimation

The slope estimate is a first-difference over the last two samples,
expressed as ppm-per-minute in Q16.16 fixed point.

```
slope_q16  = ((co2_now - co2_prev) << 16) * 60 / (now_s - prev_s);
```

The shift-by-16 puts the result in Q16.16; the multiply by 60 converts
from ppm/sec to ppm/min; the divide by elapsed seconds completes the
rate. The whole calculation is one multiply and one divide of `int32_t`,
running in well under a microsecond on the M4.

There is no moving average, no IIR filter, no smoothing. Two reasons:

1. The SCD41's noise floor is well below the smallest threshold we care
   about (20 ppm/min — the sensor's per-sample 1σ noise on a 60 s
   window is roughly 8 ppm). A first-difference is already cleaner than
   the threshold needs.
2. A filter would introduce lag. The whole point of escalating to RAPID
   when CO₂ is changing fast is that the user wants to see the number
   move. Lag defeats that.

Wraparound is handled by the fact that the SCD41 returns a `uint16_t`
that comfortably contains the 400 – 5000 ppm range we care about, and
saturation samples are rejected by the calibration module before the
sampler ever sees them. Inside the sampler the value is an `int32_t`,
so there is no overflow in the diff.

## Hysteresis

Transitions between tiers are asymmetric:

- **UP** (toward more frequent sampling) is **immediate**. The first
  reading that crosses a threshold pushes the sampler into the faster
  tier. We do not want to miss a fast event because the sampler is
  still in STABLE.
- **DOWN** (relaxing back to less frequent sampling) requires **two
  consecutive samples** in the lower tier. Without this, the sampler
  oscillates around the threshold — one reading at 21 ppm/min, next at
  19 ppm/min — and the user sees the display update at a perceptibly
  variable cadence.

Implementation: the sampler keeps a `consecutive_lower` counter that
is incremented on every reading below the current tier's lower
threshold and reset on any reading at or above it. Two consecutive
lower readings trigger the relax; one is not enough.

The hysteresis is *one* sample, not a configurable window. This is
deliberate — at the noise level of the SCD41, one false-positive
relaxation in fifty samples is acceptable, and the firmware does not
need a tunable knob for it.

## Night-mode bias

When the ambient-light sensor reports lux < 1 (dark room, late night,
display blanked), the sampler applies a bias: it requires the
DRIFTING-or-faster condition to be met *twice in a row* before
escalating from STABLE. The bias does not apply to RAPID — a hard
threshold breach (CO₂ > 2000 ppm, regardless of slope) immediately
escalates to RAPID and re-enables the display.

The user-facing behaviour is what the campaign copy describes:
**"Shiun sleeps when you do, but it'll still escalate if the air goes
bad enough to matter."**

Why this is the right shape: a sleeping bedroom has a slow, monotonic
rise in CO₂ from one occupant's breathing — gentle, predictable, and
not worth waking the display for. The bias prevents the sampler from
escalating to DRIFTING just because of the natural night-time
trajectory. But if CO₂ crosses 2000 ppm — which is a real concentration
problem, not just an interesting reading — the bias is bypassed and the
sampler goes immediately to RAPID, which in turn allows the display
module to push an alert frame.

## Interaction with calibration

A sudden rise of 300 ppm in 30 s triggers RAPID by the slope test
(600 ppm/min, well above the 100 ppm/min threshold). The calibration
module sees several closely-spaced samples; if the CO₂ then drops
back to a new daily minimum (a window opened, fresh air came in), the
rolling-minimum baseline picks up the lower minimum and the offset
updates the next time the day rolls over.

In the opposite direction — a sudden drop of 300 ppm — the sampler
also escalates (the slope test is on absolute value). The calibration
module is uninterested in fast drops on their own; what it cares about
is whether the new value is a daily minimum.

The interaction is benign: the sampler is event-driven, the calibration
is window-driven, and the two modules do not contend over state. The
scheduler is the only place that knows about both.

## The signature graph

Plot of average current vs. air stability:

```
            slope (ppm/min)
                 ^
                 |
     RAPID  ---  |             ___
                 |            /   \
                 |           /     \
   DRIFTING ---  |   __     /       \____
                 |  /  \   /             \
                 | /    \_/               \_
    STABLE  --- _|/_______________________  \________
                 +-------------------------------------> time

            avg current (µA)
                 ^
                 |              ___
       5000 µA   |             /   \
                 |            /     \
                 |           /       \____
       1300 µA   |   __     /             \
                 |  /  \   /               \
                 | /    \_/                 \_
        250 µA  _|/_________________________  \_______
                 +-------------------------------------> time
```

The two traces share the time axis. The bottom one — average
current — directly tracks the top one because the sampler tier is
chosen from the slope. When the room is stable, the device sips
~250 µA. When something happens, current rises proportionally and
briefly, and then falls back as the slope settles. The flatness
between events is the whole product story.

This graph is the centerpiece artifact for the campaign-side
performance claim. `tools/power_profile_analyzer.py` produces it from
an INA226 capture with the `--plot` flag.

## State

The sampler's runtime state is small:

```c
typedef struct {
    uint16_t prev_ppm;
    uint32_t prev_s;
    uint8_t  tier;               /* 0=STABLE, 1=DRIFTING, 2=RAPID */
    uint8_t  consecutive_lower;  /* hysteresis counter */
    uint8_t  night_bias;         /* set by the scheduler from veml7700 */
} adaptive_sampler_t;
```

About 12 bytes. The scheduler holds one instance as a static.

Public API:

```c
void     adaptive_sampler_init(adaptive_sampler_t *s);
void     adaptive_sampler_update(adaptive_sampler_t *s,
                                 uint16_t co2_ppm, uint32_t now_s);
uint32_t adaptive_sampler_interval(const adaptive_sampler_t *s);
void     adaptive_sampler_set_night_bias(adaptive_sampler_t *s,
                                         uint8_t on);
```

`update()` is called after every valid measurement and recomputes the
tier. `interval()` returns the seconds until the next sample, which
the scheduler hands to the RTC alarm.

Host-side unit tests live in `tests/test_adaptive_sampling.c` and
exercise the tier transitions, hysteresis, and night bias. Build and
run with `make -C firmware test`.
