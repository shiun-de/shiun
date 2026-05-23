#!/usr/bin/env python3
"""Shiun power-profile analyzer.

Reads an INA226 CSV capture and computes summary statistics for the
power budget. The CSV is expected to have three columns:

    t_seconds, v_volts, i_amps

A header row is optional and detected automatically. Current is in
amps (positive = drawn from the battery), time is seconds from the
start of the capture, voltage is on the battery rail.

The script prints mean / median / 95th-percentile current and a
projected battery life given a `--capacity_mah` argument (default
1200). The `--plot` flag writes a PNG of current-vs-time plus a
moving-window-averaged stability trace; matplotlib is only required
when `--plot` is used.

Example:

    python3 tools/power_profile_analyzer.py \\
        --capacity_mah 1200 \\
        --plot bench/captures/overnight.png \\
        bench/captures/overnight.csv
"""

from __future__ import annotations

import argparse
import csv
import statistics
import sys
from pathlib import Path


def _looks_like_header(row: list[str]) -> bool:
    """Return True if the first row of the CSV is a header."""
    try:
        for cell in row[:3]:
            float(cell)
    except ValueError:
        return True
    return False


def read_capture(path: Path) -> tuple[list[float], list[float], list[float]]:
    """Read an INA226 CSV. Returns (t_seconds, v_volts, i_amps)."""
    t_list: list[float] = []
    v_list: list[float] = []
    i_list: list[float] = []

    with path.open("r", newline="") as f:
        reader = csv.reader(f)
        rows = list(reader)

    if not rows:
        raise ValueError(f"{path}: empty CSV")

    start = 1 if _looks_like_header(rows[0]) else 0

    for line_no, row in enumerate(rows[start:], start=start + 1):
        if not row or all(cell.strip() == "" for cell in row):
            continue
        if len(row) < 3:
            raise ValueError(f"{path}:{line_no}: expected 3 columns, got {len(row)}")
        try:
            t = float(row[0])
            v = float(row[1])
            i = float(row[2])
        except ValueError as exc:
            raise ValueError(f"{path}:{line_no}: {exc}") from exc
        t_list.append(t)
        v_list.append(v)
        i_list.append(i)

    if not i_list:
        raise ValueError(f"{path}: no data rows")

    return t_list, v_list, i_list


def percentile(values: list[float], q: float) -> float:
    """Linear-interpolation percentile. q in [0, 100]."""
    if not values:
        raise ValueError("percentile of empty sequence")
    s = sorted(values)
    if len(s) == 1:
        return s[0]
    k = (len(s) - 1) * (q / 100.0)
    lo = int(k)
    hi = min(lo + 1, len(s) - 1)
    frac = k - lo
    return s[lo] * (1 - frac) + s[hi] * frac


def summarise(
    t: list[float], i_amps: list[float], capacity_mah: float
) -> dict[str, float]:
    """Compute summary stats. Returns a dict keyed by stat name."""
    mean_a = statistics.fmean(i_amps)
    median_a = statistics.median(i_amps)
    p95_a = percentile(i_amps, 95.0)
    duration_s = t[-1] - t[0] if len(t) > 1 else 0.0
    runtime_h = (capacity_mah / 1000.0) / mean_a if mean_a > 0 else float("inf")
    return {
        "duration_s": duration_s,
        "samples": float(len(i_amps)),
        "mean_uA": mean_a * 1e6,
        "median_uA": median_a * 1e6,
        "p95_uA": p95_a * 1e6,
        "capacity_mAh": capacity_mah,
        "runtime_h": runtime_h,
        "runtime_d": runtime_h / 24.0,
    }


def print_table(stats: dict[str, float]) -> None:
    """Print stats as a tidy aligned table."""
    rows = [
        ("Capture duration", f"{stats['duration_s']:.1f} s"),
        ("Samples", f"{int(stats['samples'])}"),
        ("Mean current", f"{stats['mean_uA']:.1f} µA"),
        ("Median current", f"{stats['median_uA']:.1f} µA"),
        ("95th-pct current", f"{stats['p95_uA']:.1f} µA"),
        ("Battery capacity", f"{stats['capacity_mAh']:.0f} mAh"),
        (
            "Projected runtime",
            f"{stats['runtime_h']:.0f} h  ({stats['runtime_d']:.1f} d)",
        ),
    ]
    width = max(len(label) for label, _ in rows)
    for label, value in rows:
        print(f"  {label.ljust(width)} : {value}")


def moving_average(values: list[float], window: int) -> list[float]:
    """Centred boxcar moving average. Returns the same length as input."""
    if window <= 1 or len(values) <= window:
        return list(values)
    out = [0.0] * len(values)
    half = window // 2
    for i in range(len(values)):
        lo = max(0, i - half)
        hi = min(len(values), i + half + 1)
        out[i] = sum(values[lo:hi]) / (hi - lo)
    return out


def write_plot(
    t: list[float], i_amps: list[float], out_path: Path, window: int = 64
) -> None:
    """Write a current-vs-time PNG with an overlaid stability trace."""
    try:
        import matplotlib

        matplotlib.use("Agg")
        import matplotlib.pyplot as plt
    except ImportError as exc:
        raise SystemExit(
            "matplotlib is required for --plot; install with `pip install matplotlib`"
        ) from exc

    i_uA = [x * 1e6 for x in i_amps]
    smoothed = moving_average(i_uA, window)

    fig, ax = plt.subplots(figsize=(10, 4))
    ax.plot(t, i_uA, linewidth=0.5, alpha=0.4, label="instantaneous (µA)")
    ax.plot(t, smoothed, linewidth=1.5, label=f"rolling avg, {window} samples (µA)")
    ax.set_xlabel("time (s)")
    ax.set_ylabel("current (µA)")
    ax.set_yscale("log")
    ax.grid(True, which="both", alpha=0.3)
    ax.legend(loc="upper right")
    ax.set_title("Shiun power profile")
    fig.tight_layout()
    fig.savefig(out_path, dpi=120)
    plt.close(fig)


def main(argv: list[str] | None = None) -> int:
    parser = argparse.ArgumentParser(
        description="Analyze an INA226 CSV capture for the Shiun power budget."
    )
    parser.add_argument("csv_path", type=Path, help="INA226 CSV capture")
    parser.add_argument(
        "--capacity_mah",
        type=float,
        default=1200.0,
        help="Battery capacity in mAh (default: 1200)",
    )
    parser.add_argument(
        "--plot",
        type=Path,
        default=None,
        help="Optional PNG output path for the current-vs-time plot",
    )
    args = parser.parse_args(argv)

    try:
        t, _v, i_amps = read_capture(args.csv_path)
    except (OSError, ValueError) as exc:
        print(f"error: {exc}", file=sys.stderr)
        return 2

    stats = summarise(t, i_amps, args.capacity_mah)
    print(f"Shiun power profile — {args.csv_path}")
    print_table(stats)

    if args.plot is not None:
        write_plot(t, i_amps, args.plot)
        print(f"  plot written        : {args.plot}")

    return 0


if __name__ == "__main__":
    sys.exit(main())
