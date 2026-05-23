# Shiun firmware

Bare-metal STM32L476RGT6 firmware for the Shiun bedside CO2 monitor.

## Toolchain

- `arm-none-eabi-gcc` (any recent build with FPU + Cortex-M4 support)
- `arm-none-eabi-binutils` (objcopy, size)
- `st-flash` from stlink-tools (for `make flash`)
- host `gcc` (for `make test`)

No vendor HAL, no CMSIS. Register access is via a hand-written
`stm32l4.h` MMIO header that only covers the bits we actually touch.

## Build

```
cd firmware
make            # builds build/shiun.elf and build/shiun.bin
make flash      # st-flash write build/shiun.bin 0x8000000
make clean
```

## Host-side unit tests

The `calibration` and `adaptive_sampling` modules build clean on the
host with `-DSHIUN_HOST_TEST`. The MMIO headers and power-path drivers
are excluded; everything in those two modules is integer math.

```
cd firmware
make test
```

## Module map

| File | Role |
|------|------|
| `src/stm32l4.h` | Minimal MMIO header — only bits we touch. |
| `src/startup.c` | Vector table, Reset_Handler, .data/.bss init. |
| `src/system.c` | Clock tree: MSI 4 MHz, LSE, VOS Range 2. |
| `src/power.c` | STOP2 entry, wake-cause arbitration. |
| `src/rtc.c` | LSE-driven RTC + Alarm A wake. |
| `src/exti.c` | EXTI line setup for wake sources. |
| `src/i2c.c` | I2C1 master, blocking, 100 kHz. |
| `src/scd41.c` | SCD41 single-shot + CRC-8 decode. |
| `src/veml7700.c` | VEML7700 ALS, interrupt-on-threshold. |
| `src/display.c` | SSD1681 e-paper minimal driver + framebuffer. |
| `src/calibration.c` | Rolling-minimum baseline (7-day window). |
| `src/adaptive_sampling.c` | Slope-tier adaptive sampling. |
| `src/scheduler.c` | Wake loop, sensor read, sleep dispatch. |
| `src/main.c` | Boot + scheduler entry. |

## Known unfinished / TODO

- Font tables in `display.c` are placeholders (digits 0-9 only, no
  letters). Full text rendering lands at DVT.
- Touch driver (TSC) not implemented; placeholder pin reservation only.
- Several register-bit positions are marked `TODO(RM0351): verify`
  for a careful pass against the reference manual on real silicon.
