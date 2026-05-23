# Architecture

Shiun is a bedside CO₂ monitor that spends roughly 99.9 % of its life
asleep. Everything below is in service of that number. The firmware is
bare-metal C on an STM32L476, the radio is intentionally absent, and the
display draws zero current while it is showing the last frame. What is
left, when you strip the marketing, is a small state machine that wakes
on a clock, decides whether anything interesting is going on, and goes
back to sleep.

## The system as a state machine

There are only two states that matter for power: **STOP2** and **Run**.

```
                    +---------------------+
                    |        STOP2        |
                    |  MCU ~0.4 µA, RTC,  |
                    |  EXTI armed, SCD41  |
                    |  rail gated off     |
                    +----------+----------+
                               |
            RTC alarm (sample) | EXTI (ambient light edge)
                               v
                    +---------------------+
                    |         Run         |
                    |  HSI16 clock, I2C   |
                    |  active, SCD41 rail |
                    |  powered, display   |
                    |  may refresh        |
                    +----------+----------+
                               |
                  measurement / display done
                               v
                       (back to STOP2)
```

The MCU enters STOP2 with the RTC running on the LSE crystal and the
EXTI line from the VEML7700 INT pin armed. There are exactly two reasons
to leave STOP2:

1. **RTC alarm.** A periodic sample is due. The scheduler picks the
   interval — 30 s, 120 s, or 600 s — based on the current adaptive-
   sampling tier (`docs/adaptive-sampling.md`). On wake, the scheduler
   does a full measurement-and-update cycle, then re-arms the alarm and
   drops back into STOP2.
2. **EXTI from the ambient-light sensor.** The VEML7700 has an interrupt
   line that fires when illumination crosses a threshold (e.g. the
   bedside lamp turning on at 06:45). This wake does **not** trigger a
   CO₂ measurement — it only updates the display: blank to 0 lux at
   night, render the morning summary when the room lights come up.

Both wake paths converge in `scheduler.c`, which dispatches to the right
handler and decides what state to return to. The handler is short on
purpose; control flow lives in one file.

There is no Standby mode in the normal duty cycle. Standby is deeper
(~20 nA) but loses SRAM and forces a full re-init, which costs more
energy at wake than the µA we would save while idle. STOP2 with backup
SRAM-preserved state wins.

## Module map

Each module is a single header + single source file under `firmware/src/`.

- **`scheduler.c`** — the main control loop. Owns the calibration and
  adaptive-sampler instances. Decides when to measure, when to display,
  and what the next wake interval should be. About 200 lines.
- **`power.c`** — STOP2 entry/exit, low-power Run config, voltage scaling,
  load-switch GPIO. Touches PWR, RCC, SCB registers directly; no vendor
  HAL on this path. The audit trail of the µA budget is here.
- **`rtc.c`** — LSE crystal init, RTC alarm A programming in seconds.
  Backup register access for state that survives STOP2.
- **`scd41.c`** — Sensirion SCD41 driver: power-on, single-shot
  measurement, CRC check, power-off. The driver assumes the rail is
  gated by a load switch on `EN_SCD41`.
- **`veml7700.c`** — ambient light sensor: continuous-mode config, lux
  read in milli-lux, threshold interrupt setup. The EXTI line is set up
  here; the handler lives in `exti.c`.
- **`display.c`** — SSD1681 e-paper driver. Frame composition (digits,
  status icons, morning summary) and partial-refresh dispatch. Knows
  about the "dark by default" rule and consults `veml7700.c` for the
  current lux reading before pushing a frame.
- **`i2c.c`** — bit-banged-fallback-capable I²C1 driver shared by the
  SCD41 and VEML7700. STOP2-safe init: peripheral disabled before sleep,
  re-enabled on wake.
- **`exti.c`** — the EXTI ISR routing table. Only line 0 (VEML7700 INT)
  is wired in normal operation. Other lines are masked.
- **`calibration.c`** — the rolling-minimum baseline. See
  `docs/calibration.md`. 14 bytes of state, all integer math.
- **`adaptive_sampling.c`** — the slope-driven sampler. See
  `docs/adaptive-sampling.md`. Q16.16 fixed point, three-tier ladder
  with hysteresis on relaxation.
- **`system.c`** — clock tree config (HSI16 → 16 MHz SYSCLK while
  running, no PLL), vector table relocation, fault handlers.
- **`startup.c`** — reset vector, BSS/data init, stack setup. Hand-rolled
  rather than from the vendor pack, so the boot path is auditable.
- **`main.c`** — `system_init()`, drivers up, into `scheduler_run()`.
  Never returns.

## Data flow on a sample event

The hot path on a periodic wake:

```
        RTC alarm fires
              |
              v
      +---------------+         +--------------+
      |  scheduler.c  | ----->  |   power.c    |   resume HSI16,
      |   on_wake()   |         |  exit STOP2  |   peripheral clocks on
      +-------+-------+         +--------------+
              |
              v
      +---------------+         +--------------+
      |   veml7700.c  | ----->  |   display.c  |   blank if 0 lux,
      |   read_lux()  |         |  maybe_draw  |   draw last frame else
      +-------+-------+         +--------------+
              |
              v
      +---------------+         +--------------+
      |   scd41.c     | ----->  |    i2c.c     |   load switch on,
      |  measure_     |         |  transfer    |   ~5 s single-shot,
      |  single_shot  |         +--------------+   load switch off
      +-------+-------+
              |
              v
      +---------------+
      | calibration.c |   observe(co2, now_s) — daily min, 7-day window
      +-------+-------+
              |
              v
      +-----------------------+
      |  adaptive_sampling.c  |   update(co2, now_s) — slope → next tier
      +-----------+-----------+
                  |
                  v
      +---------------+         +--------------+
      |   display.c   | ----->  |  push_frame  |   only if value changed
      |   compose()   |         |   (partial   |   meaningfully or it's
      |               |         |    refresh)  |   the morning summary
      +-------+-------+         +--------------+
              |
              v
      +---------------+
      |   rtc.c       |   set alarm for now + sampler_interval()
      | arm_alarm_in  |
      +-------+-------+
              |
              v
      +---------------+
      |   power.c     |   GPIOs to analog, peripherals off, into STOP2
      |  enter_stop2  |
      +---------------+
```

The hot path is straight-line. There is no scheduler queue, no callback
table, no event loop. The control flow is exactly the sequence above and
it costs roughly five seconds of Run time per sample — almost all of
that spent waiting for the SCD41's single-shot measurement to complete.

## Three sources of truth

Pin assignments live in three places that must never disagree:

1. `hardware/pinout.md` — the human-readable table.
2. The KiCad schematic (owned by the user, not in this repo).
3. The firmware's GPIO setup in `power.c` and the per-driver inits.

The convention is: **`pinout.md` is canonical.** If the firmware needs a
pin to move, the change order is:

```
edit hardware/pinout.md   →   update KiCad   →   update firmware
```

Updating in the opposite order has burned us once already (the
ambient-light interrupt ended up on a pin that did not support EXTI from
STOP2). A pinout PR that touches `pinout.md` without touching firmware
GPIO setup is a red flag during review.

The same rule applies to power-rail names. `EN_SCD41` is the GPIO that
controls the SCD41's load switch; it is referenced by that name in
`pinout.md`, in the schematic, and as a `#define` in `power.h`.

## Where each behaviour lives

A short index for finding things:

- **Display blanking at 0 lux** — `display.c` consults `veml7700.c` on
  every frame request. If lux < threshold, the display refresh is
  skipped and the e-paper holds its previous frame at zero current.
- **Morning summary** — composed in `display.c` once per day, triggered
  by the veml7700 EXTI when light crosses the morning threshold. The
  scheduler caches the previous 24 hours of peak/average ppm for this.
- **Rolling-minimum calibration** — `calibration.c`. Called from the
  scheduler after every valid measurement. State is 14 bytes (7 × `uint16_t`)
  plus a cursor and a few timestamps. See `docs/calibration.md`.
- **Adaptive sampling tier** — `adaptive_sampling.c`. The scheduler
  reads `adaptive_sampler_interval(&s_samp)` after each measurement and
  uses that to program the next RTC alarm.
- **Sleep state machine** — `power.c`. The actual STOP2 entry sequence
  (set `PWR->CR1.LPMS = STOP2`, set `SCB->SCR.SLEEPDEEP = 1`, `__WFI()`)
  is a handful of lines but pre-conditions are not: GPIOs analog,
  peripherals clocked off, USART idle, BOR level low. The whole sequence
  is in one function so it can be audited line by line.

## Why bare-metal and not an RTOS

The duty cycle is roughly 0.1 % active. There is at most one task. An
RTOS scheduler would burn cycles on context switches and tick interrupts
for an MCU that, the rest of the time, wants to be in STOP2 with all
clocks except the RTC stopped.

Concretely, FreeRTOS on this MCU costs ~2 kB of RAM and a periodic tick
interrupt that, even at 1 Hz, would defeat STOP2 — the whole point of
STOP2 is that the only thing running is the RTC. You can configure
tickless-idle, but at that point you have written a small bare-metal
state machine wrapped in an RTOS API, and you have given up the ability
to audit the wake path register-by-register.

For Shiun, the simpler thing is the better thing: one ISR for the RTC
alarm, one ISR for the EXTI light wake, one main-loop function that
runs to completion and returns to sleep. No preemption, no priorities,
no queues. The scheduler in `scheduler.c` is the entire control plane,
and it fits on a screen.

This decision is revisited if the BLE radio ever lands in scope — at
that point there is a second task (BLE link maintenance) running
asynchronously to sampling, and an RTOS or at least a small event loop
becomes the right tool. That is not the EVT design.
