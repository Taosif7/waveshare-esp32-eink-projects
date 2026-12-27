#pragma once

#include <stdint.h>

#include "sensor.h"

void aim_begin(AimMode mode);
void aim_set_sensitivity(uint8_t sens);
uint8_t aim_sensitivity();
void aim_calibrate();
void aim_recenter();
void aim_tick(float dt);
int16_t aim_x();
int16_t aim_y();
