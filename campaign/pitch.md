# Shiun

A CO₂ monitor for the room where CO₂ actually matters.

You wake up dull. Your head is heavy before your feet hit the floor. You blame the pillow, the wine, the weather. The likely cause is none of those: a closed bedroom with two adult lungs in it climbs past 2,000 ppm CO₂ by sunrise, and above 1,400 ppm the literature says your brain notices. The cause is invisible because nothing in the room is measuring it honestly.

There are CO₂ monitors on the market. Good ones, even. Aranet4 has set the standard for years. Airthings and Awair sell ecosystems. They are all designed for the same room: a classroom, an office, a meeting space — somewhere with daylight, fresh-air swaps, and a person who wants the number front and center. None of them were designed for a nightstand.

That mismatch shows up in three specific places. They glow at night, because the office assumption is that a screen is always welcome. They drift out of calibration over months, because the office assumption is that the device occasionally sees outdoor air to re-zero, and a bedside monitor never does. And they sample at a single fixed cadence, because the office assumption is that the air changes slowly and predictably — which is not what a sealed bedroom does between 11 p.m. and 7 a.m.

A bedroom is a different room. It is dark for a third of the day. It is sealed for the entire stretch when the reading matters most. And it has someone in it whose sleep is the whole point. A monitor that ignores those three facts is a monitor designed for someone else.

Shiun is built around them.

**Dark by default.** An ambient-light sensor inside Shiun knows when the room is dark. When it is, the e-paper display blanks fully off — measured at 0 lux on the bench, not "dimmed" — and Shiun keeps sensing silently. In daylight the display comes back: the current reading and a green/amber/red glance light.

**Calibrates correctly for a device that never moves.** Shiun anchors its zero to the rolling minimum CO₂ over a 7-day window. Bedrooms reliably hit their lowest reading shortly after morning ventilation. That minimum is a far better fixed point than any assumption about outdoor air, and Shiun stays honest week after week without ever leaving the nightstand.

**Adaptive sampling.** Shiun watches the slope of CO₂ in real time. Stable air, long sleeps — every 10 minutes. Rising fast — every 30 seconds. The user gets responsiveness exactly when something is happening, and gets battery life everywhere else.

**Months per USB-C charge.** STOP2 deep-sleep on an STM32L476, single-digit µA idle, no vendor HAL in the power path. The whole budget closes by more than 1000× against a naive always-on baseline. A 1200 mAh LiPo cell powers Shiun through multiple months between charges.

The sensor is a Sensirion SCD41 — real photoacoustic NDIR, not a VOC proxy. The display is a 1.54" e-paper that holds the morning summary with zero quiescent draw. The puck is 80 mm across and 25 mm tall.

## Why now

The functional prototype works on the bench today. All three differentiating behaviors are validated. The power budget closes. The thesis holds.

What the prototype is not: injection-moulded, certified, paired with an app, or made in quantity.

## The ask

Backing Shiun funds the four things a working prototype cannot do for itself: finished industrial design, CE/FCC certification, an optional BLE companion app, and a pilot production run to fulfill backer rewards. The campaign is the bridge from a working board on a bench to a finished product on a nightstand.

If you want the full engineering story — measurements, BOM, risks, roadmap — read the project report at [`report.md`](report.md).
