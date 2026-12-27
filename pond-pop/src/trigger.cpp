#include "trigger.h"

#include <Arduino.h>

#include "config.h"

static bool s_stable_down = false;
static bool s_last_raw = false;
static uint32_t s_last_change_ms = 0;
static bool s_latched_press = false;
static bool s_latched_release = false;
static bool s_latched_long = false;
static uint32_t s_down_since_ms = 0;
static bool s_long_fired = false;
static bool s_held_at_boot = false;

static bool raw_down() {
  return digitalRead(PIN_TRIGGER) == HIGH;
}

void trigger_begin() {
  pinMode(PIN_TRIGGER, INPUT_PULLDOWN);
  delay(5);
  s_last_raw = raw_down();
  s_stable_down = s_last_raw;
  s_last_change_ms = millis();
  s_held_at_boot = s_stable_down;
  s_down_since_ms = s_stable_down ? millis() : 0;
  s_long_fired = s_stable_down;
}

void trigger_poll() {
  const bool raw = raw_down();
  const uint32_t now = millis();

  if (raw != s_last_raw) {
    s_last_raw = raw;
    s_last_change_ms = now;
  }

  if ((now - s_last_change_ms) >= TRIGGER_DEBOUNCE_MS && raw != s_stable_down) {
    s_stable_down = raw;
    if (s_stable_down) {
      s_latched_press = true;
      s_down_since_ms = now;
      s_long_fired = false;
    } else {
      s_latched_release = true;
    }
  }

  if (s_stable_down && !s_long_fired && (now - s_down_since_ms) >= TRIGGER_LONG_MS) {
    s_long_fired = true;
    s_latched_long = true;
  }
}

bool trigger_is_down() {
  return s_stable_down;
}

bool trigger_was_pressed() {
  if (!s_latched_press) {
    return false;
  }
  s_latched_press = false;
  return true;
}

bool trigger_was_released() {
  if (!s_latched_release) {
    return false;
  }
  s_latched_release = false;
  return true;
}

bool trigger_long_press() {
  if (!s_latched_long) {
    return false;
  }
  s_latched_long = false;
  return true;
}

bool trigger_held_at_boot() {
  return s_held_at_boot;
}
