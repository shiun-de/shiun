/*
 * system.c — clock + voltage scaling for Shiun.
 *
 * Strategy: leave SYSCLK on the MSI at the reset default of 4 MHz. STOP2
 * wake restores MSI at 4 MHz by hardware (RM0351 §6.2.7), so by staying
 * here we skip a PLL relock on every wake. Battery > MHz.
 */
#include "system.h"
#include "stm32l4.h"

void system_init(void)
{
    /* Enable PWR clock so we can touch PWR_CR1 (VOS + DBP + LPMS).
     * RM0351 §6.4.16 — RCC_APB1ENR1 bit 28. */
    RCC_APB1ENR1 |= RCC_APB1ENR1_PWREN;
    (void)RCC_APB1ENR1;

    /* Voltage scaling Range 2 — required if SYSCLK <= 26 MHz.
     * RM0351 §5.1.7. Range 2 is the low-power choice for our 4 MHz MSI. */
    uint32_t cr1 = PWR_CR1;
    cr1 &= ~PWR_CR1_VOS_MASK;
    cr1 |=  PWR_CR1_VOS_R2;
    PWR_CR1 = cr1;

    /* Unlock the backup domain so we can configure LSE + RTC. */
    PWR_CR1 |= PWR_CR1_DBP;

    /* Enable LSE (32.768 kHz crystal on PC14/PC15). RM0351 §6.4.29. */
    if ((RCC_BDCR & RCC_BDCR_LSEON) == 0) {
        RCC_BDCR |= RCC_BDCR_LSEON;
        /* Spin until ready. LSE start-up is up to ~2 s on a cold board,
         * but at this point we're still in run-mode budget. */
        while ((RCC_BDCR & RCC_BDCR_LSERDY) == 0) { }
    }

    /* Select LSE as RTC source if not already. The RTCSEL field can only
     * be written when the backup domain is reset, per RM0351 §6.4.29.
     * If it's already LSE (warm-boot from STANDBY for instance), leave it. */
    uint32_t bdcr = RCC_BDCR;
    if ((bdcr & (3U << 8)) != RCC_BDCR_RTCSEL_LSE) {
        RCC_BDCR |= RCC_BDCR_BDRST;
        RCC_BDCR &= ~RCC_BDCR_BDRST;
        bdcr = RCC_BDCR;
        bdcr |= RCC_BDCR_LSEON;
        while ((RCC_BDCR & RCC_BDCR_LSERDY) == 0) { }
        bdcr &= ~(3U << 8);
        bdcr |= RCC_BDCR_RTCSEL_LSE;
        RCC_BDCR = bdcr;
    }
    RCC_BDCR |= RCC_BDCR_RTCEN;

    /* Enable GPIOA..D clocks so the peripheral drivers can configure
     * their pins later without each module re-asserting these bits. */
    RCC_AHB2ENR |= RCC_AHB2ENR_GPIOAEN | RCC_AHB2ENR_GPIOBEN
                 | RCC_AHB2ENR_GPIOCEN | RCC_AHB2ENR_GPIODEN;
    (void)RCC_AHB2ENR;

    /* SYSCFG for EXTI port mapping. */
    RCC_APB2ENR |= RCC_APB2ENR_SYSCFGEN;

    /* RTC APB clock — needed before any RTC_* access from the CPU side.
     * RM0351 §6.4.19 / §38.7. */
    RCC_APB1ENR1 |= RCC_APB1ENR1_RTCAPBEN;
}
