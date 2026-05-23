# Shiun engineering docs

The deep-dives in this directory explain why Shiun is built the way it is.
Each document is self-contained, but they make most sense read in this
order:

1. [`architecture.md`](architecture.md) — the system as a state machine.
   How the firmware is organised, what runs where, and how a single
   sample event flows from RTC wake to STOP2.
2. [`power-budget.md`](power-budget.md) — the µA-by-µA accounting that
   turns "battery-powered CO₂ monitor" into "months between charges".
   Where the energy goes, what we cut, and the duty-cycle math.
3. [`calibration.md`](calibration.md) — the rolling-minimum baseline
   design. Why ABC fails on a never-moved device and what we do instead.
4. [`adaptive-sampling.md`](adaptive-sampling.md) — the slope-driven
   sampler. The three tiers, the hysteresis rule, and why the average
   current trace becomes the product's signature graph.

If you are touching the firmware, start with `architecture.md` and then
read `firmware/src/scheduler.c` — the scheduler is the entire control
loop in about 200 lines of C.

If you are building the bench setup or reproducing the runtime numbers,
go straight to `power-budget.md` and then to `tools/README.md`.

If you are evaluating whether the calibration story holds together,
`calibration.md` describes the algorithm and `tools/calibration_simulator.py`
exercises it against synthetic 14-day traces.
