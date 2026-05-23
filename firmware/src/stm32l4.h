/*
 * stm32l4.h — minimal MMIO definitions for STM32L476RGT6.
 *
 * Only the registers and bits the Shiun firmware actually touches.
 * Source: STM32L4 reference manual RM0351, datasheet DS10198.
 *
 * Under SHIUN_HOST_TEST this header collapses to nothing; the modules
 * that build on the host (calibration, adaptive_sampling) include it
 * indirectly only for typedefs.
 */
#ifndef SHIUN_STM32L4_H
#define SHIUN_STM32L4_H

#include <stdint.h>

#ifndef SHIUN_HOST_TEST

#define MMIO32(addr)   (*(volatile uint32_t *)(addr))
#define MMIO16(addr)   (*(volatile uint16_t *)(addr))
#define MMIO8(addr)    (*(volatile uint8_t *)(addr))

/* ---- Base addresses (RM0351 §2.2) ---------------------------------- */
#define PERIPH_BASE    0x40000000UL
#define APB1_BASE      (PERIPH_BASE + 0x00000000UL)
#define APB2_BASE      (PERIPH_BASE + 0x00010000UL)
#define AHB1_BASE      (PERIPH_BASE + 0x00020000UL)
#define AHB2_BASE      (PERIPH_BASE + 0x08000000UL)

/* ---- RCC (AHB1, offset 0x1000) ------------------------------------- */
#define RCC_BASE       (AHB1_BASE + 0x1000UL)
#define RCC_CR         MMIO32(RCC_BASE + 0x00)
#define RCC_ICSCR      MMIO32(RCC_BASE + 0x04)
#define RCC_CFGR       MMIO32(RCC_BASE + 0x08)
#define RCC_AHB2ENR    MMIO32(RCC_BASE + 0x4C)
#define RCC_APB1ENR1   MMIO32(RCC_BASE + 0x58)
#define RCC_APB1ENR2   MMIO32(RCC_BASE + 0x5C)
#define RCC_APB2ENR    MMIO32(RCC_BASE + 0x60)
#define RCC_BDCR       MMIO32(RCC_BASE + 0x90)
#define RCC_CCIPR      MMIO32(RCC_BASE + 0x88)

#define RCC_CR_MSION         (1U << 0)
#define RCC_CR_MSIRDY        (1U << 1)
#define RCC_BDCR_LSEON       (1U << 0)
#define RCC_BDCR_LSERDY      (1U << 1)
#define RCC_BDCR_RTCSEL_LSE  (1U << 8)         /* RTCSEL[1:0] = 01 */
#define RCC_BDCR_RTCEN       (1U << 15)
#define RCC_BDCR_BDRST       (1U << 16)

#define RCC_APB1ENR1_PWREN   (1U << 28)
#define RCC_APB1ENR1_RTCAPBEN (1U << 10)       /* TODO(RM0351): verify */
#define RCC_APB1ENR1_I2C1EN  (1U << 21)
#define RCC_APB1ENR1_USART2EN (1U << 17)
#define RCC_APB1ENR1_SPI3EN  (1U << 15)
#define RCC_APB1ENR1_TIM2EN  (1U << 0)
#define RCC_APB2ENR_SYSCFGEN (1U << 0)
#define RCC_APB2ENR_TSCEN    (1U << 16)        /* TODO(RM0351): verify */

#define RCC_AHB2ENR_GPIOAEN  (1U << 0)
#define RCC_AHB2ENR_GPIOBEN  (1U << 1)
#define RCC_AHB2ENR_GPIOCEN  (1U << 2)
#define RCC_AHB2ENR_GPIODEN  (1U << 3)

/* ---- PWR (APB1, offset 0x7000) ------------------------------------- */
#define PWR_BASE       (APB1_BASE + 0x7000UL)
#define PWR_CR1        MMIO32(PWR_BASE + 0x00)
#define PWR_CR2        MMIO32(PWR_BASE + 0x04)
#define PWR_CR3        MMIO32(PWR_BASE + 0x08)
#define PWR_CR4        MMIO32(PWR_BASE + 0x0C)
#define PWR_SR1        MMIO32(PWR_BASE + 0x10)
#define PWR_SCR        MMIO32(PWR_BASE + 0x18)

#define PWR_CR1_DBP       (1U << 8)            /* unlock backup domain */
#define PWR_CR1_VOS_MASK  (3U << 9)
#define PWR_CR1_VOS_R1    (1U << 9)
#define PWR_CR1_VOS_R2    (2U << 9)
#define PWR_CR1_LPMS_MASK (7U << 0)
#define PWR_CR1_LPMS_STOP2 (2U << 0)           /* RM0351 §5.4.1 */
#define PWR_CR1_LPMS_STANDBY (3U << 0)

/* ---- SCB / SysTick (System Control Block) -------------------------- */
#define SCB_BASE       0xE000ED00UL
#define SCB_SCR        MMIO32(0xE000ED10UL)
#define SCB_SCR_SLEEPDEEP (1U << 2)

/* ---- NVIC ---------------------------------------------------------- */
#define NVIC_ISER0     MMIO32(0xE000E100UL)
#define NVIC_ISER1     MMIO32(0xE000E104UL)
#define NVIC_ICPR0     MMIO32(0xE000E280UL)
#define NVIC_ICPR1     MMIO32(0xE000E284UL)

/* ---- RTC (APB1, offset 0x2800) ------------------------------------- */
#define RTC_BASE       (APB1_BASE + 0x2800UL)
#define RTC_TR         MMIO32(RTC_BASE + 0x00)
#define RTC_DR         MMIO32(RTC_BASE + 0x04)
#define RTC_CR         MMIO32(RTC_BASE + 0x08)
#define RTC_ISR        MMIO32(RTC_BASE + 0x0C)
#define RTC_PRER       MMIO32(RTC_BASE + 0x10)
#define RTC_WUTR       MMIO32(RTC_BASE + 0x14)
#define RTC_ALRMAR     MMIO32(RTC_BASE + 0x1C)
#define RTC_WPR        MMIO32(RTC_BASE + 0x24)
#define RTC_SSR        MMIO32(RTC_BASE + 0x28)
#define RTC_TSTR       MMIO32(RTC_BASE + 0x30)

#define RTC_ISR_INIT    (1U << 7)
#define RTC_ISR_INITF   (1U << 6)
#define RTC_ISR_RSF     (1U << 5)
#define RTC_ISR_ALRAF   (1U << 8)
#define RTC_ISR_ALRAWF  (1U << 0)
#define RTC_CR_ALRAE    (1U << 8)
#define RTC_CR_ALRAIE   (1U << 12)

/* ---- EXTI (APB2, offset 0x0400) ------------------------------------ */
#define EXTI_BASE      (APB2_BASE + 0x0400UL)
#define EXTI_IMR1      MMIO32(EXTI_BASE + 0x00)
#define EXTI_EMR1      MMIO32(EXTI_BASE + 0x04)
#define EXTI_RTSR1     MMIO32(EXTI_BASE + 0x08)
#define EXTI_FTSR1     MMIO32(EXTI_BASE + 0x0C)
#define EXTI_SWIER1    MMIO32(EXTI_BASE + 0x10)
#define EXTI_PR1       MMIO32(EXTI_BASE + 0x14)

#define SYSCFG_BASE    (APB2_BASE + 0x0000UL)
#define SYSCFG_EXTICR1 MMIO32(SYSCFG_BASE + 0x08)
#define SYSCFG_EXTICR2 MMIO32(SYSCFG_BASE + 0x0C)
#define SYSCFG_EXTICR3 MMIO32(SYSCFG_BASE + 0x10)
#define SYSCFG_EXTICR4 MMIO32(SYSCFG_BASE + 0x14)

/* ---- GPIO ports (AHB2) --------------------------------------------- */
#define GPIOA_BASE     (AHB2_BASE + 0x0000UL)
#define GPIOB_BASE     (AHB2_BASE + 0x0400UL)
#define GPIOC_BASE     (AHB2_BASE + 0x0800UL)
#define GPIOD_BASE     (AHB2_BASE + 0x0C00UL)

#define GPIO_MODER(base)   MMIO32((base) + 0x00)
#define GPIO_OTYPER(base)  MMIO32((base) + 0x04)
#define GPIO_OSPEEDR(base) MMIO32((base) + 0x08)
#define GPIO_PUPDR(base)   MMIO32((base) + 0x0C)
#define GPIO_IDR(base)     MMIO32((base) + 0x10)
#define GPIO_ODR(base)     MMIO32((base) + 0x14)
#define GPIO_BSRR(base)    MMIO32((base) + 0x18)
#define GPIO_AFRL(base)    MMIO32((base) + 0x20)
#define GPIO_AFRH(base)    MMIO32((base) + 0x24)

#define GPIO_MODE_IN   0U
#define GPIO_MODE_OUT  1U
#define GPIO_MODE_AF   2U
#define GPIO_MODE_AN   3U

/* ---- I2C1 (APB1, offset 0x5400) ------------------------------------ */
#define I2C1_BASE      (APB1_BASE + 0x5400UL)
#define I2C_CR1(base)  MMIO32((base) + 0x00)
#define I2C_CR2(base)  MMIO32((base) + 0x04)
#define I2C_TIMINGR(base) MMIO32((base) + 0x10)
#define I2C_ISR(base)  MMIO32((base) + 0x18)
#define I2C_ICR(base)  MMIO32((base) + 0x1C)
#define I2C_RXDR(base) MMIO32((base) + 0x24)
#define I2C_TXDR(base) MMIO32((base) + 0x28)

#define I2C_CR1_PE       (1U << 0)
#define I2C_CR2_START    (1U << 13)
#define I2C_CR2_STOP     (1U << 14)
#define I2C_CR2_RD_WRN   (1U << 10)
#define I2C_CR2_AUTOEND  (1U << 25)
#define I2C_ISR_TXIS     (1U << 1)
#define I2C_ISR_RXNE     (1U << 2)
#define I2C_ISR_TC       (1U << 6)
#define I2C_ISR_NACKF    (1U << 4)
#define I2C_ISR_STOPF    (1U << 5)
#define I2C_ISR_BUSY     (1U << 15)
#define I2C_ICR_NACKCF   (1U << 4)
#define I2C_ICR_STOPCF   (1U << 5)

/* ---- SPI3 (APB1, offset 0x3C00) ------------------------------------ */
#define SPI3_BASE      (APB1_BASE + 0x3C00UL)
#define SPI_CR1(base)  MMIO32((base) + 0x00)
#define SPI_CR2(base)  MMIO32((base) + 0x04)
#define SPI_SR(base)   MMIO32((base) + 0x08)
#define SPI_DR(base)   MMIO32((base) + 0x0C)

#define SPI_CR1_SPE     (1U << 6)
#define SPI_CR1_MSTR    (1U << 2)
#define SPI_CR1_SSI     (1U << 8)
#define SPI_CR1_SSM     (1U << 9)
#define SPI_SR_TXE      (1U << 1)
#define SPI_SR_RXNE     (1U << 0)
#define SPI_SR_BSY      (1U << 7)

/* ---- TIM2 (APB1, offset 0x0000) ------------------------------------ */
#define TIM2_BASE      (APB1_BASE + 0x0000UL)
#define TIM_CR1(base)  MMIO32((base) + 0x00)
#define TIM_PSC(base)  MMIO32((base) + 0x28)
#define TIM_ARR(base)  MMIO32((base) + 0x2C)
#define TIM_CCMR1(base) MMIO32((base) + 0x18)
#define TIM_CCMR2(base) MMIO32((base) + 0x1C)
#define TIM_CCER(base) MMIO32((base) + 0x20)
#define TIM_CCR1(base) MMIO32((base) + 0x34)
#define TIM_CCR2(base) MMIO32((base) + 0x38)
#define TIM_CCR3(base) MMIO32((base) + 0x3C)

/* ---- USART2 (APB1, offset 0x4400) ---------------------------------- */
#define USART2_BASE    (APB1_BASE + 0x4400UL)
#define USART_CR1(base) MMIO32((base) + 0x00)
#define USART_BRR(base) MMIO32((base) + 0x0C)
#define USART_ISR(base) MMIO32((base) + 0x1C)
#define USART_TDR(base) MMIO32((base) + 0x28)
#define USART_RDR(base) MMIO32((base) + 0x24)

/* ---- TSC (AHB1, offset 0x4000) ------------------------------------- */
#define TSC_BASE       (AHB1_BASE + 0x4000UL)

/* Cortex-M intrinsics we use directly. */
static inline void __wfi(void)  { __asm volatile("wfi"); }
static inline void __dsb(void)  { __asm volatile("dsb"); }
static inline void __isb(void)  { __asm volatile("isb"); }
static inline void __nop(void)  { __asm volatile("nop"); }

#endif /* !SHIUN_HOST_TEST */

#endif
