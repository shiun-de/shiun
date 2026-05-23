/*
 * power.c — sleep state machine.
 *
 * STOP2 is the deep-sleep target (RM0351 §5.4.1). Quiescent ~ 1.4 µA
 * with SRAM2 retention, RTC running, and EXTI wake armed. Wake-up
 * sources: any unmasked EXTI line (line 18 is the RTC alarm internal
 * connect), and EXTI3 from the VEML7700 INT.
 *
 * On STOP2 exit the device returns to MSI 4 MHz (RM0351 §6.2.7), which
 * matches our run-mode default — no PLL relock needed.
 */
#include "power.h"
#include "rtc.h"
#include "stm32l4.h"

static power_wake_cause_t s_last_wake = POWER_WAKE_RESET;

void power_init(void)
{
    /* PWR clock and DBP were enabled in system_init(); nothing else
     * required here pre-sleep. Keep this function so callers don't
     * have to know that. */
}

void power_enter_stop2(uint32_t wake_seconds, uint32_t wake_exti_mask)
{
    /* 1. Arm the RTC alarm for the requested duration. Even if the
     *    caller passes 0 we still program a minimum 1 s alarm — STOP2
     *    without an alarm + a stuck EXTI source would brick the box. */
    if (wake_seconds == 0) {
        wake_seconds = 1;
    }
    rtc_set_alarm_in_seconds(wake_seconds);

    /* 2. Unmask requested EXTI lines + the RTC alarm line.
     *    RM0351 Table 47 — EXTI line 18 is the internal RTC alarm
     *    wakeup. We always want it for STOP2. */
    EXTI_IMR1 |= wake_exti_mask | (1U << 18);

    /* 3. Set LPMS to STOP2 and clear stale wakeup flags. */
    uint32_t cr1 = PWR_CR1;
    cr1 &= ~PWR_CR1_LPMS_MASK;
    cr1 |=  PWR_CR1_LPMS_STOP2;
    PWR_CR1 = cr1;
    PWR_SCR = 0xFFFFFFFFU;          /* clear all PWR wakeup flags */

    /* 4. Cortex-M4 SCR.SLEEPDEEP — the core respects this on WFI. */
    SCB_SCR |= SCB_SCR_SLEEPDEEP;

    __dsb();
    __isb();
    __wfi();
    /* --- execution resumes here on wake --- */

    /* 5. Disambiguate wake cause. EXTI pending bits are write-1-to-clear. */
    uint32_t pr = EXTI_PR1;
    if (pr & (1U << 18)) {
        s_last_wake = POWER_WAKE_RTC_ALARM;
    } else if (pr & (1U << 3)) {
        s_last_wake = POWER_WAKE_EXTI_LIGHT;
    } else if (pr & (1U << 4)) {
        s_last_wake = POWER_WAKE_EXTI_TOUCH;
    } else {
        s_last_wake = POWER_WAKE_UNKNOWN;
    }
    EXTI_PR1 = pr;                   /* clear */

    rtc_clear_alarm_flag();
    SCB_SCR &= ~SCB_SCR_SLEEPDEEP;
}

power_wake_cause_t power_last_wake_cause(void)
{
    return s_last_wake;
}
