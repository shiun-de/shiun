#ifndef SHIUN_SCD41_H
#define SHIUN_SCD41_H

#include <stdint.h>

void scd41_power_on(void);
void scd41_power_off(void);
int  scd41_measure_single_shot(uint16_t *co2_ppm,
                               int16_t  *temp_c_x100,
                               uint16_t *rh_x100);
int  scd41_set_temperature_offset(int16_t offset_c_x100);

#endif
