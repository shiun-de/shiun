# Shiun — AI working notes

This file is loaded into every Claude Code session in this repo. It is the
fastest way to brief a new session without re-reading the whole project.

## What Shiun is

Shiun is a battery-powered bedside CO₂ / temperature / humidity monitor
designed bedroom-first. The product thesis is in `campaign/report.md`. The
short version:

- **Dark by default.** Display blanks to 0 lux when the room is dark.
- **Calibrates correctly for a never-moved device.** Rolling-minimum
  baseline replaces the standard ABC (Automatic Baseline Correction) that
  assumes the device sees outdoor air periodically.
- **Adaptive sampling.** Slope-driven duty cycle — long sleeps when the
  air is stable, fast cadence when CO₂ is actually changing.

## Repository layout

```
firmware/        STM32L4 bare-metal C. No vendor HAL in the power path.
hardware/        BOM, schematic notes, pinout. KiCad sources live here
                 once they exist (the user owns electrical design).
enclosure/       FreeCAD parametric macros that generate the puck
                 enclosure (base / top / light pipe / PCB carrier).
tools/           Python utilities: power-profile analyzer, calibration
                 simulator. Used at the bench, not on the device.
tests/           Host-side C unit tests (run on the dev machine, not on
                 target). Build with `make -C firmware test`.
campaign/        Crowdfunding-facing copy: report, pitch, FAQ.
docs/            Engineering write-ups: architecture, power budget,
                 calibration design, adaptive-sampling design.
bench/           (gitignored captures) INA226 logs, scope traces,
                 reference monitor exports.
```

## Conventions

- **C style:** `snake_case` for functions and variables; `UPPER_SNAKE` for
  macros; one header per module (`module.h`/`module.c`). Public API at the
  top of the header, statics in the `.c`. No vendor HAL in the power path
  — touch PWR/RCC/RTC/SCB registers directly so the sleep behavior is fully
  auditable.
- **Commits:** small and atomic; one logical change per commit. Subject
  in imperative mood, scoped prefix (`firmware:`, `enclosure:`,
  `tools:`, `docs:`, `hardware:`, `campaign:`, `chore:`).
- **Units:** CO₂ is `ppm` (uint16_t in firmware). Current is `µA` in
  documentation, raw counts internally. Time is `ms` unless otherwise
  noted; RTC alarms are in seconds.
- **No floats in the power-critical path.** The Cortex-M4F has an FPU but
  using it costs wake-up energy; keep slope and baseline math in fixed
  point (Q16.16 or scaled integers).

## Build and bench commands

Frequently useful invocations (all from the repo root):

```bash
# Firmware (cross-compile)
make -C firmware            # build for target
make -C firmware flash      # flash via st-link
make -C firmware clean

# Host-side unit tests
make -C firmware test       # builds and runs tests/*.c on the host

# Tools
python3 tools/power_profile_analyzer.py bench/captures/<run>.csv
python3 tools/calibration_simulator.py --days 14 --scenario worst-case

# Enclosure (FreeCAD)
freecad --console enclosure/macros/shiun_puck.FCMacro
# Or open enclosure/macros/shiun_puck.FCMacro in FreeCAD GUI and run.
```

## Hardware status

The user owns electrical schematic / PCB layout (KiCad) and the
industrial-design CAD (FreeCAD). This repo holds:

- `hardware/BOM.md` — components and rationale.
- `hardware/pinout.md` — STM32L4 pin assignments the firmware depends on.
- `hardware/schematic-notes.md` — design intent the KiCad project should
  preserve.
- `enclosure/macros/*.FCMacro` — parametric FreeCAD macros that generate
  enclosure parts the user iterates on.

If the firmware needs a pin to move, update `hardware/pinout.md` **first**
so the KiCad project and the firmware never disagree.

## Things that have bitten us (read before debugging)

- **SCD41 takes ~5 s for a single-shot measurement.** Do not poll faster
  than the datasheet says — you will get stale data and waste energy.
- **STOP2 powers the GPIO interrupt path off by default.** The ambient-
  light wake line must be on a port that supports EXTI-from-stop, and the
  pin must be configured *before* entering STOP2.
- **The RTC LSE crystal can fail to start if load caps are off.** If wake
  intervals jitter wildly, suspect the crystal before the firmware.

## What to ignore

- `bench/captures/` — gitignored; raw scope and INA226 captures.
- `enclosure/exports/` — gitignored; generated STL / STEP outputs.
- Anything under `build/` — gitignored build tree.
