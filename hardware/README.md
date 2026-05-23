# Shiun — `hardware/`

This directory is the design intent for Shiun's electronics. The KiCad
project itself is authored by the user and will land at `hardware/kicad/`
when the EVT layout is committed. The Markdown in this directory is what
that KiCad project must preserve — if the schematic and these documents
disagree, the documents are the spec and the schematic is the bug.

## What's in here

| File | Role |
|------|------|
| [`BOM.md`](BOM.md) | Bill of materials. Parts, packages, rationale, single-source risk, bring-up order. |
| [`pinout.md`](pinout.md) | STM32L476RGT6 pin assignment. The contract between schematic and firmware. |
| [`schematic-notes.md`](schematic-notes.md) | Design intent the schematic must preserve. Rails, grounding, charging, sensor gating, I²C topology, EXTI-from-STOP, e-paper, RGB LED, USB-C ESD, crystal, layout, test points, anti-patterns. |
| `kicad/` (pending) | The KiCad 8 project — schematic, PCB, fab outputs. User-authored; lands at EVT layout commit. |

For the mechanical side — enclosure shells, light pipe macro, fit
tolerances — see [`../enclosure/`](../enclosure/).

## Status

**EVT-class.** Engineering Validation Test. The board this directory
describes is intended for bring-up: confirm power budget, sensor
function, wake-from-STOP behavior, charge cycle, display refresh, and
the glance-light photometry. It is **not** production-ready — DVT will
add the BLE module, the cap-touch vs. tactile button decision, the
audio piezo (optional), and the rework that EVT will surface.

The KiCad project is the user's to author. This directory holds the
design intent it must preserve. Treat the Markdown as authoritative for
intent and the KiCad files as authoritative for the exact parts and
nets that get fabricated.

## Source-of-truth ordering

There are three sources of truth that touch the same pins:

1. [`pinout.md`](pinout.md) — design intent (Markdown)
2. `kicad/` — schematic (KiCad)
3. [`../firmware/src/`](../firmware/src/) — peripheral drivers (C)

When a pin moves, the order is **non-negotiable**:

1. Update `pinout.md` and the relevant section of `schematic-notes.md` **in the same commit** as the KiCad project change. These two must never disagree.
2. Bump the firmware module that depended on the changed pin in the **next commit**, referencing the previous commit's SHA in the message.
3. Never let any of the three sources drift. If a pin moves in firmware before the schematic catches up, revert the firmware change and start over from step 1.

The CI lint we will add at DVT diffs `pinout.md` against the firmware's
`peripherals.h` and refuses to land mismatches. Until then, this
ordering is the human protocol.

## First-board priorities

These mirror BOM section 8 — bring-up order, not random sampling.
Populate the board in this order and each step is independently
testable on the previous step's hardware.

1. **STM32L4 + LSE crystal + decoupling + SWD header.** Power from a bench supply (3.0 V into V_3V0 directly, buck unpopulated). Get the firmware blinking an LED on a free GPIO. **Verify the LSE oscillator starts and the RTC ticks at 32.768 kHz** — this is the make-or-break test for the crystal layout (see [`schematic-notes.md` §9](schematic-notes.md)).
2. **TPS62840 buck + battery + USB-C + charger + ESD.** Move off the bench supply. Verify V_3V0 ripple < 10 mV under load, charge cycle completes, VBUS sense reads correctly, and STAT pin behavior matches the datasheet truth table.
3. **SCD41 with its load switch and LDO.** First real CO₂ reading. Verify the gated rail powers off cleanly between samples (V_SENS_1V8 == 0 V to within multimeter noise when EN is low) and the SCD41 boot transient doesn't collapse V_1V8.
4. **VEML7700 ambient light + EXTI wake.** Confirm display-blanking behavior and — critically — that the MCU wakes from STOP2 on a falling edge of VEML_INT_N. Measure deep-sleep current at this stage: target ≤ 5 µA average with both sensors idle.
5. **E-paper.** Morning summary renders. Verify the 47 µF panel-VDD bulk is doing its job — V_3V0 ripple during refresh should stay under 30 mV. Confirm the FPC shield's 1 MΩ ESD bleed doesn't bond the shield to GND.
6. **RGB LED + light pipe.** Photometry pass with the printed enclosure: confirm ~40 mcd per channel at 5 % duty through the light pipe, no off-axis hotspot, color mixing acceptable at viewing angle.
7. **Cap-touch button.** Single-button UI works through the enclosure shell. Decide cap-touch vs. tactile for DVT based on this build.

Each step gives the firmware exactly the peripherals it expects at the
matching module in [`../firmware/src/`](../firmware/src/). If a step
fails, you stop and fix the hardware before moving on — running step N+1
on a broken step N produces noise, not data.
