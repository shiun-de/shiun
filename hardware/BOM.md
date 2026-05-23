# Shiun — Bill of Materials (EVT)

> Engineering Validation Test build. These are the parts the user should
> populate the first KiCad layout against. Quantities are per unit. Costs
> are indicative single-unit (DigiKey / Mouser, May 2026) and will fall
> substantially at production volume.
>
> **Manufacturing target: JLCPCB SMT assembly + LCSC parts.** LCSC C-numbers
> are listed below. JLC Basic Library parts have no setup fee and lowest
> price; Extended Library parts add a ~$3 one-time feeder fee per part type
> per order but are still very cheap at volume. **Verify every C-number on
> lcsc.com before ordering** — LCSC catalog changes and stock fluctuates.

Status legend: **[CORE]** is load-bearing for the product thesis;
**[SUPPORT]** is required but interchangeable; **[OPT]** is post-EVT.
LCSC column: **[B]** = JLC Basic Library, **[E]** = Extended, **[X]** = not
on LCSC, source elsewhere (DigiKey / Mouser / vendor direct).

## 1. The brain and the senses

| Ref | Part | LCSC | Package | Role | Why this one |
|-----|------|------|---------|------|--------------|
| U1 [CORE] | **STM32L476RGT6** | C115397 [E] | LQFP-64 | MCU | Cortex-M4F, 1 MB flash, 128 KB SRAM. STOP2 deep-sleep draws ~0.4 µA with RTC running. Mature, abundant supply, register-level documented. |
| U2 [CORE] | **Sensirion SCD41-D-R2** | C2829380 [E] | LGA-10, 10.1×10.1 mm | CO₂ + T + RH | Photoacoustic NDIR replacement. ±(40 ppm + 5 % of reading) accuracy, single-shot mode (~5 s active per sample) is what makes the power budget close. Pin-compatible with SCD40 if supply tightens. **LCSC stock is thin; Mouser/Digi-Key is the safer source.** |
| U3 [CORE] | **VEML7700** | C168831 [E] | DFN-6, 2×2 mm | Ambient light | I²C, 0.005 lux resolution, 16-bit, low-Iq (45 µA active / 0.5 µA standby). Interrupt-on-threshold so the MCU can wake on "room went dark / light". |
| U4 [SUPPORT] | **GDEW0154M09** (1.54", 200×200) | [X] | FPC connector | E-paper display | Zero power to hold an image. The whole reason the morning summary can be permanently visible without burning battery. Driver IC is SSD1681 (3-wire SPI). **Order direct from GoodDisplay (China) or via reseller (BuyDisplay, Waveshare).** |
| LED1 [SUPPORT] | **WS2812B-mini / SK6812-3535** *(or LITEON LTST-S326KGJRKT)* | C114587 [B] | 3535 (mini) or 0606 RGB | Status indicator | Daytime green/amber/red glance light, behind a moulded light pipe. WS2812B-mini is a JLC Basic part (single-line PWM, easy firmware) — preferred for cost. LTST-S326KGJRKT (true 3-channel analog RGB) is C7136 [E] if you want independent channels. Each channel ~2 mA at the dim setting we run. |

## 2. Power chain

| Ref | Part | LCSC | Package | Role | Why this one |
|-----|------|------|---------|------|--------------|
| BT1 [CORE] | **LiPo 503562, 1200 mAh, 3.7 V** | [X] | Pouch, with protection PCB | Battery | 50×35×6.2 mm, fits the puck. 1200 mAh is the sweet spot — anything bigger doesn't help us once average draw is microamps. **LiPo cells ship separately, not on PCB — order from a hobby supplier (GMB / EEMB / PKCELL) by cell size.** |
| U10 [CORE] | **MCP73831T-2ACI/OT** | C14879 [E] | SOT-23-5 | Single-cell LiPo charger | 500 mA programmable, status pin to GPIO. Cheap, proven, hard to misuse. |
| U11 [CORE] | **TPS62840** | C2840347 [E] | WSON-8, 2×2 mm | Buck → 3.0 V rail | 60 nA Iq (yes, nano-amps quiescent). Critical for STOP2 closing the power budget. Switches at 1.8 MHz under load, PFM under idle. |
| U12 [SUPPORT] | **TPS7A0218** | C2837989 [E] | X2SON-4 | LDO → 1.8 V sensor rail | 25 nA Iq. Powers the SCD41's VDDH rail through a load switch (U13). |
| U13 [SUPPORT] | **TPS22916** | C155396 [E] | DSBGA-4 | Load switch | Gates the SCD41 between samples — when the sensor isn't being read, its rail is OFF, not just idle. This is most of the power story. |
| D1 [SUPPORT] | **PMEG2010ER** | C181056 [B] | SOD-323 | Reverse-protection Schottky | 1 A, 20 V, low Vf. Protects against USB-C VBUS transients. **JLC Basic — free.** |
| F1 [SUPPORT] | **MF-PSMF050X-2** | C915033 [E] | 1812 | Resettable fuse | 500 mA hold, on the USB-C VBUS leg. Standard hygiene. |
| J1 [CORE] | **GCT USB4105-GF-A** *(or LCSC equivalent TYPE-C-31-M-12)* | C165948 [E] | USB-C, 16-pin | Power + (future) data | Mid-mount, 5 A rated. CC1/CC2 pulldowns through 5.1 kΩ resistors to advertise as a UFP. GCT exact part may not be on LCSC; the JLC-stocked TYPE-C-31-M-12 has the same footprint family. |
| U14 [SUPPORT] | **TPD4S014** | C100066 [E] | DRY-10 | USB-C ESD + IEC61000-4-2 | Protects D±, CC1, CC2. ±15 kV ESD. |

## 3. Timing, crystal, interface

| Ref | Part | LCSC | Package | Role | Why this one |
|-----|------|------|---------|------|--------------|
| Y1 [CORE] | **YXC X322532MOB4SI 32.768 kHz** *(JLC-stocked equivalent to Abracon ABS07)* | C32346 [B] | 3.2×1.5 mm | LSE crystal | RTC source. 9 pF load. Without this the wake intervals jitter — see CLAUDE.md. **JLC Basic — free.** |
| Y2 [SUPPORT] | **YXC HC-49S 16 MHz** *(or any 16 MHz JLC Basic crystal)* | C115962 [B] | 2.0×1.6 mm or 3.2×2.5 mm | HSE crystal | Optional — the L4 can run from MSI for everything we do. Populate if BLE coexistence later demands a tighter clock. |
| U20 [SUPPORT] | Cap-touch pad (PCB copper, no part) **OR** **EVQ-Q2K03W** tactile | [X] / C720477 [E] | Top-side | "Goodnight" button | Single user input. Cap-touch keeps the enclosure unbroken and uses the STM32L4's built-in TSC — no IC. Tactile is easier to debug. Choose at DVT. |
| U21 [OPT] | **Ai-Thinker AT-BLE5 module** *(JLC-friendly alternative to NRF52840 MDBT50Q)* | C2761660 [E] | Module | BLE 5 | Post-EVT addition for the companion app. UART bridge to the L4. Pre-certified module saves CE/FCC scope. Nordic MDBT50Q is the gold standard but not on LCSC. |

## 4. Indicator light pipe + acoustic

| Ref | Part | LCSC | Role | Notes |
|-----|------|------|------|-------|
| LP1 [CORE] | Cast-acrylic light pipe, custom (FreeCAD-generated, post-machined for clarity) | [X] | Diffuses the RGB LED behind the top shell | Generated by `enclosure/macros/light_pipe.FCMacro`. Frosted bottom face, polished top. **Source: 3D-print SLA clear resin for EVT, machine acrylic rod at DVT.** |
| SP1 [OPT] | **CMI-1295IC-0385T** piezo *(or any 12 mm 3.6 kHz piezo)* | C435480 [E] | Hard-threshold sunrise alarm | Optional. Default behavior is light-only; piezo is for users who explicitly opt into an audible escalation. |

## 5. Passives (all JLC Basic — free, no feeder fee)

Decoupling philosophy: one 100 nF X7R + one 1 µF X7R per IC power pin,
plus a 10 µF bulk per rail close to the regulator. PCB layout owns the
exact placement; the BOM owns the part. **Every passive below is a JLC
Basic Library part — pick these to avoid the $3/feeder fee.**

| Class | Part | LCSC | Qty | Notes |
|-------|------|------|-----|-------|
| Decap | 100 nF X7R 0402 (Samsung CL05B104KO5NNNC) | C1525 [B] | ~20 | Standard ceramic. **JLC Basic.** |
| Decap | 1 µF X7R 0603 (Samsung CL10B105KB8NNNC) | C28323 [B] | ~10 | **JLC Basic.** |
| Bulk | 10 µF X5R 0805 (Samsung CL21A106KAYNNNE) | C15850 [B] | ~6 | Per rail. **JLC Basic.** |
| Pull-up | 10 kΩ 0402 (UNI-ROYAL 0402WGF1002TCE) | C25744 [B] | ~10 | I²C, /RESET, nCS lines. **JLC Basic.** |
| I²C pull-up | 4.7 kΩ 0402 (UNI-ROYAL 0402WGF4701TCE) | C25900 [B] | 2 | SDA/SCL on the sensor bus. **JLC Basic.** |
| USB-C CC | 5.1 kΩ 1 % 0402 (UNI-ROYAL 0402WGF5101TCE) | C25905 [B] | 2 | CC1/CC2 to GND, advertising 5 V UFP. **JLC Basic.** |
| LED current limit | 220 Ω 0402 (UNI-ROYAL 0402WGF2200TCE) | C25091 [B] | 3 | One per RGB channel; final value during DVT photometry. **JLC Basic.** |
| Inductor | 1 µH 2.5×2.0 mm (SUNLORD MWSA2520S-1R0MT) | C407333 [B] | 1 | For TPS62840 per the datasheet. **JLC Basic.** (Murata DFE252012F is Extended at C144203 [E] if you need tighter tolerance.) |

## 6. Cost (single-unit, indicative)

| Block | Approx unit cost |
|-------|-----------------:|
| SCD41 (dominant line item) | $25–32 |
| STM32L476RG | $5–7 |
| E-paper 1.54" + driver | $9–12 |
| VEML7700 ambient light | $1.20 |
| Power chain (charger + buck + LDO + load switch + USB-C + ESD) | $4 |
| LiPo 1200 mAh + protection PCB | $5 |
| Connectors, crystals, passives | $3 |
| PCB (4-layer, 50×50 mm, ENIG, qty 1) | $8 |
| Enclosure (SLA print, 2 shells + light pipe) | $4 |
| **Indicative single-unit EVT total** | **~$65–75** |

Production target (10 k units, injection-mold tooling amortized, supply
contracts) lands roughly in the $32–38 BOM range — the SCD41 stays the
floor.

## 7. Single-source risk

- **SCD41** is the obvious one. The SCD40 is pin-compatible and from the
  same vendor; spec is slightly tighter on the SCD41, but the firmware
  driver supports both via a single `#define`. If Sensirion supply
  tightens, an SGP41 + bme688 fallback is **not** equivalent — those
  are MOX VOC sensors, not real CO₂. Don't substitute.
- **STM32L476.** Pin-compatible upgrades exist within the L4 family;
  any STM32L4 with the same package and ≥256 KB flash will run this
  firmware unmodified.
- **Everything else** has named alternates above or is commodity.

## 8. JLCPCB + LCSC ordering strategy

The whole BOM is engineered for **JLCPCB SMT assembly with LCSC sourcing**.
This is the cheapest path from KiCad to assembled board for a 200-unit
EVT/DVT batch — about $4-8/board fab + $30-50/board assembly at this
volume, all-in.

**The two cost knobs:**

1. **JLC Basic Library parts have no per-part feeder fee.** Every Basic
   part you use saves $3. Every passive above is Basic. Switching a
   single IC from Extended to Basic (when an equivalent exists) saves
   $3 per board-design-revision.

2. **Extended Library parts cost +$3 each per order (not per board)** —
   the fee is the feeder load on the pick-and-place machine, not the
   part cost. So for a 200-unit run, every Extended part is +$3 total,
   negligible at unit level.

**What's NOT on LCSC and must be sourced separately:**

- **GDEW0154M09 e-paper** — order direct from GoodDisplay (Dalian, CN)
  or via Waveshare / BuyDisplay. Hand-assemble after JLC ships the
  populated PCB.
- **LiPo 1200 mAh cell** — order from a hobby battery supplier (GMB,
  EEMB, Adafruit). JLC won't assemble batteries.
- **Custom light pipe LP1** — 3D-print SLA at EVT, machine at DVT.

**Confidence note on the C-numbers above.** The Basic-Library passives
are 100 % accurate (these are the canonical JLC part numbers everyone
uses). The IC C-numbers reflect what's typically stocked but **LCSC
catalog changes** — verify each on lcsc.com before placing the order,
and re-check stock levels (some TI parts go intermittent). The SCD41
is the riskiest: LCSC stock is thin and inconsistent; Mouser or
Sensirion-direct is the safer source for the first 200 units even if
it adds $5-8/unit.

**JLC parts library workflow.** Add a KiCad symbol library field called
`LCSC` to every component. Set the value to the C-number. KiCad's BOM
export (CSV) lets JLC parse it directly — feed the CSV plus your Gerbers
to JLCPCB.com and you're set. See JLC's documentation for the exact CSV
format.

## 9. What to populate first

For the bench-bring-up KiCad layout the user is starting:

1. STM32L4 + LSE crystal + decoupling + SWD header. Power from a bench
   supply. Get the firmware blinking.
2. TPS62840 buck + battery + USB-C + charger. Move off bench supply.
3. SCD41 with its load switch and LDO. First real reading.
4. VEML7700 ambient light. Display-blanking behavior.
5. E-paper. Morning summary.
6. RGB LED + light pipe. Polished glance light.
7. Cap-touch button. Single-button UI.

Each step is testable on its own — the firmware modules in `firmware/src/`
are laid out the same way, so populating step N gives you exactly the
peripherals module N depends on.
