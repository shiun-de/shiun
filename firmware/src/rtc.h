#ifndef SHIUN_RTC_H
#define SHIUN_RTC_H

#include <stdint.h>

void     rtc_init(void);
void     rtc_set_alarm_in_seconds(uint32_t s);
uint32_t rtc_get_seconds_since_boot(void);
void     rtc_clear_alarm_flag(void);

#endif
