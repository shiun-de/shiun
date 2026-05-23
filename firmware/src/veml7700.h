#ifndef SHIUN_VEML7700_H
#define SHIUN_VEML7700_H

#include <stdint.h>

void     veml7700_init(void);
uint32_t veml7700_read_lux_x100(void);
void     veml7700_set_threshold(uint32_t low_lux_x100, uint32_t high_lux_x100);

#endif
