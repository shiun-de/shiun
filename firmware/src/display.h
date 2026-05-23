#ifndef SHIUN_DISPLAY_H
#define SHIUN_DISPLAY_H

#include <stdint.h>

void display_init(void);
void display_blank(void);
void display_show_morning_summary(uint16_t peak_ppm,
                                  uint16_t avg_ppm,
                                  uint16_t current_ppm);
void display_show_glance(uint16_t current_ppm);

#endif
