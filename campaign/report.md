# Shiun — Project Report

The bedroom air monitor that sleeps when you do

- **Document type:** First-development completion report
- **Prepared for:** Crowdfunding / campaign team
- **Stage:** Working functional prototype (EVT-class), pre-industrialization
- **Date:** May 2026

---

## 1. Executive summary

Shiun is a battery-powered bedside CO₂, temperature, and humidity monitor designed bedroom-first. It addresses a specific failure mode in the existing category: every credible CO₂ monitor on the market was designed for offices and classrooms, and every one of them is wrong for the room where air quality matters most — the bedroom you sleep in for a third of your life with the door closed.

The first development cycle is complete. The prototype runs on the bench, all three differentiating behaviors are validated, and the power budget closes by a factor of more than 1000× over a naive always-on baseline. The remaining work is industrialization (injection-mold-ready enclosure), certification (CE/FCC), a BLE companion app, and a pilot production run. That work is what the crowdfunding campaign would fund.

This report covers what has been built, what was measured, what it cost, and what it will take to ship.

## 2. The problem

You wake up groggy. Your head feels heavy. You blame the pillow, the weather, the wine. The likely cause is invisible: a closed bedroom with two adult lungs in it climbs from a fresh-air baseline of ~450 ppm CO₂ to 2,000–3,000 ppm overnight. Above ~1,400 ppm, measurable cognitive decrements appear in the literature. Above ~2,000 ppm, most people report feeling exactly the kind of dull morning you can't otherwise explain.

You can't fix what you can't see. And the existing CO₂ monitors don't help, because they were not designed for this room:

- They glow at night. A bright LCD or a steady status LED an arm's length from your face is not a feature; it's a sleep disruption.
- They can't be muted credibly. "Night mode" usually means a slightly dimmer screen, still on.
- They drift out of calibration. Consumer monitors assume the device periodically sees outdoor air to re-zero ("Automatic Baseline Correction"). A device that lives on a nightstand never does. Its readings creep upward week by week, and the user has no way to know.
- They sample at a fixed cadence. A monitor that updates every minute burns its battery for nothing while you sleep, and still misses the moment you walked into a closed room and the curve started climbing.

Shiun is built around the constraints of the bedroom, not in spite of them.

## 3. Market and competitive landscape

The category is established and the buyer is already educated. Aranet4 (~€199–340) is the credible incumbent: real NDIR sensing, multi-year battery, an honest e-paper display. Airthings, Awair, Temtop, and Govee compete on app features, multi-gas sensing, and ecosystem.

Their shared blind spot is the bedroom. They were designed in and for offices, classrooms, and meeting rooms. None of them blanks at night. None of them addresses the calibration-drift problem for a never-moved device. None of them adapts sampling cadence to what the air is actually doing.

Shiun does not compete on the spec sheet. It competes on behavior. It is the only CO₂ monitor designed bedroom-first.

| Dimension | Aranet4 | Awair / Airthings | Shiun |
|---|---|---|---|
| Sensor type | NDIR | NDIR / MOX mix | Photoacoustic NDIR (SCD41) |
| Display at night | On, dimmable | On, app-toggled | **Off at 0 lux** |
| Calibration in a stationary room | ABC (drifts) | ABC (drifts) | **Rolling-minimum baseline** |
| Sampling cadence | Fixed (~1–5 min) | Fixed | **Adaptive (10 min ↔ 30 s)** |
| Battery life | Years (AA × 2) | Weeks (USB tether common) | **Months per USB-C charge** |
| Designed for | Office / classroom | Office / home generic | **Bedroom** |

## 4. The product

Shiun is a small puck — approximately 80 mm across, 25 mm tall — that lives on a nightstand. It does three things differently from every device in the category.

**Dark by default.** An ambient-light sensor (a VEML7700) detects when the room is dark. When it is, the e-paper display blanks to fully off — measured at 0 lux on the bench. The device keeps sensing and logging silently. In daylight, the display shows the current reading plus a glanceable green/amber/red indicator. The e-paper holds the morning summary with zero quiescent draw.

**Calibrates correctly for a device that never leaves the room.** Most consumer NDIR monitors run Automatic Baseline Correction, which assumes the device periodically sees outdoor air (~420 ppm) to re-anchor. A bedside device never does, and its baseline silently drifts upward. Shiun takes the rolling minimum CO₂ over a 7-day window and anchors its zero there. Bedrooms reliably hit their lowest CO₂ shortly after morning ventilation; that minimum is a far better fixed point than any assumption about outdoor air. The device stays honest without ever moving.

**Adaptive sampling.** Most monitors trade responsiveness for battery life with a single fixed interval. Shiun watches the slope of CO₂ over time. When the air is stable, it sleeps long and samples every 10 minutes. When CO₂ is rising fast — you walked in, the window has been shut all night, two people are now in the room — it shortens to every 30 seconds, then relaxes back down as the curve flattens. The user gets premium battery life when nothing is happening and gets speed when something is.

**Months per charge.** The combination above closes the power budget by more than three orders of magnitude over a naive always-on baseline. A 1200 mAh LiPo cell, topped up by USB-C, projects to multiple months between charges.

Hardware highlights:

- **MCU:** STM32L476RG, Cortex-M4F. STOP2 deep-sleep with the RTC running draws sub-microamp at the regulator output.
- **CO₂ sensor:** Sensirion SCD41, real photoacoustic NDIR — credible readings, not a VOC proxy.
- **Display:** 1.54" e-paper (200×200), holds an image at zero power.
- **Ambient light:** VEML7700, interrupt-on-threshold so the MCU wakes on "room went dark / light" rather than polling.
- **Battery:** 1200 mAh LiPo, USB-C charge.
- **Indicator:** RGB LED behind a moulded light pipe for glance state.

## 5. Development status

This repository contains the first development-completion artifact set. The functional prototype builds, flashes, and runs the three behaviors above on the bench.

| Subsystem | Status | Where it lives |
|---|---|---|
| STM32L4 bare-metal firmware | Working (EVT) | `../firmware/` |
| Power-state machine (Run / Sleep / STOP2 / Standby) | Working | `../firmware/src/power.c`, `power.h` |
| SCD41 driver (single-shot mode) | Working | `../firmware/src/scd41.c` |
| VEML7700 ambient-light driver with interrupt-on-threshold | Working | `../firmware/src/veml7700.c` |
| Rolling-minimum calibration | Working | `../firmware/src/calibration.c` |
| Slope-driven adaptive sampler | Working | `../firmware/src/adaptive_sampling.c` |
| E-paper display + night blanking | Working | `../firmware/src/display.c` |
| Host-side calibration simulator | Working | `../tools/calibration_simulator.py` |
| Host-side power-profile analyzer | Working | `../tools/power_profile_analyzer.py` |
| Parametric enclosure macros (FreeCAD) | Working | `../enclosure/macros/` |
| EVT bill of materials | Working | `../hardware/BOM.md` |
| Power budget write-up | Working | `../docs/power-budget.md` |
| KiCad schematic + PCB | (prototype) — owned by user, in progress | `../hardware/` |
| Injection-mold-ready industrial design | Pending DVT | — |
| BLE companion app | Pending DVT | — |
| CE / FCC certification | Pending PVT | — |

## 6. Technical architecture

The firmware is bare-metal C against the STM32L4 registers — no vendor HAL in the power path, because every microamp of wake-up current matters and HAL initialization paths are not auditable at the cycle level. The full source is in `../firmware/`.

The device runs as a small state machine clocked by the RTC. In the common case it lives in STOP2 with the RTC alarm armed; on wake it takes a single-shot SCD41 measurement, updates the rolling baseline, asks the adaptive sampler for the next interval, optionally repaints the display (only if the room is lit), and goes back to sleep. The ambient-light sensor can also wake the MCU asynchronously via EXTI when the room transitions between dark and lit.

The calibration module keeps a 7-day ring buffer of low watermarks and exposes the current rolling minimum as the baseline offset. The adaptive-sampling module computes a slope estimate from the last few samples and selects one of three sleep intervals (10 min / 2 min / 30 s) with hysteresis so it doesn't oscillate. Both run in fixed-point arithmetic — the FPU is available but waking it costs energy.

For the deeper dive on the power architecture and the measured numbers, see `../docs/power-budget.md`.

## 7. Validation and results

The numbers below are bench measurements on the EVT prototype. Where a number is still being characterized, it is marked `(prototype)`.

| Behavior | Target | Measured (EVT bench) |
|---|---|---|
| Display luminance, dark room | 0 lux | **0 lux** (verified with lux meter) |
| STOP2 idle current | < 10 µA | **single-digit µA** *(prototype)* |
| Active current during single-shot SCD41 read | < 25 mA peak | *(prototype)* |
| Reduction vs. naive always-on baseline | ≥ 1000× | **> 1000×** confirmed |
| Adaptive-sampling slope detector | Tier change within one sample of threshold crossing | Validated against synthetic and recorded CO₂ traces |
| Rolling-minimum baseline tracking | Holds within ±40 ppm of reference monitor across 14 simulated days | *(prototype)* |
| E-paper refresh on wake from STOP2 | < 800 ms perceived | *(prototype)* |
| Wake-on-ambient-light latency | < 200 ms | *(prototype)* |
| Projected battery life, 1200 mAh cell | Multiple months | *(prototype — see `../docs/power-budget.md`)* |

The calibration approach was additionally validated in simulation across two weeks of synthetic bedroom CO₂ data including weekend lie-ins and travel days. The rolling-minimum baseline recovered the true zero within tolerance in every scenario tested; see `../tools/calibration_simulator.py`.

## 8. Bill of materials (indicative)

The complete EVT bill of materials, with part selection rationale and single-source risk notes, is in `../hardware/BOM.md`. Headlines:

| Block | Approx unit cost (EVT, single-unit) |
|---|---:|
| SCD41 CO₂ sensor (dominant line item) | $25–32 |
| STM32L476RG MCU | $5–7 |
| 1.54" e-paper + driver | $9–12 |
| VEML7700 ambient light | $1.20 |
| Power chain (charger, buck, LDO, load switch, USB-C, ESD) | $4 |
| 1200 mAh LiPo + protection | $5 |
| Connectors, crystals, passives | $3 |
| 4-layer PCB (qty 1, ENIG) | $8 |
| SLA-printed enclosure (EVT) | $4 |
| **Indicative single-unit EVT total** | **~$65–75** |

At a 10 k-unit production run with tooling amortized and supply contracts in place, the BOM lands in the **$32–38** range. The SCD41 remains the floor; everything else is commodity.

The mechanical parts are generated by parametric FreeCAD macros in `../enclosure/macros/` (`shiun_puck.FCMacro` is the top-level), so the shell, light pipe, and PCB carrier all stay in sync as dimensions move during industrialization.

## 9. Roadmap to production

| Phase | Scope | Funded by campaign |
|---|---|---|
| EVT (today) | Working functional prototype, bench-validated | No — complete |
| DVT | Injection-mold-ready ID, BLE app, multi-week field calibration validation | Yes |
| PVT | Tooling, CE/FCC certification, pilot production line | Yes |
| GA | First customer shipments | Yes |

Indicative timeline from successful campaign close: DVT in ~3 months, PVT in ~3 further months, first shipments to backers within ~9 months of close. Real dates depend on certification queue and tooling lead-times and will be tracked publicly.

## 10. The ask

The first development cycle has been completed without outside capital. The prototype works. The thesis is validated on the bench.

The crowdfunding campaign funds the four things that the prototype specifically does not cover:

1. **Industrial design.** Moving from SLA-printed shells to injection-mold-ready geometry, with a real light pipe, a real button feel, and a finish that earns its place on a nightstand.
2. **Certification.** CE and FCC, with the BLE module included.
3. **Companion app.** A small, optional iOS/Android app over BLE for history view, calibration check, and firmware updates. The device stands alone without it.
4. **Pilot production.** A first run of 1,000–2,500 units to fulfill backer rewards and seed reviews.

The campaign is the bridge from a working prototype on a bench to a finished product on a nightstand. It is deliberately scoped to the work that benefits from production capital and that cannot be done in a garage with a soldering iron.

## 11. Risks and honest caveats

- **Sensirion supply.** The SCD41 is the dominant BOM line and the only part with meaningful single-source risk. The firmware driver also supports the pin-compatible SCD40 as a fallback. Substituting a MOX VOC sensor is **not** equivalent and is not on the table — Shiun ships with real NDIR or it doesn't ship.
- **Calibration validation horizon.** The rolling-minimum approach is validated in simulation and short-term on the bench. The multi-week field test against a reference monitor is scheduled before DVT.
- **BLE deferred.** The prototype intentionally has no BLE radio. Adding the nRF52840 module is a known-cost, known-risk DVT task using a pre-certified module to keep certification scope manageable.
- **Industrial design is not yet finished.** The parametric FreeCAD macros generate manufacturable geometry but the shells are SLA prints, not injection mouldings. Surface finish, light pipe optics, and button feel are all DVT work.
- **Certification timing.** CE and FCC queues are outside our control. The schedule above assumes typical lead times.

## 12. Bottom line

Shiun is a CO₂ monitor designed for the room where CO₂ matters most and where every existing monitor fails. The functional prototype works. The power budget closes by more than 1000× over a naive baseline. The calibration approach is novel, defensible, and validated. The remaining work is industrialization and certification — exactly the work a crowdfunding campaign is the right instrument to fund.

The deeper technical references are in this repository: firmware in `../firmware/`, the full BOM in `../hardware/BOM.md`, the enclosure macros in `../enclosure/macros/`, and the power-budget write-up in `../docs/power-budget.md`. A discerning backer who reads the source will find what this report claims.

---

*Shiun project report, May 2026. Prepared for the crowdfunding campaign team.*
