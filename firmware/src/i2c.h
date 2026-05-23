#ifndef SHIUN_I2C_H
#define SHIUN_I2C_H

#include <stdint.h>

void i2c_init(void);
int  i2c_write(uint8_t addr7, const uint8_t *buf, uint16_t len);
int  i2c_read(uint8_t addr7, uint8_t *buf, uint16_t len);
int  i2c_write_read(uint8_t addr7, const uint8_t *tx, uint16_t txn,
                    uint8_t *rx, uint16_t rxn);

#endif
