# Shiun — Schematic design intent

This file is the design intent the KiCad schematic must preserve. The
schematic and PCB live in `kicad/` (user-authored). When the schematic
disagrees with this document, the schematic is wrong by default — open a
discussion before reconciling the other way.

Cross-references:

- Parts: [`BOM.md`](BOM.md)
- MCU pin contract: [`pinout.md`](pinout.md)
- Top-level constraints: [`../CLAUDE.md`](../CLAUDE.md)

## Block diagram

```
                +-------------+        +----------+
   USB-C  --->  | ESD TPD4S014| -----> | Polyfuse | --+
   (J1, U14)    +-------------+        | F1 500mA |   |
                                       +----------+   |
                                                      v
                                            +-------------------+
                                            | Schottky D1       |
                                            | PMEG2010ER        |
                                            +---------+---------+
                                                      |
                                          VBUS_PROT   |
                                                      v
                                            +-------------------+        +-----------+
                                            | MCP73831 charger  |<------>| LiPo BT1  |
                                            | U10 (500 mA)      |        | 1200 mAh  |
                                            +---------+---------+        +-----+-----+
                                                      | VBAT                   |
                                                      +<-----------------------+
                                                      |
                                                      v
                                            +-------------------+
                                            | TPS62840 buck U11 |
                                            | (60 nA Iq)        |
                                            +---------+---------+
                                                      | V_3V0 (logic rail)
                  +-----------------------------------+-----------------------+
                  |                                   |                       |
                  v                                   v                       v
        +------------------+               +-------------------+   +-------------------+
        | STM32L476 U1     |               | TPS7A0218 LDO U12 |   | VEML7700 U3       |
        | + LSE Y1 32.768k |               | (25 nA Iq)        |   | E-paper U4 (panel |
        | + decoupling     |               +---------+---------+   |  VDD, gated by    |
        +------------------+                         |             |  SSD1681 sleep)   |
                  |                                  | V_1V8       | RGB LED1 (anode)  |
                  | VDDA via ferrite                 v             +-------------------+
                  v                       +-------------------+
        +------------------+              | TPS22916 switch   |
        | V_ANA / VREF+    |              | U13 (EN = GPIO)   |
        | 100n+1u+10u stack|              +---------+---------+
        +------------------+                        |
                                                    v V_SENS_1V8 (gated)
                                          +-------------------+
                                          | SCD41 U2          |
                                          | CO2 / T / RH      |
                                          +-------------------+
```

USB-C → ESD → fuse → Schottky → charger ⇄ LiPo → buck → **V_3V0**.
V_3V0 powers MCU, VEML7700, e-paper panel VDD, RGB LED anode, and feeds
the LDO. The LDO produces **V_1V8**, which is gated by the load switch
to produce **V_SENS_1V8**, the only rail that touches the SCD41.

---

## 1. Power rails and grounding

Three rails, in order of authority:

| Rail | Source | Iq | Powers |
|------|--------|----|--------|
| **V_3V0** | TPS62840 buck (U11), 1 µH Murata DFE252012F-1R0M | 60 nA | MCU, VEML7700, e-paper panel VDD, RGB LED anode, LDO input |
| **V_1V8** | TPS7A0218 LDO (U12), input from V_3V0 | 25 nA | Load-switch input only |
| **V_SENS_1V8** | TPS22916 load switch (U13), input from V_1V8, EN from MCU GPIO PB12 (pin 26, `SCD41_ON_N`) | 0 nA when OFF | SCD41 VDD and VDDH |

Grounding rule: **star at the buck**. Every block's GND return goes
back to the TPS62840 GND pad, never daisy-chained block-to-block. The
buck GND pad is the topological centre of the ground plane. Use the
inner GND layer as the actual physical star; do not introduce splits.

Analog reference for the MCU (VDDA / VREF+, pin 6) gets:

- A **ferrite bead** (BLM18PG471SN1, 470 Ω @ 100 MHz) from V_3V0.
- Decoupling stack at the pin: **100 nF X7R 0402 + 1 µF X7R 0603 + 10 µF X5R 0805**, all within 3 mm of pin 6.
- Net name: `V_ANA`. Do not connect `V_ANA` to V_3V0 anywhere else.

Why: the SCD41 photoacoustic measurement is sensitive to supply ripple
coupling back through shared ground. Star ground at the buck and a
dedicated VDDA filter keep that path quiet, and incidentally make ADC
readings (charger STAT debouncing, VBUS divider sampling) repeatable.

Per-IC decoupling philosophy is in BOM section 5. Honour it: every IC
power pin gets a 100 nF X7R adjacent (≤ 2 mm), plus the 1 µF and 10 µF
bulk on each rail close to the regulator.

## 2. Battery and charging

- **Battery**: LiPo 503562, 1200 mAh, 3.7 V nominal, with its protection PCB. Connector keyed so it cannot be reversed.
- **Charger**: MCP73831T-2ACI/OT (U10), 500 mA programmed via PROG resistor (R_PROG = 2 kΩ → 500 mA per the datasheet's `I_REG = 1000 V / R_PROG` formula).
- **Charger input** comes off USB-C VBUS through:
  - F1: MF-PSMF050X-2 polyfuse, 500 mA hold, 1812 — series in the VBUS leg.
  - D1: PMEG2010ER Schottky, 1 A / 20 V, SOD-323 — reverse-protection. Cathode toward charger.
- **CC1 and CC2** each get a **5.1 kΩ 1 % 0402** resistor to GND. Two separate resistors, not one shared; the USB-C spec requires the host to see Rd on whichever CC line is connected. This advertises Shiun as a UFP drawing 5 V default current (≤ 500 mA).
- **STAT pin** (MCP73831, open-drain) → MCU PB15 (pin 20, `CHG_STAT_N`). 10 kΩ pull-up to V_3V0. Firmware uses this to draw the charging indicator on the e-paper.
- **VBUS sense divider**: 1 MΩ / 1 MΩ from VBUS to GND, midpoint → MCU PA1 (pin 21, `VBUS_DIV`). When plugged in, the midpoint sits at ~2.5 V — comfortably below VDDA + 0.3 V, comfortably above the ADC noise floor. Firmware lifts e-paper refresh restrictions and allows the panel hold to drop when VBUS is present.
- Add a 4.7 µF X5R 0805 from VBUS to GND on the board side of the polyfuse, to suppress hot-plug transients before they reach the charger.

## 3. Sensor rail gating

The SCD41 spends >99 % of its life off. The TPS22916 load switch (U13)
gates V_1V8 → V_SENS_1V8.

- **EN line** is driven by MCU PB12 (pin 26, `SCD41_ON_N`, active high). MCU drives EN low to power the rail off.
- **Required: 10 kΩ pull-down on EN to GND**, populated on the board. This is non-negotiable — without it, during MCU reset / brown-out / firmware crash with the GPIO tri-stated, EN floats and the rail can be inadvertently on, running the battery flat. The pull-down keeps the rail OFF by default.
- **10 µF X5R 0805 bulk on the gated side**, placed within 5 mm of the switch's VOUT pin, between V_SENS_1V8 and GND. This is sized to limit inrush when the rail re-energizes. The SCD41 boots hot — up to 75 mA peak during the first ~5 s of a photoacoustic measurement — and the bulk has to ride that without the V_1V8 rail collapsing.
- **100 nF X7R 0402** at each SCD41 VDD/VDDH pin (datasheet calls for both).
- **Slew control**: leave the CT pin on the TPS22916 floating (default slew) — the inrush bulk is what matters, not aggressive slew shaping.

Sequencing the wake: MCU drives EN high → wait ~2 ms for V_SENS_1V8 to settle (TPS22916 turn-on ≤ 1 ms typical, plus the 10 µF charge time) → SCD41 single-shot command over I²C → 5 s active → readout → MCU drives EN low. Total energy per sample is what closes the budget.

## 4. I²C bus topology

One bus, I2C1 on PB6 (SCL, pin 42) / PB7 (SDA, pin 43), AF4. Two devices:
SCD41 (0x62) and VEML7700 (0x10).

- **Pull-ups: 4.7 kΩ 1 % 0402 each to V_3V0, populated ONCE per line** — one location on the bus, not at each device. Placement: physically between the two devices, closer to the MCU end.
- VEML7700 sits on V_3V0 directly. SCD41 sits on V_SENS_1V8 (gated). The bus pull-ups must remain at V_3V0 — the I²C lines themselves are level-safe because both devices spec V_IO up to V_DD and the bus idles at V_3V0 either way.
- When V_SENS_1V8 is OFF, the SCD41 is fully unpowered and presents its bus pins as high-impedance. This is documented Sensirion behavior; do not add bus isolation FETs.
- **Bus length ≤ 50 mm total trace**. Bus capacitance budget at 4.7 kΩ pull-ups, 400 kHz fast-mode: ~120 pF. Trace + device input cap should stay under that. Keep the bus on the inner signal layer, GND-referenced.
- No I²C-bus repeaters, no level shifters, no MUXes.

## 5. EXTI-from-STOP constraint (the most easily broken thing)

The VEML7700 INT line (open-drain, active low) wakes the MCU from STOP2.

- Land it on **PA3** (pin 27, `VEML_INT_N`). PA3 → EXTI line 3.
- **Required: 10 kΩ pull-up to V_3V0** on the INT line. The VEML7700's INT is open-drain — without the pull-up, the line floats and EXTI never sees an edge.
- EXTI line 3 in STM32L4 is configurable to wake from STOP2 only when the EXTI source is on **Port A, B, C, or D**. The LQFP-64 exposes PA, PB, PC, and a partial PD only — there is no PE/PF/PG/PH pinout to accidentally choose. We're safe, but the principle holds: do not move VEML_INT to a port that doesn't exist on this package, and do not move it to PH3 if you swap to a larger package later. Falling-edge trigger.
- The INT line must not share its EXTI line number with any other pin we use. EXTI3 is dedicated to VEML_INT.

If this pin moves, every wake test in `tests/` will silently pass while the device drains its battery in two days. Treat as a flight-critical interface.

## 6. E-paper

GDEW0154M09, 1.54", 200×200, driver IC SSD1681. 3-wire SPI on SPI3.

| SSD1681 pin | MCU pin | Net | Notes |
|-------------|---------|-----|-------|
| CLK | 33 | EPD_SCK | SPI3_SCK, AF6 |
| DIN | 35 | EPD_MOSI | SPI3_MOSI, AF6 |
| /CS | 30 | EPD_CS_N | GPIO, idle high |
| DC | 31 | EPD_DC | GPIO, data/command select |
| /RST | 28 | EPD_RST_N | GPIO, idle high; pulse low > 10 µs to reset |
| BUSY | 29 | EPD_BUSY | input, high while driver is processing |

- The panel VDD sits directly on V_3V0. No load switch. The SSD1681 has a documented deep-sleep mode (≤ 10 µA quiescent) that the firmware enters after every refresh. This is sufficient; adding a switch would force a full re-init on every wake and waste the 5–10 ms boot time.
- **47 µF X5R 1210 bulk on the panel VDD pin**, placed within 5 mm of the FPC connector. The SSD1681's internal boost converter for the panel drive voltages pulses hard — without this bulk, V_3V0 ripple shows up on the SCD41's measurement. (Verified on the dev board: 30 mV V_3V0 ripple during refresh, gone with the 47 µF in place.)
- The FPC connector shield: **floating on the board side, tied to GND through a 1 MΩ resistor** for ESD bleed only. See section 12 — do not bond the shield to GND directly. The display panel's substrate develops triboelectric charge during refresh and a direct GND tie injects that charge into the ground plane.

## 7. RGB LED and light pipe

LITEON LTST-S326KGJRKT, 0606 common-anode RGB. Three TIM2 PWM channels.

- Common anode to V_3V0.
- Each cathode: **220 Ω 0402 in series**, then to its MCU pin (TIM2_CH1/2/3, pins 15/16/17). MCU drives the cathode side; PWM low = LED on. Firmware inverts polarity in the timer config so the duty cycle reads forwards.
- Default duty: **5 % at 1 kHz PWM**. At 5 % duty, average forward current per channel is ~0.5 mA, giving ~40 mcd output per the LITEON datasheet. This is the "glance light" intensity — visible across a dark bedroom, well below the 10 mcd threshold the sleep-medicine literature flags as melatonin-disruptive.
- Maximum duty: clamp in firmware at 30 %. Anything higher is for diagnostics only.

**Placement**: the LED must sit **4 mm below the light pipe inlet, on-axis with the pipe geometry generated by `enclosure/macros/light_pipe.FCMacro`**. The pipe is designed for a point source at that offset; off-axis placement causes a visible hotspot through the frosted output face. Mark the LED centroid as a fab-drawing dimension reference.

## 8. USB-C ESD

TPD4S014 (U14, DRY-10). Covers D+, D−, CC1, CC2 (4 lines, hence the part suffix). ±15 kV contact, ±8 kV air, IEC 61000-4-2 level 4.

- **Placement: within 5 mm of the USB-C connector's signal pins** (J1). The ESD diodes must see the strike before any other circuit does — trace length is the differentiator.
- **Continuous ground pour underneath U14**, stitched to the inner GND layer with at least 4 vias under the part. No splits, no thermal reliefs on the GND pad — the ESD return current needs the lowest-impedance path it can get.
- The TPD4S014's VBUS pin: tied to V_3V0 (per datasheet — this is the reference for the rail-clamp diodes, not a power input).

## 9. Crystal (the #1 thing to get right)

Abracon ABS07-32.768 kHz-T (Y1). 9 pF load. Drives the STM32L4's LSE
oscillator on OSC32_IN / OSC32_OUT (pins 3 / 4).

- **Load capacitors: 12.5 pF C0G 0402 each side**, from each crystal pin to GND. The math: `C_L = (C1·C2)/(C1+C2) + C_stray`. For a 9 pF crystal with ~3 pF stray (typical short-trace layout), C1 = C2 = 12 pF gives effective load close to 9 pF. We round up to 12.5 pF to compensate for the stray we can't fully predict.
- **Stray capacitance must be controlled by layout**:
  - Trace length from crystal pin to MCU pin **≤ 6 mm each side**, matched within 0.5 mm.
  - **Ground guard ring** around the crystal pads, tied to the inner GND layer with at least 3 stitching vias per side.
  - **No copper pour under the crystal body** on any layer. Cut the pour back at least 2 mm from the crystal footprint outline.
  - **No high-speed signals within 5 mm** of the crystal traces. SPI3 (EPD), I²C1, and SWD all stay away.
  - The MCU's OSC32 pins are not exposed for probing — adding a test point loads the oscillator and stops it.
- C0G dielectric is mandatory. Do **not** substitute X7R or X5R for load caps — temperature coefficient destroys the load match and the crystal stops starting reliably between 0 °C and 40 °C.

If this oscillator does not start, the RTC does not run, wake intervals do not happen, and the product is a brick. This is the failure mode CLAUDE.md flags as the single biggest hardware risk.

## 10. Layout intent

- **4-layer stackup**: signal / GND / V_3V0 / signal. Standard JLC / OSHPark stack.
- The GND layer is continuous. The V_3V0 layer is mostly poured V_3V0 with V_1V8 as a localized island near the LDO; V_SENS_1V8 stays on signal layers because it only feeds one IC.
- **Antenna keep-out**: a rectangular keep-out zone matching the eventual nRF52840 MDBT50Q-1MV2 module footprint, on all four layers, with the inner two layers void of pour as well. Mark in silkscreen as `BLE KEEPOUT`. The module lands at DVT; the EVT board reserves the real estate so we don't have to re-spin to add BLE.
- **SCD41 thermal keep-out**:
  - **No copper pour under the SCD41 body** on any layer. The sensor reports its own die temperature; copper underneath couples board temperature into the reading and biases T/RH by 1–2 °C.
  - **No power-dissipating components within 10 mm** of the SCD41. The TPS62840 inductor, MCP73831, LDO, and the e-paper boost components all stay outside this exclusion.
  - The SCD41 sits at the **edge of the board**, with the enclosure cutout providing the airflow path. The 10 mm exclusion is measured on-board only; the enclosure cutout is documented in `enclosure/`.

## 11. Test points

1 mm round pads, no headers. The bench rig has spring-loaded probes (Feinmetall F75412B100G300) on a 2.54 mm grid.

| TP | Net | Why |
|----|-----|-----|
| TP1 | V_3V0 | Main logic rail — voltage + ripple |
| TP2 | V_1V8 | LDO output — confirm regulator health |
| TP3 | V_SENS_1V8 | Gated rail — verify load switch sequencing |
| TP4 | GND | Reference (one of three) |
| TP5 | GND | Reference (two of three) — for differential probes |
| TP6 | GND | Reference (three of three) — near the SCD41 for sensor-rail measurements |
| TP7 | NRST | MCU reset — manual reset during bring-up |
| TP8 | SWD_CLK | SWD clock |
| TP9 | SWD_IO | SWD data |
| TP10 | UART_TX | USART2 TX from MCU |
| TP11 | UART_RX | USART2 RX into MCU |
| TP12 | I2C1_SCL | Bus scope |
| TP13 | I2C1_SDA | Bus scope |
| TP14 | VEML_INT_N | EXTI wake line — scope the wake events |

Place the test points on a 2.54 mm grid in a single cluster near the SWD header. The bench rig's bed-of-nails is built around that grid.

## 12. Things you must not do

These are the failure modes already burned in to the design intent. Do not undo them.

1. **Do not put the SCD41 next to the TPS62840 inductor.** Magnetic coupling from the buck's switch node aliases into the SCD41's photoacoustic resonator and shows up as a ~5–15 ppm offset that drifts with load. The 10 mm power exclusion (section 10) is the rule; the inductor is the specific offender.
2. **Do not run the I²C bus near the LED PWM traces.** 1 kHz PWM ripple capacitively couples into the I²C SDA edges and the SCD41 occasionally NACKs. Keep ≥ 5 mm separation; if forced to cross, cross at 90°.
3. **Do not omit the LSE crystal load caps.** They look optional in some reference designs (because some MCUs have internal load caps). The STM32L4 does not. Without them the crystal does not start reliably across temperature. This is the failure mode CLAUDE.md calls out by name.
4. **Do not connect the e-paper FPC shield to GND directly.** Leave it floating on the board side and tie through a **1 MΩ 0402** ESD bleed resistor to GND. A direct GND tie injects triboelectric charge from the panel substrate into the ground plane during refresh, which shows up as a glitch on V_ANA and corrupts the next charger-STAT ADC sample.

Anything else here can be revisited with evidence. These four cannot.
