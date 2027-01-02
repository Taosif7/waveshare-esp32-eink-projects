#pragma once
#include "display.h"
#include <stdint.h>

enum class BunnyState : uint8_t { Intro, Title, Play, Falling, Dead };

struct BunnyGame {
  Display240 disp;
#ifdef BUNNY_ENABLE_INTRO
  BunnyState state = BunnyState::Intro;
#else
  BunnyState state = BunnyState::Title;
#endif
  float best = 0;
  float nowMs = 0;

  void begin(uint32_t seed);
  void setBest(float metres);
  void step(float now, float crankRadians, int holdDir, bool centreClick, bool skipOrStart);
  const uint8_t *framebuffer() const { return disp.fb; }
};
