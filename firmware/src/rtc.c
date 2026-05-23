/*
 * rtc.c — LSE-driven RTC + Alarm A wake.
 *
 * The RTC is configured for a 1 Hz tick: asynchronous prescaler 127,
 * synchronous prescaler 255 (RM0351 §38.4 — (127+1)*(255+1) = 32768).
 *
 * All RTC writes must follow the BKP-protected sequence:
 *   RTC_WPR = 0xCA; RTC_WPR = 0x53;  then writes;  RTC_WPR = 0xFF;
 * (RM0351 §38.7.20). We wrap that in rtc_unlock/rtc_lock.
 */
#include "rtc.h"
#include "stm32l4.h"

#include <stdint.h>

static uint32_t s_boot_epoch_s;     /* RTC seconds at boot, ref for "since boot". */

static void rtc_unlock(void)
{
    RTC_WPR = 0xCAU;
    RTC_WPR = 0x53U;
}

static void rtc_lock(void)
{
    RTC_WPR = 0xFFU;
}

/* Convert RTC_TR (BCD) into a flat seconds-since-midnight count.
 * RM0351 §38.7.1 — TR layout: HT[1:0] HU[3:0] : MNT[2:0] MNU[3:0] : ST[2:0] SU[3:0]. */
static uint32_t rtc_tr_to_seconds(uint32_t tr)
{
    uint32_t h  = ((tr >> 20) & 0x3U) * 10U + ((tr >> 16) & 0xFU);
    uint32_t m  = ((tr >> 12) & 0x7U) * 10U + ((tr >>  8) & 0xFU);
    uint32_t s  = ((tr >>  4) & 0x7U) * 10U + ((tr >>  0) & 0xFU);
    return h * 3600U + m * 60U + s;
}

void rtc_init(void)
{
    rtc_unlock();

    /* Enter INIT mode so prescalers can be written. */
    RTC_ISR |= RTC_ISR_INIT;
    while ((RTC_ISR & RTC_ISR_INITF) == 0) { }

    /* 32768 Hz / (127+1) / (255+1) = 1 Hz. */
    RTC_PRER = (127U << 16) | 255U;

    /* TR/DR start at 00:00:00 / 2000-01-01. We don't care about wall
     * time — only deltas — so leave them as the reset value. */
    RTC_ISR &= ~RTC_ISR_INIT;
    while ((RTC_ISR & RTC_ISR_RSF) == 0) {
        /* Shadow registers need to resync after INIT clears. */
    }

    rtc_lock();

    s_boot_epoch_s = rtc_tr_to_seconds(RTC_TR);
}

void rtc_set_alarm_in_seconds(uint32_t s)
{
    /* Compute target time-of-day. Roll over a 24-hour day; for longer
     * alarms we'd need to also program the date masks. Shiun never sleeps
     * 24 h, so the day mask is left as "match-any". */
    uint32_t now = rtc_tr_to_seconds(RTC_TR);
    uint32_t t   = (now + s) % (24U * 3600U);
    uint32_t h   = t / 3600U;
    uint32_t m   = (t / 60U) % 60U;
    uint32_t sec = t % 60U;

    uint32_t alrmar =
        /* MSK4 set — ignore date so the alarm fires daily. */
        (1U << 31) |
        ((h / 10U) << 20) | ((h % 10U) << 16) |
        ((m / 10U) << 12) | ((m % 10U) <<  8) |
        ((sec / 10U) << 4) | (sec % 10U);

    rtc_unlock();
    RTC_CR &= ~RTC_CR_ALRAE;
    while ((RTC_ISR & RTC_ISR_ALRAWF) == 0) { }
    RTC_ALRMAR = alrmar;
    RTC_CR |= RTC_CR_ALRAE | RTC_CR_ALRAIE;
    rtc_lock();
}

uint32_t rtc_get_seconds_since_boot(void)
{
    /* Naive: doesn't account for day rollover. Shiun's longest interval
     * is < 10 min so this is fine for scheduler bookkeeping. */
    uint32_t now = rtc_tr_to_seconds(RTC_TR);
    if (now >= s_boot_epoch_s) {
        return now - s_boot_epoch_s;
    }
    return (24U * 3600U) - s_boot_epoch_s + now;
}

void rtc_clear_alarm_flag(void)
{
    rtc_unlock();
    RTC_ISR &= ~RTC_ISR_ALRAF;
    rtc_lock();
}
