#ifndef SHIUN_POWER_H
#define SHIUN_POWER_H

#include <stdint.h>

typedef enum {
    POWER_RUN,
    POWER_SLEEP,
    POWER_STOP2,
    POWER_STANDBY
} power_mode_t;

typedef enum {
    POWER_WAKE_RESET,
    POWER_WAKE_RTC_ALARM,
    POWER_WAKE_EXTI_LIGHT,
    POWER_WAKE_EXTI_TOUCH,
    POWER_WAKE_UNKNOWN
} power_wake_cause_t;

void                power_init(void);
void                power_enter_stop2(uint32_t wake_seconds,
                                      uint32_t wake_exti_mask);
power_wake_cause_t  power_last_wake_cause(void);

#endif
