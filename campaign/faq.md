# Shiun — FAQ

### How is Shiun different from an Aranet4?

The Aranet4 is a good office and classroom monitor — the credible incumbent in real NDIR consumer sensing. Shiun is built specifically for the bedroom: it blanks to 0 lux at night, it uses a 7-day rolling-minimum baseline instead of Automatic Baseline Correction (which silently drifts in a never-moved device), and it adapts sampling cadence from 10 minutes down to 30 seconds based on the slope of CO₂. Aranet's strengths and Shiun's strengths solve different problems.

### Does the e-paper display burn battery?

No. E-paper holds an image with zero quiescent current — that is the whole reason we chose it. Shiun only spends energy when it repaints the screen, which happens at most a handful of times an hour in daylight and not at all when the room is dark.

### What if my bedroom never opens a window — does the rolling-minimum calibration still work?

Yes, as long as there is some periodic ventilation event over a week. Even in apartments with the windows closed, the lowest CO₂ in a 7-day window is reliably the cleanest air the device sees, and that point is a usable zero. Shiun does not require outdoor air; it requires "the cleanest air this device sees in a week," which is a much weaker assumption. If the rolling minimum drifts beyond +200 ppm of the expected outdoor baseline, the firmware raises a "calibration uncertain" flag on the morning summary so you know to ventilate the room.

### When does it ship?

Indicative timeline from a successful campaign close: DVT in ~3 months, PVT in ~3 further months, first shipments to backers within ~9 months. Certification queues and tooling lead times can move those dates and we will track them publicly. See section 9 of [`report.md`](report.md).

### Will there be an app? Is it required?

There will be a small optional iOS and Android app over BLE for history view, calibration check, and firmware updates. The app is added at DVT, not in the prototype. Shiun stands alone without it — readings, glance light, and morning summary are all on the device itself.

### Why CO₂ specifically — what about VOCs, PM2.5, radon?

CO₂ is the strongest correlate of "stuffy closed bedroom" and the one with the cleanest physiological signal at the relevant range. VOC sensors (MOX) drift heavily and are not a CO₂ substitute. PM2.5 matters for outdoor air ingress; radon is a separate device with its own time constants. Shiun is deliberately one credible sensor done well, not five compromised ones.

### Is the data sent to the cloud?

No. Shiun is local-first by design. The device logs to internal flash. The optional BLE app reads history directly from the device. There is no cloud account and no telemetry — the data lives on your nightstand and your phone.

### Can I see overnight history without the app?

Yes. The morning summary on the e-paper shows the overnight minimum, maximum, and average. The app gives you the full curve, but the device itself answers the question "was the air bad last night?" without anything else.

### What's the sensor lifetime?

The Sensirion SCD41 is specified for >10 years of operation with periodic baseline correction. Shiun's rolling-minimum baseline performs that correction continuously. Practically, the battery (~500–1000 full charge cycles) and the LiPo's calendar life will set the device's useful lifetime before the sensor does.

### Why 80 mm? Why a puck?

A nightstand puck has to be visible enough to read at arm's length, small enough not to dominate the table, and stable enough not to be knocked over. 80 mm across and 25 mm tall is the smallest size that lets the e-paper carry a glance-readable number and gives the SCD41 a clean intake path that isn't immediately next to your breath.

### I'm a developer — can I read the data myself?

Yes. The firmware is bare-metal C and is open in this repository ([`../firmware/`](../firmware/)). The BLE service exposes the live reading and the on-device history. A USB-C serial console is available for development. Shiun is a product for sleepers and a substrate for tinkerers.

### What happens at 2,500 ppm — does it scream at me?

No. The glance light turns red and (in daylight) the display shows it. There is no audible alarm by default. A piezo escalation is an opt-in feature for users who explicitly want a sunrise-style hard threshold — see [`../hardware/BOM.md`](../hardware/BOM.md), where the piezo is marked [OPT].

### Why STM32 / SCD41 specifically?

STM32L476 because STOP2 deep-sleep with the RTC running draws sub-microamp, the family is register-level documented, and supply is mature. SCD41 because it is real photoacoustic NDIR — credible readings, not a MOX VOC proxy — and its single-shot mode (~5 s active per sample) is what lets the power budget close. Substituting a MOX sensor would defeat the product thesis.

### Repshiunbility — can I replace the battery?

Yes, that is a DVT requirement. The 1200 mAh LiPo cell sits in the parametric PCB carrier in [`../enclosure/macros/pcb_carrier.FCMacro`](../enclosure/macros/pcb_carrier.FCMacro) and the production enclosure will use captive screws so a user can replace the cell at end of battery life without specialist tools.

### What if Sensirion supply tightens?

The SCD41 is the dominant BOM line and the only part with meaningful single-source risk. The firmware driver also supports the pin-compatible SCD40 as a fallback, so we have one short hop within the same vendor. Substituting a MOX VOC sensor is not equivalent and is not on the table — Shiun ships with real NDIR or it doesn't ship. The full risk section is in [`report.md`](report.md), section 11.
