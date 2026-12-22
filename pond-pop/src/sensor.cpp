#include "sensor.h"

#include <Arduino.h>
#include <math.h>

#include "config.h"
#include "i2c_bus.h"

namespace {

constexpr uint8_t kMpuAddrLow = 0x68;
constexpr uint8_t kMpuAddrHigh = 0x69;
constexpr uint8_t kMpuWhoAmI = 0x75;
constexpr uint8_t kMpuWhoValue = 0x68;
constexpr uint8_t kMpuPwrMgmt1 = 0x6B;
constexpr uint8_t kMpuSmplrtDiv = 0x19;
constexpr uint8_t kMpuConfig = 0x1A;
constexpr uint8_t kMpuGyroConfig = 0x1B;
constexpr uint8_t kMpuGyroXoutH = 0x43;

// ±500 °/s → FS_SEL = 1, register bits [4:3] = 01, so GYRO_CONFIG = 0x08.
constexpr uint8_t kMpuGyroFs500 = 0x08;
// DLPF_CFG = 3: gyro bandwidth 42 Hz, internal rate 1 kHz.
constexpr uint8_t kMpuDlpf42Hz = 0x03;
// Sample Rate = 1 kHz / (1 + 9) = 100 Hz.
constexpr uint8_t kMpuSmplrt100Hz = 9;
// Wake, CLKSEL = 1 (PLL with X gyro) for a stabler clock than the 8 MHz RC.
constexpr uint8_t kMpuWakePllX = 0x01;
constexpr uint8_t kMpuReset = 0x80;

constexpr uint8_t kAdxlAddrLow = 0x53;
constexpr uint8_t kAdxlAddrHigh = 0x1D;
constexpr uint8_t kAdxlDevId = 0x00;
constexpr uint8_t kAdxlDevIdValue = 0xE5;
constexpr uint8_t kAdxlBwRate = 0x2C;
constexpr uint8_t kAdxlPowerCtl = 0x2D;
constexpr uint8_t kAdxlDataFormat = 0x31;
constexpr uint8_t kAdxlDataX0 = 0x32;
constexpr uint8_t kAdxlFormat4gFull = 0x09;
constexpr uint8_t kAdxlBw100Hz = 0x0A;
constexpr uint8_t kAdxlMeasure = 0x08;
constexpr float kAdxlCountsPerG = 256.0f;

AimMode g_mode = AIM_NONE;
uint8_t g_mpu_addr = 0;
uint8_t g_adxl_addr = 0;

int16_t be16(const uint8_t *p) {
  return static_cast<int16_t>((static_cast<uint16_t>(p[0]) << 8) | p[1]);
}

int16_t le16(const uint8_t *p) {
  return static_cast<int16_t>(p[0] | (static_cast<uint16_t>(p[1]) << 8));
}

bool mpu_probe(uint8_t addr) {
  if (!i2c_present(addr)) {
    return false;
  }
  uint8_t who = 0;
  if (i2c_read_regs(addr, kMpuWhoAmI, &who, 1, false) != 1) {
    Serial.printf("MPU6050 at 0x%02X did not return WHO_AM_I\n", addr);
    return false;
  }
  if (who != kMpuWhoValue) {
    Serial.printf("0x%02X WHO_AM_I=0x%02X, not MPU6050\n", addr, who);
    return false;
  }
  return true;
}

bool mpu_setup(uint8_t addr) {
  g_mpu_addr = addr;
  if (!i2c_write_reg(addr, kMpuPwrMgmt1, kMpuReset)) {
    return false;
  }
  delay(100);
  if (!i2c_write_reg(addr, kMpuPwrMgmt1, kMpuWakePllX)) {
    return false;
  }
  delay(10);
  if (!i2c_write_reg(addr, kMpuConfig, kMpuDlpf42Hz) ||
      !i2c_write_reg(addr, kMpuGyroConfig, kMpuGyroFs500) ||
      !i2c_write_reg(addr, kMpuSmplrtDiv, kMpuSmplrt100Hz)) {
    Serial.printf("MPU6050 at 0x%02X did not accept setup\n", addr);
    g_mpu_addr = 0;
    return false;
  }
  delay(20);
  Serial.printf("MPU6050 at 0x%02X  gyro ±500 dps  100 Hz\n", addr);
  return true;
}

bool adxl_probe(uint8_t addr) {
  if (!i2c_present(addr)) {
    return false;
  }
  uint8_t id = 0;
  if (i2c_read_regs(addr, kAdxlDevId, &id, 1, false) != 1 || id != kAdxlDevIdValue) {
    Serial.printf("0x%02X is not an ADXL345\n", addr);
    return false;
  }
  return true;
}

bool adxl_setup(uint8_t addr) {
  g_adxl_addr = addr;
  if (!i2c_write_reg(addr, kAdxlPowerCtl, 0x00) ||
      !i2c_write_reg(addr, kAdxlDataFormat, kAdxlFormat4gFull) ||
      !i2c_write_reg(addr, kAdxlBwRate, kAdxlBw100Hz) ||
      !i2c_write_reg(addr, kAdxlPowerCtl, kAdxlMeasure)) {
    Serial.printf("ADXL345 at 0x%02X did not accept setup\n", addr);
    g_adxl_addr = 0;
    return false;
  }
  delay(2);
  Serial.printf("ADXL345 at 0x%02X  ±4 g full-res  100 Hz\n", addr);
  return true;
}

bool try_mpu() {
  if (mpu_probe(kMpuAddrLow) && mpu_setup(kMpuAddrLow)) {
    return true;
  }
  if (mpu_probe(kMpuAddrHigh) && mpu_setup(kMpuAddrHigh)) {
    return true;
  }
  return false;
}

bool try_adxl() {
  if (adxl_probe(kAdxlAddrLow) && adxl_setup(kAdxlAddrLow)) {
    return true;
  }
  if (adxl_probe(kAdxlAddrHigh) && adxl_setup(kAdxlAddrHigh)) {
    return true;
  }
  return false;
}

bool joy_looks_present() {
  analogReadResolution(12);
  const int x = analogRead(PIN_JOY_X);
  const int y = analogRead(PIN_JOY_Y);
  // A floating ADC sits near the rails or wanders. A powered stick idles near mid.
  return x > 400 && x < 3700 && y > 400 && y < 3700;
}

}  // namespace

const char *aim_mode_name(AimMode mode) {
  switch (mode) {
    case AIM_MPU:
      return "mpu";
    case AIM_ADXL:
      return "adxl";
    case AIM_JOY:
      return "joy";
    default:
      return "none";
  }
}

AimMode sensor_begin() {
  g_mode = AIM_NONE;
  g_mpu_addr = 0;
  g_adxl_addr = 0;
  i2c_scan();

#if FORCE_AIM_MODE == 1
  if (try_mpu()) {
    g_mode = AIM_MPU;
  } else {
    Serial.println("FORCE_AIM_MODE=MPU but MPU6050 did not answer");
  }
#elif FORCE_AIM_MODE == 2
  if (try_adxl()) {
    g_mode = AIM_ADXL;
  } else {
    Serial.println("FORCE_AIM_MODE=ADXL but ADXL345 did not answer");
  }
#elif FORCE_AIM_MODE == 3
  analogReadResolution(12);
  g_mode = AIM_JOY;
  Serial.println("FORCE_AIM_MODE=joystick");
#else
  if (try_mpu()) {
    g_mode = AIM_MPU;
  } else if (try_adxl()) {
    g_mode = AIM_ADXL;
  } else if (joy_looks_present()) {
    analogReadResolution(12);
    g_mode = AIM_JOY;
    Serial.println("No IMU; joystick aim");
  } else {
    Serial.println("No MPU6050, ADXL345, or joystick. Aim stays centred until a sensor answers.");
  }
#endif
  return g_mode;
}

AimMode sensor_mode() {
  return g_mode;
}

bool mpu_read_gyro(int16_t *gx, int16_t *gy, int16_t *gz) {
  if (g_mpu_addr == 0) {
    return false;
  }
  uint8_t raw[6];
  // MPU6050 burst reads do not use the ADXL multi-byte bit.
  if (i2c_read_regs(g_mpu_addr, kMpuGyroXoutH, raw, sizeof(raw), false) != 6) {
    return false;
  }
  *gx = be16(raw + 0);
  *gy = be16(raw + 2);
  *gz = be16(raw + 4);
  return true;
}

bool adxl_read_g(float *ax, float *ay, float *az) {
  if (g_adxl_addr == 0) {
    return false;
  }
  uint8_t raw[6];
  if (i2c_read_regs(g_adxl_addr, kAdxlDataX0, raw, sizeof(raw), true) != 6) {
    return false;
  }
  *ax = static_cast<float>(le16(raw + 0)) / kAdxlCountsPerG;
  *ay = static_cast<float>(le16(raw + 2)) / kAdxlCountsPerG;
  *az = static_cast<float>(le16(raw + 4)) / kAdxlCountsPerG;
  return true;
}

void joy_read(int *x, int *y) {
  *x = analogRead(PIN_JOY_X);
  *y = analogRead(PIN_JOY_Y);
}
