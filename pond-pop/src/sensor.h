#pragma once

#include <stdint.h>

enum AimMode : uint8_t {
  AIM_NONE = 0,
  AIM_MPU = 1,
  AIM_ADXL = 2,
  AIM_JOY = 3,
};

const char *aim_mode_name(AimMode mode);

// Auto-detect MPU6050 then ADXL345, unless FORCE_AIM_MODE pins a source.
// Joystick is the last resort when neither IMU answers.
AimMode sensor_begin();
AimMode sensor_mode();

bool mpu_read_gyro(int16_t *gx, int16_t *gy, int16_t *gz);
bool adxl_read_g(float *ax, float *ay, float *az);
void joy_read(int *x, int *y);
