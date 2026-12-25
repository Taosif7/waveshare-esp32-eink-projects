#include "aim.h"

#include <Arduino.h>
#include <Preferences.h>
#include <math.h>

#include "config.h"
#include "sensor.h"

namespace {

constexpr float kGyroLsbPerDps = 65.5f;  // ±500 °/s
constexpr float kDeadzoneDps = 1.6f;
constexpr float kStillDps = 2.4f;
constexpr float kBiasTrack = 0.002f;
constexpr float kAdxlSmooth = 0.28f;
constexpr float kJoyDead = 280.0f;
constexpr float kJoySpeed = 220.0f;  // px/s at full throw, sens 3

Preferences s_prefs;
AimMode s_mode = AIM_NONE;
uint8_t s_sens = AIM_SENS_DEFAULT;
float s_x = AIM_CX;
float s_y = AIM_CY;
float s_bias[3] = {0, 0, 0};
float s_adxl_pitch0 = 0;
float s_adxl_roll0 = 0;
float s_adxl_x = AIM_CX;
float s_adxl_y = AIM_CY;
int s_joy_cx = 2048;
int s_joy_cy = 2048;

float clampf(float v, float lo, float hi) {
  if (v < lo) {
    return lo;
  }
  if (v > hi) {
    return hi;
  }
  return v;
}

float axis_value(int16_t gx, int16_t gy, int16_t gz, uint8_t axis) {
  if (axis == 0) {
    return static_cast<float>(gx);
  }
  if (axis == 1) {
    return static_cast<float>(gy);
  }
  return static_cast<float>(gz);
}

float sens_scale() {
  // 1 → 0.55, 3 → 1.0, 5 → 1.45
  return 0.325f + 0.225f * static_cast<float>(s_sens);
}

void pitch_roll_from_g(float ax, float ay, float az, float *pitch, float *roll) {
  *roll = atan2f(ay, az);
  *pitch = atan2f(-ax, hypotf(ay, az));
}

void calibrate_mpu() {
  Serial.println("MPU6050 bias: hold still, pointed at screen centre");
  double sx = 0, sy = 0, sz = 0;
  int n = 0;
  const uint32_t start = millis();
  while (millis() - start < 1000) {
    int16_t gx, gy, gz;
    if (mpu_read_gyro(&gx, &gy, &gz)) {
      sx += gx;
      sy += gy;
      sz += gz;
      n++;
    }
    delay(10);
  }
  if (n > 0) {
    s_bias[0] = static_cast<float>(sx / n);
    s_bias[1] = static_cast<float>(sy / n);
    s_bias[2] = static_cast<float>(sz / n);
  }
  Serial.printf("gyro bias  %.1f %.1f %.1f  n=%d\n", s_bias[0], s_bias[1], s_bias[2], n);
}

void calibrate_adxl() {
  Serial.println("ADXL345 centre: hold the gun in the aim pose");
  double sp = 0, sr = 0;
  int n = 0;
  const uint32_t start = millis();
  while (millis() - start < 400) {
    float ax, ay, az;
    if (adxl_read_g(&ax, &ay, &az)) {
      float p, r;
      pitch_roll_from_g(ax, ay, az, &p, &r);
      sp += p;
      sr += r;
      n++;
    }
    delay(10);
  }
  if (n > 0) {
    s_adxl_pitch0 = static_cast<float>(sp / n);
    s_adxl_roll0 = static_cast<float>(sr / n);
  }
  Serial.printf("tilt centre  pitch=%.3f roll=%.3f\n", s_adxl_pitch0, s_adxl_roll0);
}

void calibrate_joy() {
  long sx = 0, sy = 0;
  for (int i = 0; i < 16; i++) {
    int x, y;
    joy_read(&x, &y);
    sx += x;
    sy += y;
    delay(4);
  }
  s_joy_cx = static_cast<int>(sx / 16);
  s_joy_cy = static_cast<int>(sy / 16);
}

}  // namespace

void aim_begin(AimMode mode) {
  s_mode = mode;
  s_prefs.begin("pondpop", false);
  s_sens = s_prefs.getUChar("sens", AIM_SENS_DEFAULT);
  if (s_sens < AIM_SENS_MIN || s_sens > AIM_SENS_MAX) {
    s_sens = AIM_SENS_DEFAULT;
  }
  s_x = AIM_CX;
  s_y = AIM_CY;
  s_adxl_x = AIM_CX;
  s_adxl_y = AIM_CY;
}

void aim_set_sensitivity(uint8_t sens) {
  if (sens < AIM_SENS_MIN) {
    sens = AIM_SENS_MIN;
  }
  if (sens > AIM_SENS_MAX) {
    sens = AIM_SENS_MAX;
  }
  s_sens = sens;
  s_prefs.putUChar("sens", s_sens);
  Serial.printf("sensitivity %u\n", s_sens);
}

uint8_t aim_sensitivity() {
  return s_sens;
}

void aim_calibrate() {
  if (s_mode == AIM_MPU) {
    calibrate_mpu();
  } else if (s_mode == AIM_ADXL) {
    calibrate_adxl();
  } else if (s_mode == AIM_JOY) {
    calibrate_joy();
  }
  s_x = AIM_CX;
  s_y = AIM_CY;
  s_adxl_x = AIM_CX;
  s_adxl_y = AIM_CY;
}

void aim_recenter() {
  aim_calibrate();
}

void aim_tick(float dt) {
  if (dt <= 0.0f || dt > 0.05f) {
    dt = SAMPLE_MS / 1000.0f;
  }
  const float scale = sens_scale();

  if (s_mode == AIM_MPU) {
    int16_t gx, gy, gz;
    if (!mpu_read_gyro(&gx, &gy, &gz)) {
      return;
    }
    float yaw_raw = axis_value(gx, gy, gz, MPU_YAW_AXIS) - s_bias[MPU_YAW_AXIS];
    float pitch_raw = axis_value(gx, gy, gz, MPU_PITCH_AXIS) - s_bias[MPU_PITCH_AXIS];
    float yaw_dps = (yaw_raw / kGyroLsbPerDps) * MPU_YAW_SIGN;
    float pitch_dps = (pitch_raw / kGyroLsbPerDps) * MPU_PITCH_SIGN;

    const float mag = fabsf(yaw_dps) + fabsf(pitch_dps);
    if (mag < kStillDps) {
      s_bias[MPU_YAW_AXIS] += kBiasTrack * (axis_value(gx, gy, gz, MPU_YAW_AXIS) - s_bias[MPU_YAW_AXIS]);
      s_bias[MPU_PITCH_AXIS] +=
          kBiasTrack * (axis_value(gx, gy, gz, MPU_PITCH_AXIS) - s_bias[MPU_PITCH_AXIS]);
    }

    if (fabsf(yaw_dps) < kDeadzoneDps) {
      yaw_dps = 0;
    }
    if (fabsf(pitch_dps) < kDeadzoneDps) {
      pitch_dps = 0;
    }

    // ~3.4 px per degree at sensitivity 3, so a 40° sweep covers the canvas.
    const float px_per_deg = 3.4f * scale;
    s_x += yaw_dps * dt * px_per_deg;
    s_y += pitch_dps * dt * px_per_deg;
  } else if (s_mode == AIM_ADXL) {
    float ax, ay, az;
    if (!adxl_read_g(&ax, &ay, &az)) {
      return;
    }
    float pitch, roll;
    pitch_roll_from_g(ax, ay, az, &pitch, &roll);
    const float dp = (pitch - s_adxl_pitch0) * ADXL_PITCH_SIGN;
    const float dr = (roll - s_adxl_roll0) * ADXL_ROLL_SIGN;
    // ~35° of tilt covers half the canvas at sensitivity 3.
    const float px_per_rad = 210.0f * scale;
    const float tx = clampf(AIM_CX + dr * px_per_rad, 0, CANVAS_W - 1);
    const float ty = clampf(AIM_CY + dp * px_per_rad, 0, CANVAS_H - 1);
    s_adxl_x += (tx - s_adxl_x) * kAdxlSmooth;
    s_adxl_y += (ty - s_adxl_y) * kAdxlSmooth;
    s_x = s_adxl_x;
    s_y = s_adxl_y;
  } else if (s_mode == AIM_JOY) {
    int jx, jy;
    joy_read(&jx, &jy);
    float dx = static_cast<float>(jx - s_joy_cx);
    float dy = static_cast<float>(jy - s_joy_cy);
    if (fabsf(dx) < kJoyDead) {
      dx = 0;
    } else {
      dx = (dx - copysignf(kJoyDead, dx)) / 1400.0f;
    }
    if (fabsf(dy) < kJoyDead) {
      dy = 0;
    } else {
      dy = (dy - copysignf(kJoyDead, dy)) / 1400.0f;
    }
    dx = clampf(dx, -1.0f, 1.0f);
    dy = clampf(dy, -1.0f, 1.0f);
    s_x += dx * kJoySpeed * scale * dt;
    // Lab sticks read low Y when pushed up, which already decreases canvas y.
    s_y += dy * kJoySpeed * scale * dt;
  }

  s_x = clampf(s_x, 0, CANVAS_W - 1);
  s_y = clampf(s_y, 0, CANVAS_H - 1);
}

int16_t aim_x() {
  return static_cast<int16_t>(lroundf(s_x));
}

int16_t aim_y() {
  return static_cast<int16_t>(lroundf(s_y));
}
