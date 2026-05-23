/*
 * exti.c — minimal EXTI helpers.
 *
 * STM32L4 EXTI lines 0..15 are GPIO-mapped through SYSCFG_EXTICRx
 * (RM0351 §9.2.3 / §13.5). Each EXTICRx holds four 4-bit fields that
 * select the source port for lines 4*x .. 4*x+3.
 */
#include "exti.h"
#include "stm32l4.h"

void exti_configure_falling(uint32_t line, uint32_t port)
{
    /* Route the line to the chosen port via SYSCFG_EXTICRx. */
    volatile uint32_t *exticr;
    switch (line >> 2) {
        case 0:  exticr = &SYSCFG_EXTICR1; break;
        case 1:  exticr = &SYSCFG_EXTICR2; break;
        case 2:  exticr = &SYSCFG_EXTICR3; break;
        case 3:  exticr = &SYSCFG_EXTICR4; break;
        default: return;
    }
    uint32_t shift = (line & 0x3U) * 4U;
    uint32_t v = *exticr;
    v &= ~(0xFU << shift);
    v |=  ((port & 0xFU) << shift);
    *exticr = v;

    /* Falling-edge only (VEML7700 INT is active-low, open-drain). */
    EXTI_FTSR1 |=  (1U << line);
    EXTI_RTSR1 &= ~(1U << line);

    /* Unmask so the line wakes us from STOP2. */
    EXTI_IMR1 |= (1U << line);
}

int exti_pending(uint32_t line)
{
    return (EXTI_PR1 & (1U << line)) ? 1 : 0;
}

void exti_clear(uint32_t line)
{
    /* PR bits are write-1-to-clear. */
    EXTI_PR1 = (1U << line);
}
