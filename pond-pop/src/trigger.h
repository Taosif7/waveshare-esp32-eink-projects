#pragma once

#include <stdint.h>

void trigger_begin();
void trigger_poll();

bool trigger_is_down();
bool trigger_was_pressed();
bool trigger_was_released();
bool trigger_long_press();
bool trigger_held_at_boot();
