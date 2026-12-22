#include "i2c_bus.h"

#include <Arduino.h>
#include <Wire.h>

#include "config.h"

void i2c_begin() {
  Wire.begin(PIN_I2C_SDA, PIN_I2C_SCL);
  Wire.setClock(400000);
}

bool i2c_present(uint8_t addr) {
  Wire.beginTransmission(addr);
  return Wire.endTransmission() == 0;
}

bool i2c_write_reg(uint8_t addr, uint8_t reg, uint8_t value) {
  Wire.beginTransmission(addr);
  Wire.write(reg);
  Wire.write(value);
  return Wire.endTransmission() == 0;
}

int i2c_read_regs(uint8_t addr, uint8_t reg, uint8_t *buf, size_t len, bool multi) {
  if (multi && len > 1) {
    reg = static_cast<uint8_t>(reg | 0x80);
  }
  Wire.setClock(100000);
  Wire.beginTransmission(addr);
  Wire.write(reg);
  if (Wire.endTransmission(true) != 0) {
    Wire.setClock(400000);
    return -1;
  }
  const uint8_t got = Wire.requestFrom(addr, static_cast<uint8_t>(len), static_cast<uint8_t>(true));
  size_t i = 0;
  while (i < got && i < len && Wire.available()) {
    buf[i++] = static_cast<uint8_t>(Wire.read());
  }
  Wire.setClock(400000);
  return static_cast<int>(i);
}

void i2c_scan() {
  Serial.print("I2C scan:");
  uint8_t found = 0;
  for (uint8_t addr = 1; addr < 127; addr++) {
    if (i2c_present(addr)) {
      Serial.printf(" 0x%02X", addr);
      found++;
    }
  }
  if (found == 0) {
    Serial.print(" (none)");
  }
  Serial.println();
}
