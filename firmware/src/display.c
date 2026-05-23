/*
 * display.c — SSD1681 (200x200 e-paper) minimal driver.
 *
 * 3-wire SPI; D/C selects between command (low) and data (high) bytes.
 * The framebuffer is one bit per pixel, MSB-leftmost, row-major.
 *
 * The text-rendering path is intentionally a placeholder: only a 5×7
 * digit font for 0..9 lands here. Full font (labels "peak", "avg",
 * "now", "ppm") lands at DVT. Until then the layout routines stamp
 * digit bitmaps and leave label positions zeroed.
 */
#include "display.h"
#include "stm32l4.h"

#include <stdint.h>
#include <string.h>

#define EPD_W   200
#define EPD_H   200
#define EPD_BYTES (EPD_W * EPD_H / 8)

static uint8_t s_fb[EPD_BYTES];

/* 5x7 digit font, MSB-left within each row byte (5 valid bits + 3 pad).
 * Indexed by digit 0..9; 7 rows each. */
static const uint8_t k_font_digit[10][7] = {
    { 0x3E, 0x51, 0x49, 0x45, 0x3E, 0x00, 0x00 },   /* 0 */
    { 0x00, 0x42, 0x7F, 0x40, 0x00, 0x00, 0x00 },   /* 1 */
    { 0x42, 0x61, 0x51, 0x49, 0x46, 0x00, 0x00 },   /* 2 */
    { 0x21, 0x41, 0x45, 0x4B, 0x31, 0x00, 0x00 },   /* 3 */
    { 0x18, 0x14, 0x12, 0x7F, 0x10, 0x00, 0x00 },   /* 4 */
    { 0x27, 0x45, 0x45, 0x45, 0x39, 0x00, 0x00 },   /* 5 */
    { 0x3C, 0x4A, 0x49, 0x49, 0x30, 0x00, 0x00 },   /* 6 */
    { 0x01, 0x71, 0x09, 0x05, 0x03, 0x00, 0x00 },   /* 7 */
    { 0x36, 0x49, 0x49, 0x49, 0x36, 0x00, 0x00 },   /* 8 */
    { 0x06, 0x49, 0x49, 0x29, 0x1E, 0x00, 0x00 },   /* 9 */
};

/* SSD1681 control pins, per hardware/pinout.md:
 *   PA15 = EPD_CS_N (pin 30) — TODO(RM0351): verify against pinout map
 *   PB3  = EPD_DC   (pin 31)
 *   PA12 = EPD_RST_N(pin 28)
 *   PA11 = EPD_BUSY (pin 29)
 * NOTE: pin 31 is also routed for VEML INT in pinout; the schematic
 *       splits this — display DC lives on a different free GPIO. The
 *       firmware uses the macros below; bring this into agreement with
 *       the schematic at DVT.
 */
#define EPD_CS_PORT   GPIOA_BASE
#define EPD_CS_PIN    15
#define EPD_DC_PORT   GPIOB_BASE
#define EPD_DC_PIN    5     /* TODO(RM0351): reconcile with hardware/pinout.md */
#define EPD_RST_PORT  GPIOA_BASE
#define EPD_RST_PIN   12
#define EPD_BUSY_PORT GPIOA_BASE
#define EPD_BUSY_PIN  11

static void pin_set(uint32_t port, uint32_t pin, int high)
{
    GPIO_BSRR(port) = high ? (1U << pin) : (1U << (pin + 16));
}

static int pin_get(uint32_t port, uint32_t pin)
{
    return (GPIO_IDR(port) & (1U << pin)) ? 1 : 0;
}

static void spi_write_byte(uint8_t b)
{
    while ((SPI_SR(SPI3_BASE) & SPI_SR_TXE) == 0) { }
    *(volatile uint8_t *)&SPI_DR(SPI3_BASE) = b;
    while (SPI_SR(SPI3_BASE) & SPI_SR_BSY) { }
}

static void epd_cmd(uint8_t c)
{
    pin_set(EPD_DC_PORT, EPD_DC_PIN, 0);
    pin_set(EPD_CS_PORT, EPD_CS_PIN, 0);
    spi_write_byte(c);
    pin_set(EPD_CS_PORT, EPD_CS_PIN, 1);
}

static void epd_data(const uint8_t *p, uint32_t n)
{
    pin_set(EPD_DC_PORT, EPD_DC_PIN, 1);
    pin_set(EPD_CS_PORT, EPD_CS_PIN, 0);
    for (uint32_t i = 0; i < n; i++) {
        spi_write_byte(p[i]);
    }
    pin_set(EPD_CS_PORT, EPD_CS_PIN, 1);
}

static void epd_wait_idle(void)
{
    /* SSD1681 BUSY is high while the controller is busy. */
    while (pin_get(EPD_BUSY_PORT, EPD_BUSY_PIN)) { }
}

static void fb_clear(uint8_t value)
{
    memset(s_fb, value, EPD_BYTES);
}

static void fb_put_digit(int x, int y, uint8_t digit, int scale)
{
    if (digit > 9) return;
    for (int row = 0; row < 7; row++) {
        uint8_t bits = k_font_digit[digit][row];
        for (int col = 0; col < 5; col++) {
            if (bits & (0x80 >> col)) {
                for (int sy = 0; sy < scale; sy++) {
                    for (int sx = 0; sx < scale; sx++) {
                        int px = x + col * scale + sx;
                        int py = y + row * scale + sy;
                        if (px < 0 || px >= EPD_W) continue;
                        if (py < 0 || py >= EPD_H) continue;
                        int byte_idx = (py * EPD_W + px) / 8;
                        int bit_idx  = 7 - ((py * EPD_W + px) % 8);
                        /* Black ink = 0; white = 1. */
                        s_fb[byte_idx] &= (uint8_t)~(1U << bit_idx);
                    }
                }
            }
        }
    }
}

static void fb_put_uint16(int x, int y, uint16_t value, int scale)
{
    uint8_t digits[5];
    int n = 0;
    if (value == 0) {
        digits[n++] = 0;
    } else {
        while (value && n < 5) {
            digits[n++] = (uint8_t)(value % 10);
            value /= 10;
        }
    }
    /* Right-to-left placement. */
    int cursor = x + (n - 1) * 6 * scale;
    for (int i = 0; i < n; i++) {
        fb_put_digit(cursor, y, digits[i], scale);
        cursor -= 6 * scale;
    }
}

static void epd_push_fb(void)
{
    /* Command 0x24 = "write RAM (black/white)". Then dump framebuffer.
     * After that, 0x22 = "Display Update Control 2", 0x20 = "Master
     * Activation". (SSD1681 datasheet §8 command table.) */
    epd_cmd(0x24);
    epd_data(s_fb, EPD_BYTES);

    uint8_t upd = 0xF7;          /* full refresh, no display-lut load */
    epd_cmd(0x22);
    epd_data(&upd, 1);
    epd_cmd(0x20);
    epd_wait_idle();
}

void display_init(void)
{
    /* Clock SPI3 + configure SCK/MOSI pins. The actual SPI bring-up
     * lives in this same init — we don't expose a separate spi.c yet. */
    RCC_APB1ENR1 |= RCC_APB1ENR1_SPI3EN;

    /* PC10 = SPI3_SCK AF6, PC12 = SPI3_MOSI AF6. (Per pinout.md row 33/35,
     * which are PC10/PC12 on the LQFP-64 package.) */
    uint32_t moder = GPIO_MODER(GPIOC_BASE);
    moder &= ~((3U << (10*2)) | (3U << (12*2)));
    moder |=  ((GPIO_MODE_AF << (10*2)) | (GPIO_MODE_AF << (12*2)));
    GPIO_MODER(GPIOC_BASE) = moder;
    uint32_t afrh = GPIO_AFRH(GPIOC_BASE);
    afrh &= ~((0xFU << ((10-8)*4)) | (0xFU << ((12-8)*4)));
    afrh |=  ((6U   << ((10-8)*4)) | (6U   << ((12-8)*4)));
    GPIO_AFRH(GPIOC_BASE) = afrh;

    /* SPI3: master, SSI/SSM, baud at /16 (PCLK1 = 4 MHz → 250 kHz). */
    SPI_CR1(SPI3_BASE) = 0;
    SPI_CR1(SPI3_BASE) = SPI_CR1_MSTR | SPI_CR1_SSI | SPI_CR1_SSM
                       | (3U << 3);     /* BR[2:0] = 011 -> /16 */
    SPI_CR2(SPI3_BASE) = (7U << 8);     /* DS = 8-bit; TODO(RM0351): verify */
    SPI_CR1(SPI3_BASE) |= SPI_CR1_SPE;

    /* Control pins as outputs. */
    uint32_t modea = GPIO_MODER(GPIOA_BASE);
    modea &= ~((3U << (EPD_CS_PIN*2)) | (3U << (EPD_RST_PIN*2)));
    modea |=  ((GPIO_MODE_OUT << (EPD_CS_PIN*2))
            |  (GPIO_MODE_OUT << (EPD_RST_PIN*2)));
    GPIO_MODER(GPIOA_BASE) = modea;

    uint32_t modeb = GPIO_MODER(GPIOB_BASE);
    modeb &= ~(3U << (EPD_DC_PIN*2));
    modeb |=  (GPIO_MODE_OUT << (EPD_DC_PIN*2));
    GPIO_MODER(GPIOB_BASE) = modeb;

    /* Hardware reset pulse. */
    pin_set(EPD_RST_PORT, EPD_RST_PIN, 0);
    for (volatile int i = 0; i < 4000; i++) { __nop(); }
    pin_set(EPD_RST_PORT, EPD_RST_PIN, 1);
    for (volatile int i = 0; i < 4000; i++) { __nop(); }
    epd_wait_idle();

    /* SSD1681 init sequence — abridged. Full LUT load lands at DVT. */
    uint8_t driver_out[3] = { 0xC7, 0x00, 0x00 };
    epd_cmd(0x01); epd_data(driver_out, 3);
    uint8_t entry = 0x03;          /* X+, Y+, address-counter on X */
    epd_cmd(0x11); epd_data(&entry, 1);
    uint8_t border = 0x05;
    epd_cmd(0x3C); epd_data(&border, 1);
    epd_wait_idle();
}

void display_blank(void)
{
    fb_clear(0xFF);
    epd_push_fb();
}

void display_show_morning_summary(uint16_t peak_ppm,
                                  uint16_t avg_ppm,
                                  uint16_t current_ppm)
{
    fb_clear(0xFF);
    /* Three stacked rows. Labels are placeholders (zeroed). */
    fb_put_uint16(40,  20, peak_ppm,    3);
    fb_put_uint16(40,  90, avg_ppm,     3);
    fb_put_uint16(40, 160, current_ppm, 3);
    epd_push_fb();
}

void display_show_glance(uint16_t current_ppm)
{
    fb_clear(0xFF);
    fb_put_uint16(20, 60, current_ppm, 6);
    epd_push_fb();
}
