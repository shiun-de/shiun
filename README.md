# Shiun

Shiun is a bedside CO₂ monitor designed for one place every existing
product treats as an afterthought: the bedroom.

```
   0 lux        single-digit µA       7-day rolling-minimum         months
   display      idle current          baseline calibration          per charge
   blanking
```

Battery-powered. Bare-metal STM32L4 firmware. No mains cable, no
companion app required for normal operation, no glowing display
washing out your bedroom at 03:00. Industrial design that looks like a
small puck on a nightstand, not a piece of lab equipment.

---

## Why this exists

Every CO₂ monitor on the market is built for a desk, a meeting room, or
a classroom. They are bright, mains-powered, and they assume the device
will see outdoor air on its way to and from those places. None of those
assumptions hold in a bedroom.

The bedroom is exactly the room where CO₂ matters most for the user.
You spend a third of your life there with the door closed. Sleep
quality, next-day cognitive performance, and morning headaches all
correlate with overnight CO₂ levels. The literature is clear; the
products are absent.

Shiun fills the gap. It runs for months on a single charge, blanks its
display when the room is dark, and uses a calibration scheme designed
for a device that never moves. The campaign-side long version of this
argument is in [`campaign/report.md`](campaign/report.md).

---

## What's in this repo

```
firmware/    STM32L4 bare-metal C — sleep state machine, SCD41 driver,
             rolling-minimum calibration, slope-driven adaptive sampler.
hardware/    BOM, pinout, schematic notes. KiCad project lives here once
             the user finalizes electrical design.
enclosure/   FreeCAD parametric macros for the bedside puck.
docs/        Engineering deep-dives: architecture, power budget,
             calibration design, adaptive-sampling design.
tools/       Host-side Python: power-profile analyzer, calibration
             simulator. Used at the bench, not on the device.
tests/       Host-side C unit tests (run on the dev machine, not on
             target). Build with `make -C firmware test`.
campaign/    Crowdfunding-facing copy: report, pitch, FAQ.
```

Anything under `bench/captures/`, `enclosure/exports/`, and `build/`
is gitignored. Those are generated artifacts.

---

## Status

**Working functional prototype (EVT).** The bring-up board boots, the
SCD41 measures, the e-paper renders, the device cycles through STOP2,
and the power budget closes on prototype hardware to single-digit µA
idle. Calibration has been validated short-term against an Aranet4
reference.

What the campaign funds, in order:

1. **Industrial design.** The current enclosure is a parametric FreeCAD
   puck. The campaign moves it to a properly tooled injection-molded
   case with a real light pipe and a real button feel.
2. **Certification.** FCC, CE, UKCA. Required for sale; the EVT board
   is not certified.
3. **App and BLE provisioning.** Optional for normal operation but
   required to look at long-term history on a phone. Currently absent
   from this repo by design — the EVT firmware is BLE-radio-off so the
   power story stays honest.
4. **Production tooling and first run.** Stencils, fixtures, jigs.

The campaign is not funding research. The hardware works.

---

## Quickstart for developers

```bash
# Firmware (cross-compile for target)
make -C firmware            # build
make -C firmware flash      # via st-link
make -C firmware clean

# Host-side unit tests
make -C firmware test       # builds and runs tests/*.c on the host

# Bench tools
pip install -r tools/requirements.txt  # optional, just for --plot
python3 tools/power_profile_analyzer.py bench/captures/<run>.csv
python3 tools/calibration_simulator.py --days 14 --scenario worst-case

# Enclosure (FreeCAD)
freecad --console enclosure/macros/shiun_puck.FCMacro
# Or open enclosure/macros/shiun_puck.FCMacro in the FreeCAD GUI and run.
```

The cross-compile toolchain is `arm-none-eabi-gcc`. Tested with
13.2.Rel1.

---

## Tech at a glance

- **MCU.** STM32L476 (Cortex-M4F, 128 kB SRAM, ultra-low-power Series).
  STOP2 idle in the low single-digit µA range with the RTC running on
  LSE.
- **CO₂ sensor.** Sensirion SCD41 — true NDIR-equivalent photoacoustic
  measurement, ±50 ppm + 5 % accuracy. Single-shot mode gated by a
  load switch.
- **Ambient light.** VEML7700 with hardware interrupt to wake the MCU
  from STOP2 when lighting crosses a threshold.
- **Display.** SSD1681 1.54" e-paper, monochrome. Zero quiescent
  current — refresh costs about 5 mJ; idle costs nothing.
- **Firmware style.** Bare-metal C. No vendor HAL on the power path —
  PWR/RCC/RTC/SCB registers are touched directly so the sleep behavior
  is fully auditable.
- **Math style.** Fixed-point (Q16.16 or scaled integers) throughout
  the power-critical path. The FPU is present but unused at the wake
  hot path; spinning it up costs energy.
- **Enclosure.** Parametric FreeCAD macros under `enclosure/macros/`.
  Generate the four-part puck (base, top, light pipe, PCB carrier)
  from a small set of dimensions.

---

## Reading order

If you have ten minutes:

1. [`campaign/report.md`](campaign/report.md) — the product story:
   what problem Shiun solves and why it isn't already solved.
2. [`docs/architecture.md`](docs/architecture.md) — how the system is
   organized as a state machine and where each behavior lives.
3. [`firmware/src/scheduler.c`](firmware/src/scheduler.c) — the heart
   of the firmware in about 200 lines of C.

If you are evaluating the power claim:

1. [`docs/power-budget.md`](docs/power-budget.md) — the µA-by-µA
   accounting and duty-cycle math.
2. [`docs/adaptive-sampling.md`](docs/adaptive-sampling.md) — why the
   average current shape is what it is.
3. [`tools/power_profile_analyzer.py`](tools/power_profile_analyzer.py) —
   how the numbers in the docs are actually computed from INA226
   captures.

If you are evaluating the calibration claim:

1. [`docs/calibration.md`](docs/calibration.md) — the rolling-minimum
   baseline design and its failure modes.
2. [`tools/calibration_simulator.py`](tools/calibration_simulator.py) —
   the bench-side simulator used to validate the algorithm against
   synthetic 14-day traces.
3. [`firmware/src/calibration.c`](firmware/src/calibration.c) — the
   reference implementation in C.

---

## License and contributing

- **Firmware and tooling** — MIT. See [`LICENSE`](LICENSE).
- **Hardware and enclosure** — CERN-OHL-P v2. See `hardware/` and
  `enclosure/` for the per-file headers.

Contributions are welcome. The workflow is small and atomic: one
logical change per commit, scoped prefix on the subject line
(`firmware:`, `enclosure:`, `tools:`, `docs:`, `hardware:`,
`campaign:`, `chore:`). Open an issue before a large PR so we can
talk through it first.

If you are filing a bug, please include:

- The git revision (`git rev-parse --short HEAD`).
- The hardware revision printed on the bring-up board silkscreen.
- For firmware bugs: the relevant log capture or scope trace, in
  `bench/captures/` format if you have it.
