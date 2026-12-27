#pragma once

#include <stddef.h>
#include <stdint.h>

void i2c_begin();
bool i2c_present(uint8_t addr);
bool i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value);
// STOP between the pointer write and the read. Required by the ADXL345
// modules in this lab; harmless on the MPU6050.
int i2c_read_regs(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len, bool multi);
void i2c_scan();
