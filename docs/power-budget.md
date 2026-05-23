# Power budget

This document is the µA-by-µA accounting that turns "battery-powered
CO₂ monitor" into "months between charges". It is the answer to the
question every reviewer asks first: *how long does it actually run?*

All concrete numbers here that depend on bench measurement are tagged
`(prototype)`. They were captured with an INA226 across a 0.1 Ω shunt
on the battery rail and analysed with `tools/power_profile_analyzer.py`.
At DVT the campaign team should substitute its own measured averages.

## The naive baseline

A first-pass implementation of "bedside CO₂ monitor" — the version you
would prototype on a breadboard before thinking about energy — looks
like this:

- SCD41 in continuous-measurement mode at 5 s cadence.
- MCU in Run, polling I²C, drawing ~1.5 mA average from sleep-while-idle
  loops.
- E-paper display refreshed every minute regardless of whether the
  number changed.
- No load switch — the SCD41 sits on its idle current 24/7.

The bus current of that design is approximately:

| Source                | Current        |
|-----------------------|----------------|
| MCU (Run + sleep)     | 1.5 mA         |
| SCD41 continuous + idle | ~3.0 mA      |
| E-paper refresh average | ~0.3 mA      |
| LDO + quiescent       | ~0.2 mA        |
| **Total**             | **~5 mA**      |

A 1200 mAh cell gives 1200 / 5 = 240 hours = 10 days. That is the
ceiling of every "bedside" CO₂ monitor on the market today, and it is
why the existing products all assume mains power. Shiun does not.

## The cuts, layered

The 5 mA baseline comes apart in four layered cuts. Each one is
mechanical — there is no algorithm cleverness yet, just refusing to
spend energy on things that do not need it.

### (a) Gate the SCD41 rail with a load switch

The SCD41's idle current alone is around 0.4 mA, with a measurement
spike to ~75 mA for the ~5 s of a single-shot. Continuous mode is
worse: it holds the sensor warm and pulls a steady ~3 mA.

A SIP32431 load switch on the sensor's 3.3 V rail, driven by `EN_SCD41`,
kills the idle. Off-state leakage is sub-µA. The sensor still costs
~25 mA averaged over its 5 s wake (a spike profile, not flat), but
that energy is only spent when we actually take a sample.

The trade-off: each measurement now pays a power-on time penalty
(~3 ms for the rail to settle plus the SCD41's own warm-up before
data is valid). The SCD41 datasheet specifies single-shot semantics
that account for this, and we follow them.

### (b) MCU to STOP2 with RTC running

STOP2 on the STM32L476 is the deepest mode that still keeps the RTC
clocked and EXTI armed. The official datasheet figure is 0.4 µA at
3.0 V, 25 °C, with the RTC running on LSE. We measure ~5 µA (prototype)
on the bring-up board because the BOR threshold is set higher than the
absolute minimum and one of the GPIOs is held high by a pull-up on
the dev-board side; both will move closer to spec on the DVT PCB.

Going from "MCU in Run waiting for the next sample" to "MCU in STOP2
waiting for the next RTC alarm" cuts the MCU's contribution from
~1.5 mA to single-digit µA — a 200×+ reduction, and the largest single
cut in the budget.

### (c) E-paper displays cost zero quiescent current

The SSD1681 e-paper is the right display for this product class for
exactly one reason: when it is not refreshing, it draws no current.
A refresh costs ~10 mA peak for ~0.5 s — about 5 mJ total per refresh —
and then the controller goes idle and the displayed frame persists with
no further energy.

The "dark by default" rule (display blanks at 0 lux) is therefore not
a power optimisation in the conventional sense. The display draws zero
either way. Blanking is a *user-facing* feature; the implementation
just skips the refresh write. The power savings come from skipping the
display-driver SPI traffic, which is a rounding error in the budget but
removes an audible-during-quiet-room artifact.

### (d) Adaptive sampling

The previous three cuts are mechanical. Adaptive sampling is the one
piece of algorithm cleverness, and it is where the runtime number stops
looking like "weeks" and starts looking like "months".

The principle: if the air is stable (no one is breathing in the room,
or the room is being ventilated to outdoor air), CO₂ does not change
fast. Sampling every 30 s gains us nothing — the number is the same.

`docs/adaptive-sampling.md` covers the design. The relevant fact for
this document is: in the steady-state STABLE tier the sample interval
is **600 s**, not 30 s. That is a 20× cut on top of the previous cuts.

## Per-mode current table

| Mode                          | MCU            | Sensor rail                       | Display       | Total                     |
|-------------------------------|----------------|-----------------------------------|---------------|---------------------------|
| Run + SCD41 reading           | 1.5 mA         | 75 mA peak / ~25 mA avg over 5 s  | ~10 mA peak (only if updating) | ~25–80 mA depending on phase |
| Sleep (MCU idle, peripherals on) | 0.5 mA      | gated off (~0 µA)                 | hold (0 µA)   | ~0.5 mA                   |
| STOP2 (target idle)           | ~0.4 µA        | gated off (~0 µA)                 | hold (0 µA)   | **~single-digit µA** (prototype) |
| Standby (unused in normal operation) | ~0.02 µA | off                               | off           | ~tens of nA               |

Numbers tagged `(prototype)` are bring-up-board measurements with an
INA226. The clean DVT board should land closer to the datasheet
STOP2 spec.

## Duty-cycle math

The runtime calculation is straightforward once you commit to the
duty-cycle shape.

In **TIER_STABLE**, the sample interval is 600 s. The active phase
(SCD41 power-up + measurement + display update) takes about 5 s,
during which the average bus current is ~30 mA. The remaining 595 s
the device is in STOP2 at ~5 µA.

```
active fraction      = 5 / 600 = 0.83 %
idle fraction        = 595 / 600 = 99.17 %

avg current ≈ 0.0083 × 30 mA + 0.9917 × 5 µA
           ≈ 250 µA + 5 µA
           ≈ 255 µA  (prototype)
```

With a 1200 mAh cell:

```
runtime ≈ 1200 mAh / 255 µA
        ≈ 4700 hours
        ≈ 196 days
        ≈ ~6.5 months
```

In **TIER_DRIFTING**, the interval is 120 s. Active phase is the same
~5 s of ~30 mA, idle the remaining 115 s at ~5 µA:

```
avg current ≈ (5 / 120) × 30 mA + (115 / 120) × 5 µA
           ≈ 1.25 mA + ~5 µA
           ≈ 1.26 mA  (prototype)
runtime    ≈ 1200 mAh / 1.26 mA ≈ 950 hours ≈ ~40 days
```

In **TIER_RAPID**, the interval is 30 s. Active 5 s, idle 25 s:

```
avg current ≈ (5 / 30) × 30 mA + (25 / 30) × 5 µA
           ≈ 5.0 mA + ~4 µA
           ≈ 5.0 mA  (prototype)
runtime    ≈ 1200 mAh / 5.0 mA ≈ 240 hours ≈ ~10 days
```

That last row is the same runtime as the naive baseline — and it is the
right comparison to draw. In TIER_RAPID, Shiun is doing what every other
"always-on" monitor on the market does, which is sample as fast as the
sensor allows. The difference is that Shiun *only* does that when CO₂
is actively moving. In a quiet bedroom, the device almost never reaches
this tier; over a week-long capture the time-weighted average sits in
TIER_STABLE.

A realistic bedroom workload — long stable nights, a couple of hours of
DRIFTING after someone goes to bed, brief RAPID excursions when a door
opens — averages somewhere around 350–500 µA (prototype). The
campaign-side runtime claim is "months per charge" because that range
gives 100–140 days from a 1200 mAh cell, comfortably more than three
months.

## The signature graph

The artifact that tells this story in one image is a plot of
**time-averaged current vs. air stability**. It is produced by
`tools/power_profile_analyzer.py` when run against an INA226 capture
with the `--plot` flag. The shape is:

- **Long flat regions at ~5 µA** — the device in STOP2 between samples.
- **Short ~30 mA spikes** at the sampling cadence — each one a single
  measurement.
- **Spike density** that tracks the second trace (slope-of-CO₂):
  when CO₂ is stable, spikes are 600 s apart; when CO₂ is changing
  fast, spikes pack to 30 s apart.

The graph is the product story made visual. Shiun spends energy only
when there is something worth measuring. The flat lines between spikes
are not the device idling — they are the device doing the right thing.

Reproduce the plot:

```
python3 tools/power_profile_analyzer.py \
  --capacity_mah 1200 \
  --plot bench/captures/2026-05-overnight.png \
  bench/captures/2026-05-overnight.csv
```

The same script prints mean, median, and 95th-percentile current, plus
the projected runtime at that mean. Median is the robust idle estimate
(STOP2 floor); 95th percentile is a useful active-mode proxy when the
capture window is long enough to span many sample events.

## Where each number can move

Engineering risk on the budget, ranked:

1. **STOP2 floor.** The single-digit-µA number is the dominant
   contributor at TIER_STABLE. Every µA of leakage from a pull-up,
   a floating GPIO, or an enabled peripheral domain costs days off
   the calendar. Each GPIO must be set analog-input pre-STOP2; each
   unused peripheral must have its clock gated. The audit lives in
   `firmware/src/power.c`.
2. **SCD41 active-phase energy.** The 5 s × 25 mA = 125 mC per sample
   is fixed by the sensor — there is no firmware lever here. The lever
   is *number of samples per day*, which is the adaptive sampler's job.
3. **Display refresh frequency.** A refresh is ~5 mJ. At one refresh
   per measurement in TIER_STABLE that is 144 refreshes per day, or
   ~0.7 J. Negligible at the budget level, but the firmware still
   suppresses refreshes when the displayed value has not meaningfully
   changed — saves wear on the e-paper film as much as energy.
4. **LDO quiescent.** The TPS7A02 spec is ~25 nA. Trust but verify on
   the DVT board; we have seen counterfeit parts in the past that ran
   100× spec.

The campaign-side runtime claim ("months per charge") is conservative
against the prototype numbers. If the DVT board cleans up to spec on
the STOP2 floor, the steady-state idle in TIER_STABLE drops from
~255 µA to something closer to 250 µA — within a couple of percent of
the current calculation, but more importantly it gives the firmware
headroom to spend a few µA on quality-of-life features (BLE
provisioning at first boot, a more aggressive morning-summary draw)
without putting the headline number at risk.
