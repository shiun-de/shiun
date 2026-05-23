# Changelog

All notable changes to Shiun will land here. Format loosely follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/). Versions follow
the milestone scheme `<semver>-<stage>` where stage is one of
`evt` (engineering validation), `dvt` (design validation), `pvt`
(production validation), or `ga`.

## [0.1.0-evt] — 2026-05-22

First development-completion milestone. Working functional prototype on the
bench.

### Added
- STM32L4 bare-metal firmware skeleton: register-level PWR/RCC/RTC, no HAL
  in the power path.
- Sleep state machine (Run / Sleep / Stop2 / Standby) with RTC alarm wake
  and ambient-light edge wake.
- Sensirion SCD41 driver in single-shot mode.
- Rolling-minimum baseline calibration for a stationary device.
- Slope-driven adaptive sampling with three tiers (10 min / 2 min / 30 s).
- Night-aware display: zero-light blanking gated on ambient-light reading.
- Bench tooling: power-profile analyzer (INA226 CSV → average µA),
  calibration simulator for the rolling-minimum baseline.
- FreeCAD parametric macros for the bedside puck enclosure (base, top,
  light pipe, PCB carrier).
- Hardware BOM and pinout for the EVT-class build.

### Known limitations
- Calibration validation is short-term only; multi-week field test is
  scheduled before DVT.
- BLE / companion app is not implemented in the prototype.
- Industrial design is breadboard / 3D-printed; injection-mold-ready
  enclosure comes after DVT.
- No CE/FCC certification yet.
