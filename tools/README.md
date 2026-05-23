# Shiun bench tools

Host-side Python utilities. These scripts do not run on the device —
they help with bench measurement, simulation, and validation of the
firmware's design choices.

Both scripts are Python 3.10+ and use only the standard library, except
`power_profile_analyzer.py` which optionally imports `matplotlib` for
the `--plot` output. Without matplotlib, the analyzer still prints
its full numeric report; only PNG generation is disabled.

```
pip install -r tools/requirements.txt   # optional, just for --plot
```

## `power_profile_analyzer.py`

Reads an INA226 CSV capture, computes mean / median / 95th-percentile
current, and projects battery life for a given capacity.

**When to run.** After every bench-current capture. The script is the
canonical way to turn a raw INA226 CSV into the numbers that go into
`docs/power-budget.md`.

**CSV format.** Three columns: `t_seconds, v_volts, i_amps`. Header row
is optional and auto-detected. Times in seconds from start of capture.
Currents in amps (positive = battery discharge).

**Example.**

```
python3 tools/power_profile_analyzer.py \
    --capacity_mah 1200 \
    --plot bench/captures/2026-05-overnight.png \
    bench/captures/2026-05-overnight.csv
```

**Expected output.**

```
Shiun power profile — bench/captures/2026-05-overnight.csv
  Capture duration   : 28800.0 s
  Samples            : 28800
  Mean current       : 254.1 µA
  Median current     : 5.0 µA
  95th-pct current   : 1284.6 µA
  Battery capacity   : 1200 mAh
  Projected runtime  : 4724 h  (196.8 d)
  plot written       : bench/captures/2026-05-overnight.png
```

The median is the robust idle-floor estimate (the device is in STOP2
for the majority of a long capture, so the median reads the STOP2
current directly). The 95th percentile picks out the active-mode
current. The mean is what the runtime projection uses.

Exit codes:

- `0` — capture parsed and reported.
- `2` — CSV is malformed or missing.

## `calibration_simulator.py`

Pure-Python port of the firmware's rolling-minimum baseline (see
`docs/calibration.md`). Generates synthetic CO₂ traces with controllable
ventilation patterns and reports whether the simulated baseline tracks
the true outdoor zero.

**When to run.** Before merging any change to
`firmware/src/calibration.c`. The simulator is the bench-side validation
gate — if it fails on the standard scenario, the firmware change is
wrong.

**Scenarios.**

- `standard` — window opens 15 min every morning at 07:30. Expected
  result: drift within ±40 ppm by day 3.
- `worst-case` — window opens 5 min every other day. Expected result:
  drift within ±40 ppm by day 7, with higher noise.
- `never-ventilated` — window never opens. Expected result: the
  `calibration_uncertain` flag is set; the offset is clamped at +200.

**Example.**

```
python3 tools/calibration_simulator.py --days 14 --scenario worst-case
```

**Expected output.**

```
Scenario: worst-case
  window opens for 5 minutes every other day at 08:00

   day  true min  reported  offset       flag
     0       444       444      24
     1       493       444      24
     2       428       428       8
     ...

  Summary:
    final reported baseline : 425 ppm
    drift from outdoor zero : 5 ppm
    final offset            : 5 ppm
    calibration_uncertain   : False
    PASS: drift within +/- 40 ppm
    worst-case lag          : 0 day(s)
```

The simulator is deterministic given a `--seed` (default `42`). For
ad-hoc exploration, vary the seed and look at the spread of results.

## Adding a new scenario

`SCENARIOS` in `calibration_simulator.py` is a dict from name to
`Scenario` dataclass. Add an entry with a ventilation pattern and the
CLI will pick it up automatically. Keep the synthetic trace honest:
real bedroom CO₂ has a smooth diurnal occupancy curve and a sensor
noise floor of about 8 ppm 1σ. Both are encoded in `synthetic_ppm()`.

## Style

```
ruff check tools/
ruff format --check tools/
```

CI runs both. Treat warnings as errors.
