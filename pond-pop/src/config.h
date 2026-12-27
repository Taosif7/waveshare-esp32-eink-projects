#pragma once

#include <stdint.h>

// ESP32-C3 Super Mini. I2C matches the other C3 sketches (OLED / ADXL bus).
static constexpr uint8_t PIN_I2C_SDA = 6;
static constexpr uint8_t PIN_I2C_SCL = 7;

// 3-pin button module: press connects SIG to VCC. Active-high, pull-down.
static constexpr uint8_t PIN_TRIGGER = 3;

// Emergency joystick, same ADC1 pins as space-shooter on this board.
static constexpr uint8_t PIN_JOY_X = 0;
static constexpr uint8_t PIN_JOY_Y = 1;

static constexpr uint16_t TRIGGER_DEBOUNCE_MS = 30;
static constexpr uint16_t TRIGGER_LONG_MS = 1500;
static constexpr uint16_t SAMPLE_MS = 10;     // 100 Hz sensor
static constexpr uint16_t AIM_SEND_MS = 12;   // ~80 Hz aim packets

static constexpr uint8_t AIM_SENS_DEFAULT = 3;
static constexpr uint8_t AIM_SENS_MIN = 1;
static constexpr uint8_t AIM_SENS_MAX = 5;

static constexpr int16_t CANVAS_W = 256;
static constexpr int16_t CANVAS_H = 240;
static constexpr int16_t AIM_CX = 128;
static constexpr int16_t AIM_CY = 120;

static constexpr char AP_SSID[] = "pond-pop";
static constexpr uint32_t WIFI_CONNECT_TIMEOUT_MS = 30000;

// MPU6050 axis map. Default: module flat on the barrel, chip up,
// X along the barrel toward the muzzle, Y left, Z up.
// Yaw (left/right) is gyro Z. Pitch (up/down) is gyro Y.
// Flip a sign if that axis aims backwards after assembly.
static constexpr uint8_t MPU_YAW_AXIS = 2;    // 0=X 1=Y 2=Z
static constexpr uint8_t MPU_PITCH_AXIS = 1;
static constexpr float MPU_YAW_SIGN = 1.0f;
static constexpr float MPU_PITCH_SIGN = -1.0f;

// ADXL345 tilt signs. Flip if tilt/roll aims backwards.
static constexpr float ADXL_ROLL_SIGN = 1.0f;
static constexpr float ADXL_PITCH_SIGN = 1.0f;

#ifndef FORCE_AIM_MODE
#define FORCE_AIM_MODE 0
#endif
