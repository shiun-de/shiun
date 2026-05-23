#!/usr/bin/env python3
"""Shiun calibration simulator.

Pure-Python port of the firmware's rolling-minimum baseline algorithm,
fed with synthetic daily CO2 traces. Reports whether the simulated
baseline tracks the true outdoor zero (420 ppm) within +/- 40 ppm, and
the worst-case lag between a true baseline change and a detected one.

Scenarios:
  standard         window opens 15 min every morning at 07:30
  worst-case       window opens 5 min every other day
  never-ventilated window never opens (validates 'calibration uncertain')

Example:

    python3 tools/calibration_simulator.py --days 14 --scenario standard

The simulator is the bench-side validation gate for changes to
`firmware/src/calibration.c`; see `docs/calibration.md`.
"""

from __future__ import annotations

import argparse
import math
import random
import sys
from dataclasses import dataclass, field

# --- Algorithm constants. Mirror firmware/src/calibration.h ------------------

CALIBRATION_WINDOW_DAYS = 7
CALIBRATION_PPM_FLOOR = 380
CALIBRATION_PPM_CEILING = 5000
CALIBRATION_OUTDOOR_PPM = 420
CALIBRATION_MAX_OFFSET = 200  # cap on auto-adjustment; above this -> uncertain

SECONDS_PER_DAY = 86_400


# --- Calibration unit --------------------------------------------------------


@dataclass
class Calibration:
    """Python port of the firmware's rolling-minimum baseline."""

    daily_min: list[int] = field(
        default_factory=lambda: [65535] * CALIBRATION_WINDOW_DAYS
    )
    cursor: int = 0
    day_start_s: int = 0
    any_observed: bool = False
    rejected_low: int = 0
    rejected_high: int = 0

    def observe(self, co2_ppm: int, now_s: int) -> None:
        if co2_ppm < CALIBRATION_PPM_FLOOR:
            self.rejected_low += 1
            return
        if co2_ppm > CALIBRATION_PPM_CEILING:
            self.rejected_high += 1
            return

        if not self.any_observed:
            self.day_start_s = now_s
            self.any_observed = True

        # Advance the cursor on day boundaries. Multiple days may have
        # elapsed since the last observation (e.g. device powered off).
        while now_s - self.day_start_s >= SECONDS_PER_DAY:
            self.cursor = (self.cursor + 1) % CALIBRATION_WINDOW_DAYS
            self.daily_min[self.cursor] = 65535
            self.day_start_s += SECONDS_PER_DAY

        if co2_ppm < self.daily_min[self.cursor]:
            self.daily_min[self.cursor] = co2_ppm

    def baseline(self) -> int:
        """Rolling minimum across the populated window. 420 if empty."""
        observed = [m for m in self.daily_min if m != 65535]
        if not observed:
            return CALIBRATION_OUTDOOR_PPM
        return min(observed)

    def offset(self) -> int:
        """Reported offset, clamped at CALIBRATION_MAX_OFFSET."""
        raw = self.baseline() - CALIBRATION_OUTDOOR_PPM
        if raw <= 0:
            return 0
        return min(raw, CALIBRATION_MAX_OFFSET)

    def uncertain(self) -> bool:
        """True when the unclamped baseline exceeds the max offset cap."""
        return (self.baseline() - CALIBRATION_OUTDOOR_PPM) > CALIBRATION_MAX_OFFSET


# --- Synthetic trace generator ----------------------------------------------


@dataclass
class Scenario:
    name: str
    description: str
    # Fraction-of-day windows when the room ventilates. Each entry is
    # (start_seconds_of_day, duration_seconds, day_pattern).
    # day_pattern is a list of day-indices (modulo 7) on which the window
    # applies; empty list means every day.
    ventilation_events: list[tuple[int, int, list[int]]]


SCENARIOS = {
    "standard": Scenario(
        name="standard",
        description="window opens for 15 minutes every morning at 07:30",
        ventilation_events=[
            (7 * 3600 + 30 * 60, 15 * 60, []),
        ],
    ),
    "worst-case": Scenario(
        name="worst-case",
        description="window opens for 5 minutes every other day at 08:00",
        ventilation_events=[
            (8 * 3600, 5 * 60, [0, 2, 4, 6]),
        ],
    ),
    "never-ventilated": Scenario(
        name="never-ventilated",
        description="window never opens; validates 'calibration uncertain'",
        ventilation_events=[],
    ),
}


def in_ventilation_window(scenario: Scenario, day_index: int, sec_of_day: int) -> bool:
    """Return True if the room is ventilated at this point in the day."""
    for start, duration, pattern in scenario.ventilation_events:
        if pattern and (day_index % 7) not in pattern:
            continue
        if start <= sec_of_day < start + duration:
            return True
    return False


def _days_since_ventilation(scenario: Scenario, day_index: int, sec_of_day: int) -> int:
    """Count days since the last ventilation event in this scenario.

    Returns a large number when the room has effectively never been
    ventilated within the simulation horizon.
    """
    if not scenario.ventilation_events:
        return day_index + 1
    for back in range(0, day_index + 1):
        d = day_index - back
        # Walk seconds in this day backward in coarse steps. We only
        # need a yes/no per day, so check the latest ventilation start.
        for start, duration, pattern in scenario.ventilation_events:
            if pattern and (d % 7) not in pattern:
                continue
            if d < day_index or (d == day_index and start + duration <= sec_of_day):
                return back
    return day_index + 1


def synthetic_ppm(
    scenario: Scenario, day_index: int, sec_of_day: int, rng: random.Random
) -> int:
    """Generate a synthetic CO2 reading for the given moment."""
    # Diurnal pattern: a smooth bedroom occupancy curve. CO2 rises
    # overnight as occupants breathe, falls after morning ventilation,
    # rises again in the evening.
    hours = sec_of_day / 3600.0
    # Two-harmonic occupancy: minimum at 14:00, maximum at 02:00.
    occupancy = 0.5 + 0.5 * math.cos((hours - 2.0) * math.pi / 12.0)
    base = 500 + 800 * occupancy  # 500..1300 ppm

    if in_ventilation_window(scenario, day_index, sec_of_day):
        # During ventilation the room rapidly approaches outdoor air.
        base = CALIBRATION_OUTDOOR_PPM + 30.0 * (1 - rng.random())
    else:
        # Without ventilation, residual CO2 from previous days slowly
        # raises the floor of the room. Caps at ~250 ppm of residual.
        days_unvented = _days_since_ventilation(scenario, day_index, sec_of_day)
        residual = min(250.0, 35.0 * days_unvented)
        base += residual

    # Sensor noise: SCD41 1-sigma ~ 8 ppm.
    noise = rng.gauss(0.0, 8.0)
    return max(0, int(round(base + noise)))


# --- Simulation driver ------------------------------------------------------


@dataclass
class DayReport:
    day: int
    true_min: int
    reported_min: int
    offset: int
    uncertain: bool


def simulate(scenario: Scenario, days: int, seed: int = 42) -> list[DayReport]:
    """Run the simulator for `days` days. One sample per 60 simulated s."""
    rng = random.Random(seed)
    cal = Calibration()
    reports: list[DayReport] = []
    sample_interval = 60

    for day in range(days):
        true_min = 99_999
        for sec_of_day in range(0, SECONDS_PER_DAY, sample_interval):
            ppm = synthetic_ppm(scenario, day, sec_of_day, rng)
            if ppm < true_min:
                true_min = ppm
            cal.observe(ppm, day * SECONDS_PER_DAY + sec_of_day)
        reports.append(
            DayReport(
                day=day,
                true_min=true_min,
                reported_min=cal.baseline(),
                offset=cal.offset(),
                uncertain=cal.uncertain(),
            )
        )
    return reports


# --- Reporting --------------------------------------------------------------


def print_report(scenario: Scenario, reports: list[DayReport]) -> None:
    print(f"Scenario: {scenario.name}")
    print(f"  {scenario.description}")
    print()
    print(
        f"  {'day':>4}  {'true min':>9}  {'reported':>9}  {'offset':>7}  {'flag':>10}"
    )
    for r in reports:
        flag = "uncertain" if r.uncertain else ""
        print(
            f"  {r.day:>4}  {r.true_min:>9}  {r.reported_min:>9}  "
            f"{r.offset:>7}  {flag:>10}"
        )
    print()

    # Summary statistics.
    final = reports[-1]
    drift = abs(final.reported_min - CALIBRATION_OUTDOOR_PPM)
    print("  Summary:")
    print(f"    final reported baseline : {final.reported_min} ppm")
    print(f"    drift from outdoor zero : {drift} ppm")
    print(f"    final offset            : {final.offset} ppm")
    print(f"    calibration_uncertain   : {final.uncertain}")

    # The bench-side acceptance gate: +/- 40 ppm for the standard scenario.
    if scenario.name == "never-ventilated":
        if not final.uncertain:
            print("    FAIL: expected 'uncertain' flag in never-ventilated scenario")
        else:
            print("    PASS: 'uncertain' flag raised as expected")
    elif drift <= 40:
        print("    PASS: drift within +/- 40 ppm")
    else:
        print(f"    FAIL: drift exceeds +/- 40 ppm (got {drift})")

    # Worst-case lag: number of days between when the true minimum first
    # reaches outdoor-air-range and when the reported baseline catches up.
    target = CALIBRATION_OUTDOOR_PPM + 40
    first_true = next((r.day for r in reports if r.true_min <= target), None)
    first_reported = next((r.day for r in reports if r.reported_min <= target), None)
    if first_true is not None and first_reported is not None:
        lag = first_reported - first_true
        print(f"    worst-case lag          : {lag} day(s)")
    elif first_true is None:
        print("    worst-case lag          : true baseline never reached outdoor band")
    else:
        print("    worst-case lag          : reported baseline never caught up")


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Simulate the Shiun rolling-minimum baseline algorithm."
    )
    parser.add_argument(
        "--days",
        type=int,
        default=14,
        help="Number of days to simulate (default: 14)",
    )
    parser.add_argument(
        "--scenario",
        choices=sorted(SCENARIOS.keys()),
        default="standard",
        help="Ventilation scenario to simulate",
    )
    parser.add_argument(
        "--seed",
        type=int,
        default=42,
        help="RNG seed for reproducibility (default: 42)",
    )
    args = parser.parse_args(argv)

    if args.days < 1:
        print("error: --days must be >= 1", file=sys.stderr)
        return 2

    scenario = SCENARIOS[args.scenario]
    reports = simulate(scenario, args.days, args.seed)
    print_report(scenario, reports)
    return 0


if __name__ == "__main__":
    sys.exit(main())
