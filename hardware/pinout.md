# STM32L476RGT6 — pin assignment

This is the contract between the KiCad schematic and the firmware. If a
pin moves in the schematic, update this file in the **same commit** as
the schematic, and the firmware will follow.

LQFP-64, package top view, pin 1 marker top-left.

## Power and reset

| Pin | Name | Net | Notes |
|----:|------|-----|-------|
| 1   | VBAT | VBAT_3V0 | Tied to VDD; no separate coin cell. |
| 5   | NRST | NRST_BTN | 100 nF + 10 kΩ pull-up, SWD reset header. |
| 6   | VDDA / VREF+ | V_ANA | 100 nF + ferrite from VDD. |
| 12,19,32,48 | VDD | V_3V0 | 100 nF each pin. |
| 11,18,31,47,63 | VSS | GND | Star-ground at the buck. |
| 64  | VLCD | NC | Unused — we run e-paper, not segment LCD. |

## Sensor I²C (bus 1)

| Pin | AF | Signal | Net | Goes to |
|----:|----|--------|-----|---------|
| 42  | AF4 | I2C1_SCL | I2C1_SCL | SCD41 SCL, VEML7700 SCL |
| 43  | AF4 | I2C1_SDA | I2C1_SDA | SCD41 SDA, VEML7700 SDA |

4.7 kΩ pull-ups to V_3V0 on both lines, populated **once** on the bus.

## Sensor power gating

| Pin | Dir | Signal | Net | Notes |
|----:|----|--------|-----|-------|
| 26 | OUT | SCD41_EN | SCD41_ON_N | Drives the TPS22916 load switch ON pin. Active high. |

## Ambient light interrupt

| Pin | AF | Signal | Net | Notes |
|----:|----|--------|-----|-------|
| 27 | EXTI3 | VEML_INT | VEML_INT_N | Open-drain from VEML7700, 10 kΩ pull-up. Configured as EXTI line 3 with falling-edge trigger. **Must be on a port group whose EXTI is wake-from-STOP2 capable** (Port A–D on STM32L4). |

## Display (SPI3, 3-wire e-paper)

| Pin | AF | Signal | Net | Goes to |
|----:|----|--------|-----|-------|
| 33 | AF6 | SPI3_SCK | EPD_SCK | SSD1681 CLK |
| 35 | AF6 | SPI3_MOSI | EPD_MOSI | SSD1681 DIN |
| 30 | OUT | EPD_CS_N | EPD_CS_N | SSD1681 /CS |
| 31 | OUT | EPD_DC | EPD_DC | data/command select |
| 28 | OUT | EPD_RST_N | EPD_RST_N | hardware reset |
| 29 | IN  | EPD_BUSY | EPD_BUSY | driver-busy, pulled by display |

## RGB indicator (PWM, TIM2)

| Pin | AF | Signal | Net |
|----:|----|--------|-----|
| 15 | AF1 | TIM2_CH1 → LED_R | LED_R |
| 16 | AF1 | TIM2_CH2 → LED_G | LED_G |
| 17 | AF1 | TIM2_CH3 → LED_B | LED_B |

Common-anode wiring; the PWM duty cycle drives the cathode side through a
220 Ω resistor per channel.

## Charger status + USB-C detect

| Pin | Dir | Signal | Net |
|----:|----|--------|-----|
| 20 | IN  | CHG_STAT | CHG_STAT_N | MCP73831 STAT, open-drain. |
| 21 | IN  | USB_VBUS_SENSE | VBUS_DIV | 1 MΩ / 1 MΩ divider from VBUS. |

## User input (cap-touch)

| Pin | AF | Signal | Net | Notes |
|----:|----|--------|-----|-------|
| 24 | TSC_G3_IO1 | TOUCH | TOUCH_PAD | Touch-sense controller channel. Pad lives on the top shell, behind the e-paper area. |

## Debug

| Pin | AF | Signal | Net |
|----:|----|--------|-----|
| 46 | SWDIO | SWDIO | SWD_IO |
| 49 | SWCLK | SWCLK | SWD_CLK |
| 51 | USART2_TX | UART_TX | exposed on 4-pin debug header |
| 52 | USART2_RX | UART_RX | exposed on 4-pin debug header |

## Reserved for post-EVT BLE module

| Pin | Notes |
|----:|-------|
| 23, 25 | UART4 TX/RX, broken out to a 6-pin header for the nRF52840 module that lands at DVT. |
| 22 | BLE_RESET_N — drives the module reset line. |

## Crystal

| Pin | Signal | Notes |
|----:|--------|-------|
| 3   | OSC32_IN | LSE (32.768 kHz) — 12.5 pF load caps. |
| 4   | OSC32_OUT | LSE other terminal. |

HSE is **not** populated in EVT; the L4 runs on its MSI for everything we
do, which saves the crystal and current.

## Free pins (intentionally left unrouted)

Pins 7–10, 13–14, 36–41, 44–45, 50, 53–62 are reserved for DVT additions
(extra status LED behind the light pipe, second cap-touch zone, audio
piezo driver). Do not assign in EVT.
