# Shiun firmware build
#
# `make`        — cross-compile bare-metal image (build/shiun.bin)
# `make flash`  — st-flash to 0x08000000
# `make test`   — build + run host-side unit tests
# `make clean`  — remove build/

CROSS    ?= arm-none-eabi-
CC       := $(CROSS)gcc
OBJCOPY  := $(CROSS)objcopy
SIZE     := $(CROSS)size

BUILD    := build
TARGET   := $(BUILD)/shiun

SRC_DIR  := src
LD_SCRIPT := linker/stm32l476.ld

SRCS := \
    $(SRC_DIR)/startup.c \
    $(SRC_DIR)/system.c \
    $(SRC_DIR)/power.c \
    $(SRC_DIR)/rtc.c \
    $(SRC_DIR)/exti.c \
    $(SRC_DIR)/i2c.c \
    $(SRC_DIR)/scd41.c \
    $(SRC_DIR)/veml7700.c \
    $(SRC_DIR)/display.c \
    $(SRC_DIR)/calibration.c \
    $(SRC_DIR)/adaptive_sampling.c \
    $(SRC_DIR)/scheduler.c \
    $(SRC_DIR)/main.c

OBJS := $(patsubst $(SRC_DIR)/%.c,$(BUILD)/%.o,$(SRCS))

CPUFLAGS := -mcpu=cortex-m4 -mthumb -mfloat-abi=hard -mfpu=fpv4-sp-d16
CFLAGS   := $(CPUFLAGS) -Os -ffunction-sections -fdata-sections \
            -Wall -Wextra -Wpedantic -std=c99 -nostartfiles \
            -I$(SRC_DIR)
LDFLAGS  := $(CPUFLAGS) -T$(LD_SCRIPT) -Wl,--gc-sections -nostartfiles \
            -Wl,-Map,$(TARGET).map

.PHONY: all flash clean test

all: $(TARGET).bin

$(BUILD):
	@mkdir -p $(BUILD)

$(BUILD)/%.o: $(SRC_DIR)/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(TARGET).elf: $(OBJS) $(LD_SCRIPT)
	$(CC) $(LDFLAGS) $(OBJS) -o $@
	$(SIZE) $@

$(TARGET).bin: $(TARGET).elf
	$(OBJCOPY) -O binary $< $@

flash: $(TARGET).bin
	st-flash write $(TARGET).bin 0x8000000

# ---------------------------------------------------------------------------
# Host tests. Compile calibration + adaptive_sampling + test files with the
# host gcc, SHIUN_HOST_TEST defined so headers swap MMIO touches for stubs.
# ---------------------------------------------------------------------------

HOST_CC      ?= gcc
HOST_CFLAGS  := -Wall -Wextra -Wpedantic -std=c99 -DSHIUN_HOST_TEST \
                -Isrc -I../tests
HOST_SRCS    := src/calibration.c src/adaptive_sampling.c \
                ../tests/test_runner.c \
                ../tests/test_calibration.c \
                ../tests/test_adaptive_sampling.c

test: | $(BUILD)
	$(HOST_CC) $(HOST_CFLAGS) $(HOST_SRCS) -o $(BUILD)/shiun_tests
	./$(BUILD)/shiun_tests

clean:
	rm -rf $(BUILD)
