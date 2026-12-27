#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>
#include <freertos/task.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "assets.h"

namespace {

constexpr int TFT_SCLK = 6;
constexpr int TFT_MOSI = 7;
constexpr int TFT_DC = 4;
constexpr int TFT_RST = 10;
constexpr int TFT_BL = 5;
constexpr int kJoyXPin = 0;   // ADC1. Lab C3 stick: VRx
constexpr int kJoyYPin = 1;   // ADC1. Lab C3 stick: VRy
constexpr int kJoySwPin = 3;  // Stick click, active-low. GPIO10 is TFT reset.
constexpr int kBootPin = 9;

constexpr int PANEL = 240;
constexpr int kCounterTop = 196;
constexpr int kGlassCenterX = 145;
constexpr int kHudY = 2;
constexpr int kTapY = 28;
constexpr float kTapSpoutX = 49.5f;
constexpr float kTapSpoutY = 75.0f;

constexpr float kTimerDuration = 60.0f;
constexpr float kEnterTime = 0.5f;
constexpr float kLeaveTime = 0.5f;
constexpr float kResultTime = 1.0f;
constexpr int kLineRange = 1;
constexpr int kPerfectScoreRange = 2;
constexpr int kGoodScoreRange = 6;
constexpr float kFoamToBeerRatio = 2.0f;
constexpr float kMaxBeerFlow = 1.0f;
constexpr float kFoamDecayRate = 0.3f;
constexpr float kNervousFill = 0.25f;
constexpr float kVeryNervousFill = 0.5f;
constexpr float kBeerStartX = 250.0f;
constexpr float kBeerEndX = -90.0f;
constexpr float kBearIdleX = (float)rootbear_art::kBearIdleX;
constexpr float kBearIdleY = (float)rootbear_art::kBearIdleY;
constexpr int kBearW = rootbear_art::kBearW;
constexpr int kBearH = rootbear_art::kBearH;
constexpr int kBearAnimPad = 6;  // rage shake is random(-6, 7)
// Same screen shoulder as the old 96x112 bear at (-6, 96): (-6+88, 96+78) = (82, 174).
constexpr int kBearShoulderX = 99;
constexpr int kBearShoulderY = 120;
// Old walk-in started with the 112px frame top at y=236, behind the counter.
// Keep that start row so the taller 154px frame still begins fully hidden.
constexpr float kBearEnterFromY = 236.0f;
// Old exit offset 110 = frame width 96 + 14. Keep the same off-screen margin.
constexpr float kBearExitPad = 14.0f;
constexpr int kArmHandBottom = 36;
constexpr int kItemsTop = 153;
constexpr uint32_t kDebounceMs = 25;
constexpr uint32_t kLongPressMs = 800;
constexpr int kJoyDead = 280;
constexpr int kJoySpan = 1400;

// 5x7 caps, digits, and the few symbols the HUD needs.
const uint8_t kFont[][5] = {
    {0x00, 0x00, 0x00, 0x00, 0x00},  // space
    {0x3E, 0x51, 0x49, 0x45, 0x3E},  // 0
    {0x00, 0x42, 0x7F, 0x40, 0x00},  // 1
    {0x42, 0x61, 0x51, 0x49, 0x46},  // 2
    {0x21, 0x41, 0x45, 0x4B, 0x31},  // 3
    {0x18, 0x14, 0x12, 0x7F, 0x10},  // 4
    {0x27, 0x45, 0x45, 0x45, 0x39},  // 5
    {0x3C, 0x4A, 0x49, 0x49, 0x30},  // 6
    {0x01, 0x71, 0x09, 0x05, 0x03},  // 7
    {0x36, 0x49, 0x49, 0x49, 0x36},  // 8
    {0x06, 0x49, 0x49, 0x29, 0x1E},  // 9
    {0x7E, 0x11, 0x11, 0x11, 0x7E},  // A
    {0x7F, 0x49, 0x49, 0x49, 0x36},  // B
    {0x3E, 0x41, 0x41, 0x41, 0x22},  // C
    {0x7F, 0x41, 0x41, 0x22, 0x1C},  // D
    {0x7F, 0x49, 0x49, 0x49, 0x41},  // E
    {0x7F, 0x09, 0x09, 0x09, 0x01},  // F
    {0x3E, 0x41, 0x49, 0x49, 0x7A},  // G
    {0x7F, 0x08, 0x08, 0x08, 0x7F},  // H
    {0x00, 0x41, 0x7F, 0x41, 0x00},  // I
    {0x20, 0x40, 0x41, 0x3F, 0x01},  // J
    {0x7F, 0x08, 0x14, 0x22, 0x41},  // K
    {0x7F, 0x40, 0x40, 0x40, 0x40},  // L
    {0x7F, 0x02, 0x0C, 0x02, 0x7F},  // M
    {0x7F, 0x04, 0x08, 0x10, 0x7F},  // N
    {0x3E, 0x41, 0x41, 0x41, 0x3E},  // O
    {0x7F, 0x09, 0x09, 0x09, 0x06},  // P
    {0x3E, 0x41, 0x51, 0x21, 0x5E},  // Q
    {0x7F, 0x09, 0x19, 0x29, 0x46},  // R
    {0x46, 0x49, 0x49, 0x49, 0x31},  // S
    {0x01, 0x01, 0x7F, 0x01, 0x01},  // T
    {0x3F, 0x40, 0x40, 0x40, 0x3F},  // U
    {0x1F, 0x20, 0x40, 0x20, 0x1F},  // V
    {0x3F, 0x40, 0x38, 0x40, 0x3F},  // W
    {0x63, 0x14, 0x08, 0x14, 0x63},  // X
    {0x07, 0x08, 0x70, 0x08, 0x07},  // Y
    {0x61, 0x51, 0x49, 0x45, 0x43},  // Z
    {0x14, 0x7F, 0x14, 0x7F, 0x14},  // $
    {0x08, 0x08, 0x08, 0x08, 0x08},  // -
    {0x00, 0x36, 0x36, 0x00, 0x00},  // :
    {0x00, 0x60, 0x60, 0x00, 0x00},  // .
    {0x00, 0x41, 0x22, 0x14, 0x08},  // >
    {0x2A, 0x1C, 0x7F, 0x1C, 0x2A},  // *
    {0x20, 0x10, 0x08, 0x04, 0x02},  // /
    {0x00, 0x00, 0x5F, 0x00, 0x00},  // !
    {0x02, 0x01, 0x51, 0x09, 0x06},  // ?
};

SPIClass tftSpi(FSPI);
Adafruit_ST7789 tft(&tftSpi, -1, TFT_DC, TFT_RST);
Preferences prefs;

uint8_t fb[PANEL * PANEL / 8];
uint16_t scan[PANEL];

enum class Screen : uint8_t { Menu, Wipe, Game, TimeUp, GameOver, Scores, NewHigh };
enum class Grade : uint8_t { Perfect, Good, Okay, Fail };
enum class BearState : uint8_t { Neutral, Okay, Good, Perfect, Nervous, VeryNervous, Rage };
enum class GlassId : uint8_t { Pint, Highball, Shot, Pitcher };

struct GlassDef {
  GlassId id;
  const char *name;
  const rootbear_art::Bitmap *fill;
  const rootbear_art::Bitmap *outline;
  const rootbear_art::Bitmap *rim;
  const rootbear_art::Bitmap *overflow;
  const rootbear_art::GlassMask *mask;
  float volume;
  int perfectScore;
  int goodScore;
  int okayScore;
};

struct Order {
  GlassId glass;
  float goal;
};

const GlassDef kPint = {GlassId::Pint, "Pint", &rootbear_art::pintFill, &rootbear_art::pintOutline,
                        &rootbear_art::pintRim, &rootbear_art::pintOverflow, &rootbear_art::pintMask,
                        1.0f, 7, 4, 1};
const GlassDef kHighball = {GlassId::Highball, "Highball", &rootbear_art::highballFill,
                            &rootbear_art::highballOutline, &rootbear_art::highballRim,
                            &rootbear_art::highballOverflow, &rootbear_art::highballMask, 0.5f, 7, 4, 1};
const GlassDef kShot = {GlassId::Shot, "Shot", &rootbear_art::shotFill, &rootbear_art::shotOutline,
                        &rootbear_art::shotRim, &rootbear_art::shotOverflow, &rootbear_art::shotMask,
                        0.25f, 6, 3, 1};
const GlassDef kPitcher = {GlassId::Pitcher, "Pitcher", &rootbear_art::pitcherFill,
                           &rootbear_art::pitcherOutline, &rootbear_art::pitcherRim,
                           &rootbear_art::pitcherOverflow, &rootbear_art::pitcherMask, 2.0f, 8, 5, 1};

const Order kIntroDeck[] = {{GlassId::Pint, 0.25f}, {GlassId::Pint, 0.50f}, {GlassId::Pint, 0.80f}};
const Order kBeerDeck[] = {
    {GlassId::Pint, 0.25f},     {GlassId::Pint, 0.40f},    {GlassId::Pint, 0.50f},
    {GlassId::Pint, 0.60f},     {GlassId::Pint, 0.80f},    {GlassId::Pitcher, 0.25f},
    {GlassId::Pitcher, 0.50f},  {GlassId::Pitcher, 0.80f}, {GlassId::Shot, 0.30f},
    {GlassId::Shot, 0.50f},     {GlassId::Shot, 0.75f},    {GlassId::Highball, 0.20f},
    {GlassId::Highball, 0.50f}, {GlassId::Highball, 0.75f}};

struct ScoreEntry {
  char name[12];
  int score;
};

Screen screen = Screen::Menu;
Screen wipeNext = Screen::Game;
uint8_t wipeFrame = 0;
uint32_t wipeAt = 0;

enum class KeyEvent : uint8_t { Press = 1, Release = 2, Long = 3 };

QueueHandle_t keyQueue = nullptr;
volatile bool keyHeld = false;
int joyCenterX = 2048;
int joyCenterY = 2048;
bool stickReady = false;
bool stickClickReady = false;

uint32_t lastMs = 0;

int score = 0;
int beersPoured = 0;
int lastPourScore = 0;
Grade lastGrade = Grade::Okay;
float timeLeft = kTimerDuration;
bool timerRunning = false;
bool pouring = false;
bool pourStarted = false;
bool transitioning = true;
bool showingResult = false;
bool overflowed = false;
float resultUntil = 0;
float openPercent = 0;
float beerX = kBeerStartX;
float beerFrom = kBeerStartX;
float beerTo = 113;
float beerMoveT = 1;
float beerMoveDur = kEnterTime;
bool beerMoveOut = false;
float bearX = kBearIdleX;
float bearY = kBearEnterFromY;
float bearFromX = kBearIdleX;
float bearFromY = kBearEnterFromY;
float bearToX = kBearIdleX;
float bearToY = kBearIdleY;
float bearMoveT = 1;
float armY = 240;
float armFrom = 240;
float armTo = 240;
float armMoveT = 1;
BearState bearState = BearState::Neutral;
bool blinking = false;
uint32_t nextBlinkAt = 0;
uint32_t blinkUntil = 0;
float bearAnim = 0;
float beerVolume = 0;
float foamVolume = 0;
float goalVolume = 0;
float streamTime = 0;
const GlassDef *glass = &kPint;
Order deck[17];
int deckCount = 0;
int deckIndex = 0;
bool flashOn = false;
uint32_t flashUntil = 0;
bool perfectSplash = false;
ScoreEntry highs[3] = {{"Best Bear", 100}, {"Cool Bear", 75}, {"Old Bear", 30}};
int beerCount = 0;
int armTipX = 26;
int armTipY = 19;

const GlassDef *glassDef(GlassId id) {
  switch (id) {
    case GlassId::Highball:
      return &kHighball;
    case GlassId::Shot:
      return &kShot;
    case GlassId::Pitcher:
      return &kPitcher;
    default:
      return &kPint;
  }
}

int fontIndex(char c) {
  if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32);
  if (c == ' ') return 0;
  if (c >= '0' && c <= '9') return 1 + (c - '0');
  if (c >= 'A' && c <= 'Z') return 11 + (c - 'A');
  switch (c) {
    case '$':
      return 37;
    case '-':
      return 38;
    case ':':
      return 39;
    case '.':
      return 40;
    case '>':
      return 41;
    case '*':
      return 42;
    case '/':
      return 43;
    case '!':
      return 44;
    case '?':
      return 45;
    default:
      return 0;
  }
}

bool bitAt(const uint8_t *bits, int stride, int x, int y) {
  const uint8_t byte = pgm_read_byte(bits + y * stride + (x >> 3));
  return (byte & (0x80u >> (x & 7))) != 0;
}

int8_t spanAt(const int8_t *spans, int y) { return (int8_t)pgm_read_byte(spans + y); }

void setPx(int x, int y, bool white) {
  if ((unsigned)x >= PANEL || (unsigned)y >= PANEL) return;
  const uint32_t i = (uint32_t)y * PANEL + x;
  const uint8_t mask = (uint8_t)(0x80u >> (i & 7));
  if (white) fb[i >> 3] |= mask;
  else fb[i >> 3] &= (uint8_t)~mask;
}

bool getPx(int x, int y) {
  if ((unsigned)x >= PANEL || (unsigned)y >= PANEL) return false;
  const uint32_t i = (uint32_t)y * PANEL + x;
  return (fb[i >> 3] & (0x80u >> (i & 7))) != 0;
}

bool playBgWhite(int x, int y) {
  if ((unsigned)x >= PANEL || (unsigned)y >= PANEL) return false;
  return bitAt(rootbear_art::playBg.bits, rootbear_art::playBg.stride, x, y);
}

bool playBgOutline(int x, int y) {
  if (playBgWhite(x, y)) return false;
  for (int oy = -1; oy <= 1; ++oy) {
    for (int ox = -1; ox <= 1; ++ox) {
      if (ox == 0 && oy == 0) continue;
      if (playBgWhite(x + ox, y + oy)) return true;
    }
  }
  return false;
}

bool itemRegion(int x, int y) {
  if (y >= kItemsTop && y < kCounterTop && x <= 50) return true;
  if (y >= 169 && y < kCounterTop && x >= 168) return true;
  return false;
}

void clearFb(bool white) { memset(fb, white ? 0xFF : 0x00, sizeof(fb)); }

void drawBitmap(const rootbear_art::Bitmap &bmp, int x, int y) {
  for (int ly = 0; ly < bmp.h; ++ly) {
    for (int lx = 0; lx < bmp.w; ++lx) {
      if (bmp.mask && !bitAt(bmp.mask, bmp.stride, lx, ly)) continue;
      setPx(x + lx, y + ly, bitAt(bmp.bits, bmp.stride, lx, ly));
    }
  }
}

void restorePlayBgRect(int x, int y, int w, int h) {
  const int x0 = x < 0 ? 0 : x;
  const int y0 = y < 0 ? 0 : y;
  const int x1 = x + w > PANEL ? PANEL : x + w;
  const int y1 = y + h > PANEL ? PANEL : y + h;
  for (int py = y0; py < y1; ++py) {
    for (int px = x0; px < x1; ++px) setPx(px, py, playBgWhite(px, py));
  }
}

void restoreBearRegion() {
  const int x = (int)lroundf(bearX) - kBearAnimPad;
  int y = (int)lroundf(bearY) - kBearAnimPad;
  int h = kBearH + kBearAnimPad * 2;
  // Keep the HUD band (y=0..27) intact even if a future frame grows upward.
  if (y < 28) {
    h -= 28 - y;
    y = 28;
  }
  restorePlayBgRect(x, y, kBearW + kBearAnimPad * 2, h);
}

void drawBitmapClippedY(const rootbear_art::Bitmap &bmp, int x, int y, int yMax) {
  for (int ly = 0; ly < bmp.h; ++ly) {
    const int py = y + ly;
    if (py >= yMax) break;
    for (int lx = 0; lx < bmp.w; ++lx) {
      if (bmp.mask && !bitAt(bmp.mask, bmp.stride, lx, ly)) continue;
      setPx(x + lx, py, bitAt(bmp.bits, bmp.stride, lx, ly));
    }
  }
}

bool maskOpaque(const rootbear_art::Bitmap &bmp, int x, int y) {
  if ((unsigned)x >= bmp.w || (unsigned)y >= bmp.h) return false;
  if (bmp.mask && !bitAt(bmp.mask, bmp.stride, x, y)) return false;
  return true;
}

void drawText(const char *text, int x, int y, bool white = false, int scale = 1) {
  int cx = x;
  for (const char *p = text; *p; ++p) {
    const uint8_t *g = kFont[fontIndex(*p)];
    for (int col = 0; col < 5; ++col) {
      for (int row = 0; row < 7; ++row) {
        if (g[col] & (1 << row)) {
          for (int sy = 0; sy < scale; ++sy)
            for (int sx = 0; sx < scale; ++sx) setPx(cx + col * scale + sx, y + row * scale + sy, white);
        }
      }
    }
    cx += 6 * scale;
  }
}

int textWidth(const char *text, int scale = 1) { return (int)strlen(text) * 6 * scale; }

void drawTextCentered(const char *text, int cx, int y, bool white = false, int scale = 1) {
  drawText(text, cx - textWidth(text, scale) / 2, y, white, scale);
}

int glyphIndex(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c == '$') return 10;
  return -1;
}

int drawHudGlyphs(const char *text, int x, int y) {
  for (const char *p = text; *p; ++p) {
    const int gi = glyphIndex(*p);
    if (gi < 0) continue;
    const int srcX = gi * 16;
    for (int ly = 0; ly < 24; ++ly) {
      for (int lx = 0; lx < 16; ++lx) {
        if (rootbear_art::digits.mask &&
            !bitAt(rootbear_art::digits.mask, rootbear_art::digits.stride, srcX + lx, ly))
          continue;
        setPx(x + lx, y + ly, bitAt(rootbear_art::digits.bits, rootbear_art::digits.stride, srcX + lx, ly));
      }
    }
    x += 16;
  }
  return x;
}

void drawHud() {
  char tips[12];
  char time[8];
  snprintf(tips, sizeof(tips), "$%d", score);
  snprintf(time, sizeof(time), "%d", (int)lroundf(timeLeft));
  drawHudGlyphs(tips, 4, kHudY);
  const int tw = 16 * (int)strlen(time);
  drawHudGlyphs(time, 236 - tw, kHudY);
}

float clampf(float v, float a, float b) { return v < a ? a : (v > b ? b : v); }

float easeOutCubic(float t) {
  t = clampf(t, 0, 1);
  const float u = 1.0f - t;
  return 1.0f - u * u * u;
}

float easeInCubic(float t) {
  t = clampf(t, 0, 1);
  return t * t * t;
}

float easeInOutCubic(float t) {
  t = clampf(t, 0, 1);
  return t < 0.5f ? 4 * t * t * t : 1 - powf(-2 * t + 2, 3) / 2;
}

void shuffleOrders(Order *items, int n) {
  Order tmp[14];
  int count = 0;
  for (int i = 0; i < n; ++i) {
    const int pos = random(count + 1);
    for (int j = count; j > pos; --j) tmp[j] = tmp[j - 1];
    tmp[pos] = items[i];
    ++count;
  }
  for (int i = 0; i < n; ++i) items[i] = tmp[i];
}

void buildDeck() {
  Order intro[3];
  Order rest[14];
  memcpy(intro, kIntroDeck, sizeof(intro));
  memcpy(rest, kBeerDeck, sizeof(rest));
  shuffleOrders(intro, 3);
  shuffleOrders(rest, 14);
  deckCount = 0;
  for (int i = 0; i < 3; ++i) deck[deckCount++] = intro[i];
  for (int i = 0; i < 14; ++i) deck[deckCount++] = rest[i];
  deckIndex = 0;
}

Order nextOrder() {
  const Order order = deck[deckIndex++];
  if (deckIndex >= deckCount) deckIndex = 0;
  return order;
}

int glassIdleX() { return kGlassCenterX - glass->mask->w / 2; }

int glassTop() { return kCounterTop - glass->mask->h + 1; }

int volumeY(float volume) {
  const int top = glass->mask->interiorTop;
  const int bot = glass->mask->interiorBottom;
  const float frac = clampf(volume / glass->volume, 0.0f, 1.25f);
  return bot - (int)lroundf(frac * (bot - top));
}

float filledPercent() { return (foamVolume + beerVolume) / glass->volume; }

bool isOverflowed() { return foamVolume + beerVolume >= glass->volume; }

int scoringY() { return volumeY(foamVolume + beerVolume); }

int goalY() { return volumeY(goalVolume); }

bool inRange(int lineBottom, int lineTop, int rangeBottom, int rangeTop) {
  if (lineTop <= rangeTop && rangeBottom <= lineBottom) return true;
  if (rangeBottom <= lineTop && lineBottom <= rangeBottom) return true;
  if (rangeTop <= lineTop && lineBottom <= rangeBottom) return true;
  return false;
}

Grade currentGrade() {
  if (isOverflowed()) return Grade::Fail;
  const int goal = goalY();
  const int line = scoringY();
  const int lineTop = line + kLineRange;
  const int lineBottom = line - kLineRange;
  if (inRange(lineBottom, lineTop, goal - kPerfectScoreRange, goal + kPerfectScoreRange))
    return Grade::Perfect;
  if (inRange(lineBottom, lineTop, goal - kGoodScoreRange, goal + kGoodScoreRange)) return Grade::Good;
  return Grade::Okay;
}

int currentPourScore() {
  switch (currentGrade()) {
    case Grade::Perfect:
      return glass->perfectScore;
    case Grade::Good:
      return glass->goodScore;
    case Grade::Fail:
      return 0;
    default:
      return glass->okayScore;
  }
}

void updateBeer(float dt) {
  foamVolume += openPercent * kMaxBeerFlow * dt * kFoamToBeerRatio;
  if (!overflowed) {
    const float foamLoss = foamVolume * dt / kFoamDecayRate;
    foamVolume -= foamLoss;
    beerVolume += foamLoss / kFoamToBeerRatio;
  }
  if (isOverflowed()) overflowed = true;
}

int outlineLeft(int row) {
  const rootbear_art::Bitmap &outline = *glass->outline;
  if ((unsigned)row >= outline.h) return 0;
  for (int x = 0; x < outline.w; ++x) {
    if (maskOpaque(outline, x, row)) return x;
  }
  const int8_t left = spanAt(glass->mask->left, row);
  return left >= 0 ? left : 0;
}

void measureArmTip() {
  const rootbear_art::Bitmap &arm = rootbear_art::bearArm;
  int maxX = 0;
  int hits[32];
  int n = 0;
  for (int y = 0; y < arm.h; ++y) {
    for (int x = 0; x < arm.w; ++x) {
      if (!maskOpaque(arm, x, y)) continue;
      if (x > maxX) {
        maxX = x;
        n = 0;
      }
      if (x == maxX && n < 32) hits[n++] = y;
    }
  }
  armTipX = maxX;
  armTipY = n ? hits[n / 2] : arm.h / 2;
}

void drawGlassContents() {
  const int gx = (int)lroundf(beerX);
  const int gy = glassTop();
  const int foamSurface = volumeY(foamVolume + beerVolume);
  const int beerSurface = volumeY(beerVolume);
  const bool empty = beerVolume + foamVolume <= 0.001f && !overflowed;

  for (int ly = 0; ly < glass->mask->h; ++ly) {
    const int left = spanAt(glass->mask->left, ly);
    const int right = spanAt(glass->mask->right, ly);
    if (left < 0) continue;
    for (int lx = left; lx <= right; ++lx) {
      const int sx = gx + lx;
      const int sy = gy + ly;
      bool white = true;
      if (overflowed) {
        white = ((sx + sy) & 3) == 0;
      } else if (!empty && ly >= beerSurface) {
        // Dark beer: mostly black with a light dither.
        white = ((sx + sy) & 3) == 0;
      } else if (!empty && ly >= foamSurface) {
        // Light froth: mostly white with a sparse dither so it still reads on glass.
        white = ((sx + sy) & 3) != 0;
      }
      setPx(sx, sy, white);
    }
  }

  if (!empty && !overflowed) {
    for (int ly = foamSurface; ly <= foamSurface + 1; ++ly) {
      if ((unsigned)ly >= glass->mask->h) continue;
      const int left = spanAt(glass->mask->left, ly);
      const int right = spanAt(glass->mask->right, ly);
      if (left < 0) continue;
      for (int lx = left; lx <= right; ++lx) setPx(gx + lx, gy + ly, false);
    }
  }

  drawBitmap(*glass->outline, gx, gy);
  if (overflowed) drawBitmap(*glass->overflow, gx, gy);
  else drawBitmap(*glass->rim, gx, gy);

  const int gRow = goalY();
  const rootbear_art::Bitmap &goalBmp =
      rootbear_art::goalFrames[(millis() / 250) % rootbear_art::goalCount];
  const int goalX = gx + glass->mask->w / 2 - goalBmp.w / 2;
  const int goalTop = gy + gRow - 2;
  drawBitmap(goalBmp, goalX, goalTop);
}

void drawLinePx(int x0, int y0, int x1, int y1, bool white) {
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1;
  int err = dx + dy;
  while (true) {
    setPx(x0, y0, white);
    if (x0 == x1 && y0 == y1) break;
    const int e2 = 2 * err;
    if (e2 >= dy) {
      err += dy;
      x0 += sx;
    }
    if (e2 <= dx) {
      err += dx;
      y0 += sy;
    }
  }
}

void drawThickLimb(int x0, int y0, int x1, int y1) {
  for (int oy = -4; oy <= 4; ++oy) {
    for (int ox = -4; ox <= 4; ++ox) {
      if (ox * ox + oy * oy <= 18) drawLinePx(x0 + ox, y0 + oy, x1 + ox, y1 + oy, false);
    }
  }
  for (int oy = -2; oy <= 2; ++oy) {
    for (int ox = -2; ox <= 2; ++ox) {
      if (ox * ox + oy * oy <= 6) drawLinePx(x0 + ox, y0 + oy, x1 + ox, y1 + oy, true);
    }
  }
}

void drawArm() {
  const int gx = (int)lroundf(beerX);
  const int gRow = goalY();
  const int glassLeft = outlineLeft(gRow);
  const int ax = gx + glassLeft - 1 - armTipX;
  const int ay = (int)lroundf(armY);
  if (ay > 220) return;

  const int shoulderX = (int)lroundf(bearX) + kBearShoulderX;
  const int shoulderY = (int)lroundf(bearY) + kBearShoulderY;
  const int wristX = ax + 7;
  const int wristY = ay + 24;
  drawThickLimb(shoulderX, shoulderY, wristX, wristY);
  drawBitmapClippedY(rootbear_art::bearArm, ax, ay, ay + kArmHandBottom);
}

void drawCounterForeground() {
  for (int y = kItemsTop; y < PANEL; ++y) {
    for (int x = 0; x < PANEL; ++x) {
      if (y >= kCounterTop) {
        setPx(x, y, playBgWhite(x, y));
      } else if (itemRegion(x, y) && (playBgWhite(x, y) || playBgOutline(x, y))) {
        setPx(x, y, playBgWhite(x, y));
      }
    }
  }
}

void drawBear() {
  const rootbear_art::Bitmap *bmp = &rootbear_art::bearNeutral;
  int dx = 0, dy = 0;
  switch (bearState) {
    case BearState::Okay:
      bmp = &rootbear_art::bearMeh;
      break;
    case BearState::Good:
      bmp = &rootbear_art::bearGood;
      dy = (int)lroundf(sinf(bearAnim) * 1.2f);
      break;
    case BearState::Perfect:
      bmp = &rootbear_art::bearPerfect;
      dy = (int)lroundf(sinf(bearAnim) * 1.2f);
      break;
    case BearState::Nervous:
      bmp = &rootbear_art::bearNervous;
      dx = (int)lroundf(sinf(bearAnim));
      break;
    case BearState::VeryNervous:
      bmp = &rootbear_art::bearNervous2;
      dx = (int)lroundf(sinf(bearAnim));
      break;
    case BearState::Rage:
      bmp = &rootbear_art::bearRage;
      dx = random(-6, 7);
      dy = random(-6, 7);
      break;
    default:
      bmp = blinking ? &rootbear_art::bearBlink : &rootbear_art::bearNeutral;
      break;
  }
  drawBitmap(*bmp, (int)lroundf(bearX) + dx, (int)lroundf(bearY) + dy);
}

void drawStreamAndTap() {
  const int tapX = (int)lroundf(kGlassCenterX - kTapSpoutX);
  const int tapY = kTapY;
  const bool glassReady = beerMoveT >= 1 && !beerMoveOut && !transitioning;
  if (glassReady && openPercent > 0.02f && !overflowed) {
    const int sx = kGlassCenterX - rootbear_art::stream.w / 2;
    const int sy0 = tapY + (int)lroundf(kTapSpoutY) + 1;
    const int foamSurface = glassTop() + volumeY(foamVolume + beerVolume);
    int yy = sy0;
    while (yy < foamSurface) {
      drawBitmapClippedY(rootbear_art::stream, sx, yy, foamSurface);
      yy += rootbear_art::stream.h;
    }
  }
  const int tapIndex =
      constrain((int)lroundf(openPercent * (rootbear_art::tapCount - 1)), 0, rootbear_art::tapCount - 1);
  drawBitmap(rootbear_art::tapFrames[tapIndex], tapX, tapY);
}

void fillRect(int x, int y, int w, int h, bool white) {
  for (int py = y; py < y + h; ++py)
    for (int px = x; px < x + w; ++px) setPx(px, py, white);
}

void drawStatus() {
  if (!showingResult) {
    drawTextCentered("PULL STICK", 120, 220, false, 2);
    return;
  }
  fillRect(46, 216, 152, 20, true);
  char line[28];
  const char *grade = "WEAK POUR";
  if (lastGrade == Grade::Perfect) grade = "PERFECT";
  else if (lastGrade == Grade::Good) grade = "CLOSE";
  else if (lastGrade == Grade::Fail) grade = "OVERFLOW";
  snprintf(line, sizeof(line), "%s  +$%d", grade, lastPourScore);
  drawTextCentered(line, 120, 218, false, 2);
}

void drawPlayfield() {
  clearFb(false);
  drawBitmap(rootbear_art::playBg, 0, 0);
  if (perfectSplash) drawBitmap(rootbear_art::perfect, 0, 0);
  else {
    restoreBearRegion();
    drawBear();
    drawArm();
  }
  drawCounterForeground();
  drawGlassContents();
  drawStreamAndTap();
  drawHud();
  drawStatus();
  if (flashOn) {
    for (int y = 0; y < PANEL; ++y)
      for (int x = 0; x < PANEL; ++x) setPx(x, y, true);
  }
}

void present() {
  tft.startWrite();
  tft.setAddrWindow(0, 0, PANEL, PANEL);
  for (int y = 0; y < PANEL; ++y) {
    const uint8_t *row = fb + y * (PANEL / 8);
    for (int x = 0; x < PANEL; ++x) {
      const bool white = (row[x >> 3] & (0x80u >> (x & 7))) != 0;
      scan[x] = white ? ST77XX_WHITE : ST77XX_BLACK;
    }
    tft.writePixels(scan, PANEL);
  }
  tft.endWrite();
}

bool bootDown() { return gpio_get_level(static_cast<gpio_num_t>(kBootPin)) == 0; }

bool stickClickDown() {
  return stickClickReady && gpio_get_level(static_cast<gpio_num_t>(kJoySwPin)) == 0;
}

bool keyDownRaw() { return bootDown() || stickClickDown(); }

int readAxis(int pin) {
  int sum = 0;
  for (int i = 0; i < 4; ++i) sum += analogRead(pin);
  return sum / 4;
}

int joySpanX = 0;
int joySpanY = 0;

void calibrateStick() {
  long sx = 0;
  long sy = 0;
  int minX = 4095, maxX = 0, minY = 4095, maxY = 0;
  for (int i = 0; i < 24; ++i) {
    const int x = readAxis(kJoyXPin);
    const int y = readAxis(kJoyYPin);
    sx += x;
    sy += y;
    if (x < minX) minX = x;
    if (x > maxX) maxX = x;
    if (y < minY) minY = y;
    if (y > maxY) maxY = y;
    delay(2);
  }
  joyCenterX = (int)(sx / 24);
  joyCenterY = (int)(sy / 24);
  joySpanX = maxX - minX;
  joySpanY = maxY - minY;
  // A wired stick sits near mid-scale and stays put at rest. Floating ADC pins wander.
  stickReady = joyCenterX > 900 && joyCenterX < 3200 && joyCenterY > 900 && joyCenterY < 3200 &&
               joySpanX < 220 && joySpanY < 220;
}

void settleStick() {
  for (int attempt = 0; attempt < 5 && !stickReady; ++attempt) {
    delay(40);
    calibrateStick();
  }
}

float stickOpenPercent() {
  if (!stickReady) return 0.0f;
  const int dx = readAxis(kJoyXPin) - joyCenterX;
  const int dy = readAxis(kJoyYPin) - joyCenterY;
  const float mag = sqrtf((float)dx * (float)dx + (float)dy * (float)dy);
  if (mag <= (float)kJoyDead) return 0.0f;
  return clampf((mag - (float)kJoyDead) / (float)kJoySpan, 0.0f, 1.0f);
}

void postKey(KeyEvent event) {
  if (keyQueue != nullptr) xQueueSend(keyQueue, &event, 0);
}

void keyTask(void *arg) {
  (void)arg;
  bool stable = false;
  bool lastRaw = false;
  uint32_t changedAt = 0;
  uint32_t downAt = 0;
  bool longSent = false;

  while (true) {
    const uint32_t now = millis();
    const bool raw = keyDownRaw();
    keyHeld = raw;
    if (raw != lastRaw) {
      lastRaw = raw;
      changedAt = now;
    }
    if (now - changedAt >= kDebounceMs && raw != stable) {
      stable = raw;
      if (stable) {
        downAt = now;
        longSent = false;
        postKey(KeyEvent::Press);
      } else {
        postKey(KeyEvent::Release);
      }
    }
    if (stable && !longSent && now - downAt >= kLongPressMs) {
      longSent = true;
      postKey(KeyEvent::Long);
    }
    vTaskDelay(pdMS_TO_TICKS(5));
  }
}

void configureKeys() {
  gpio_reset_pin(static_cast<gpio_num_t>(kJoyXPin));
  gpio_reset_pin(static_cast<gpio_num_t>(kJoyYPin));
  gpio_reset_pin(static_cast<gpio_num_t>(kJoySwPin));
  gpio_reset_pin(static_cast<gpio_num_t>(kBootPin));
  analogReadResolution(12);
  pinMode(kJoyXPin, INPUT);
  pinMode(kJoyYPin, INPUT);
  pinMode(kJoySwPin, INPUT_PULLUP);
  pinMode(kBootPin, INPUT_PULLUP);
  delay(8);
  // Lab stick click idles high. A leftover active-high key on GPIO3 idles low and would look held.
  stickClickReady = gpio_get_level(static_cast<gpio_num_t>(kJoySwPin)) == 1;
  calibrateStick();
  settleStick();
  keyHeld = keyDownRaw();
  Serial.printf("Root Bear stick: X=%d Y=%d center=%d,%d span=%d,%d ready=%d SW=%d click=%d BOOT=%d\n",
                analogRead(kJoyXPin), analogRead(kJoyYPin), joyCenterX, joyCenterY, joySpanX, joySpanY,
                stickReady ? 1 : 0, gpio_get_level(static_cast<gpio_num_t>(kJoySwPin)),
                stickClickReady ? 1 : 0, bootDown() ? 0 : 1);
}

void loadScores() {
  prefs.begin("rootbear", false);
  beerCount = prefs.getInt("pours", 0);
  for (int i = 0; i < 3; ++i) {
    char keyN[8], keyS[8];
    snprintf(keyN, sizeof(keyN), "n%d", i);
    snprintf(keyS, sizeof(keyS), "s%d", i);
    highs[i].score = prefs.getInt(keyS, highs[i].score);
    if (prefs.isKey(keyN)) {
      String name = prefs.getString(keyN, highs[i].name);
      strncpy(highs[i].name, name.c_str(), sizeof(highs[i].name) - 1);
    }
  }
  prefs.end();
}

void saveScores() {
  prefs.begin("rootbear", false);
  prefs.putInt("pours", beerCount);
  for (int i = 0; i < 3; ++i) {
    char keyN[8], keyS[8];
    snprintf(keyN, sizeof(keyN), "n%d", i);
    snprintf(keyS, sizeof(keyS), "s%d", i);
    prefs.putString(keyN, highs[i].name);
    prefs.putInt(keyS, highs[i].score);
  }
  prefs.end();
}

bool isHighScore(int value) {
  if (value <= 0) return false;
  for (int i = 0; i < 3; ++i)
    if (value > highs[i].score) return true;
  return false;
}

void insertHighScore(int value) {
  ScoreEntry next{"Bear", value};
  for (int i = 0; i < 3; ++i) {
    if (next.score > highs[i].score) {
      ScoreEntry tmp = highs[i];
      highs[i] = next;
      next = tmp;
    }
  }
  saveScores();
}

void startMoveBeer(float from, float to, float dur, bool leaving) {
  beerFrom = from;
  beerTo = to;
  beerMoveT = 0;
  beerMoveDur = dur;
  beerMoveOut = leaving;
  beerX = from;
  transitioning = true;
}

void startMoveBear(float x, float y) {
  bearFromX = bearX;
  bearFromY = bearY;
  bearToX = x;
  bearToY = y;
  bearMoveT = 0;
}

void startMoveArm(float y) {
  armFrom = armY;
  armTo = y;
  armMoveT = 0;
}

float armTargetY() {
  return (float)(glassTop() + goalY() - armTipY);
}

void resetGlass() {
  const Order order = nextOrder();
  glass = glassDef(order.glass);
  goalVolume = order.goal * glass->volume;
  beerVolume = 0;
  foamVolume = 0;
  overflowed = false;
  pourStarted = false;
  openPercent = 0;
  streamTime = 0;
}

void spawnCustomer() {
  resetGlass();
  startMoveBeer(kBeerStartX, (float)glassIdleX(), kEnterTime, false);
  bearX = kBearIdleX;
  bearY = kBearEnterFromY;
  startMoveBear(kBearIdleX, kBearIdleY);
  bearState = BearState::Neutral;
  armY = 230;
  startMoveArm(armTargetY());
}

void beginGame() {
  score = 0;
  beersPoured = 0;
  timeLeft = kTimerDuration;
  timerRunning = false;
  pouring = false;
  showingResult = false;
  perfectSplash = false;
  flashOn = false;
  buildDeck();
  armY = 230;
  spawnCustomer();
  screen = Screen::Game;
}

void startWipe(Screen next) {
  wipeNext = next;
  wipeFrame = 0;
  wipeAt = millis();
  screen = Screen::Wipe;
}

void finishPour() {
  openPercent = 0;
  pouring = false;
  lastGrade = currentGrade();
  lastPourScore = currentPourScore();
  score += lastPourScore;
  showingResult = true;
  resultUntil = millis() / 1000.0f + kResultTime;
  startMoveArm(230);
  perfectSplash = lastGrade == Grade::Perfect;
  if (lastGrade == Grade::Fail) {
    bearState = BearState::Rage;
    flashOn = true;
    flashUntil = millis() + 50;
  } else if (lastGrade == Grade::Perfect) {
    bearState = BearState::Perfect;
  } else if (lastGrade == Grade::Good) {
    bearState = BearState::Good;
  } else {
    bearState = BearState::Okay;
  }
}

void endGame() {
  beerCount += beersPoured;
  saveScores();
  screen = Screen::TimeUp;
  resultUntil = millis() / 1000.0f + 2.0f;
}

void drawMenu() {
  clearFb(false);
  drawBitmap(rootbear_art::menu, 0, 0);
  fillRect(18, 196, 204, 22, false);
  drawTextCentered("CLICK TO START", 120, 204, true, 2);
}

void drawScores() {
  clearFb(false);
  drawBitmap(rootbear_art::scores, 0, 0);
  char line[28];
  for (int i = 0; i < 3; ++i) {
    snprintf(line, sizeof(line), "%d. %s", i + 1, highs[i].name);
    drawTextCentered(line, 120, 18 + i * 36, true, 2);
    snprintf(line, sizeof(line), "$%d", highs[i].score);
    drawHudGlyphs(line, 120 - 8 * (int)strlen(line), 36 + i * 36);
  }
  snprintf(line, sizeof(line), "POURS %d", beerCount);
  drawTextCentered(line, 120, 128, true, 1);
  fillRect(48, 218, 144, 18, false);
  drawTextCentered("CLICK", 120, 222, true, 2);
}

void drawGameOver() {
  clearFb(false);
  drawBitmap(rootbear_art::gameOver, 0, 0);
  char line[20];
  snprintf(line, sizeof(line), "$%d", score);
  drawHudGlyphs(line, 120 - 8 * (int)strlen(line), 198);
  drawTextCentered("CLICK PLAY AGAIN", 120, 224, true, 1);
}

void drawNewHigh() {
  clearFb(false);
  drawBitmap(rootbear_art::newHigh, 0, 0);
  char line[16];
  snprintf(line, sizeof(line), "$%d", score);
  drawHudGlyphs(line, 120 - 8 * (int)strlen(line), 210);
}

void drawTimeUp() {
  clearFb(false);
  drawBitmap(rootbear_art::timesUp, 0, 0);
  char line[16];
  snprintf(line, sizeof(line), "$%d", score);
  drawHudGlyphs(line, 120 - 8 * (int)strlen(line), 208);
}

void updateMoves(float dt) {
  if (beerMoveT < 1) {
    beerMoveT = clampf(beerMoveT + dt / beerMoveDur, 0, 1);
    const float e = beerMoveOut ? easeInCubic(beerMoveT) : easeOutCubic(beerMoveT);
    beerX = beerFrom + (beerTo - beerFrom) * e;
    if (beerMoveT >= 1 && !beerMoveOut) {
      transitioning = false;
      pouring = true;
    }
  }
  if (bearMoveT < 1) {
    bearMoveT = clampf(bearMoveT + dt / 0.5f, 0, 1);
    const float e = easeInOutCubic(bearMoveT);
    bearX = bearFromX + (bearToX - bearFromX) * e;
    bearY = bearFromY + (bearToY - bearFromY) * e;
  }
  if (armMoveT < 1) {
    armMoveT = clampf(armMoveT + dt / 0.5f, 0, 1);
    armY = armFrom + (armTo - armFrom) * easeInOutCubic(armMoveT);
  } else if (!showingResult && !perfectSplash) {
    armY = armTargetY();
  }
}

void handleKey(bool pressedEdge, bool releasedEdge, bool longPress) {
  if (screen == Screen::Menu) {
    if (longPress) startWipe(Screen::Scores);
    else if (releasedEdge) startWipe(Screen::Game);
  } else if (screen == Screen::Scores) {
    if (releasedEdge) startWipe(Screen::Menu);
  } else if (screen == Screen::GameOver) {
    if (longPress) startWipe(Screen::Menu);
    else if (releasedEdge) startWipe(Screen::Game);
  } else if (screen == Screen::NewHigh) {
    if (releasedEdge) {
      insertHighScore(score);
      startWipe(Screen::Menu);
    }
  }
  (void)pressedEdge;
}

void pollKeys() {
  if (keyQueue == nullptr) return;
  KeyEvent event;
  while (xQueueReceive(keyQueue, &event, 0) == pdTRUE) {
    if (event == KeyEvent::Press) handleKey(true, false, false);
    else if (event == KeyEvent::Release) handleKey(false, true, false);
    else if (event == KeyEvent::Long) handleKey(false, false, true);
  }
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  configureKeys();
  randomSeed(micros() ^ (uint32_t)analogRead(kJoyXPin) ^ ((uint32_t)bootDown() << 8));
  loadScores();
  measureArmTip();

  tftSpi.begin(TFT_SCLK, -1, TFT_MOSI, -1);
  tft.init(240, 240, SPI_MODE3);
  tft.setSPISpeed(40000000);
  tft.setRotation(2);
  tft.fillScreen(ST77XX_BLACK);

  keyQueue = xQueueCreate(8, sizeof(KeyEvent));
  xTaskCreate(keyTask, "keys", 3072, nullptr, 4, nullptr);

  lastMs = millis();
  nextBlinkAt = millis() + 800;
  drawMenu();
  present();
  Serial.println("Root Bear native 240x240 ready");
}

void loop() {
  const uint32_t now = millis();
  float dt = (now - lastMs) / 1000.0f;
  if (dt > 0.05f) dt = 0.05f;
  lastMs = now;
  pollKeys();

  if (flashOn && now >= flashUntil) flashOn = false;
  if (now >= nextBlinkAt) {
    blinking = true;
    blinkUntil = now + 90;
    nextBlinkAt = now + random(700, 3200);
  }
  if (blinking && now >= blinkUntil) blinking = false;

  if (screen == Screen::Menu) {
    drawMenu();
    present();
  } else if (screen == Screen::Wipe) {
    clearFb(false);
    if (wipeFrame < rootbear_art::wipeCount) drawBitmap(rootbear_art::wipeFrames[wipeFrame], 0, 0);
    else clearFb(true);
    present();
    if (now - wipeAt >= 70) {
      wipeAt = now;
      ++wipeFrame;
      if (wipeFrame > rootbear_art::wipeCount) {
        if (wipeNext == Screen::Game) beginGame();
        else screen = wipeNext;
      }
    }
  } else if (screen == Screen::Game) {
    updateMoves(dt);
    bearAnim += dt * (bearState == BearState::VeryNervous ? 12.0f : 8.0f);
    streamTime += 10.0f * (1.0f + openPercent);

    if (!transitioning && pouring && !showingResult) {
      // Stick throw is openPercent, same role as the original crank position.
      openPercent = stickOpenPercent();
      if (openPercent > 0.05f) {
        pourStarted = true;
        if (!timerRunning) timerRunning = true;
      }
      if (pourStarted && openPercent <= 0.0f) {
        finishPour();
      } else {
        updateBeer(dt);
        const float fill = filledPercent();
        if (fill > kVeryNervousFill) bearState = BearState::VeryNervous;
        else if (fill > kNervousFill) bearState = BearState::Nervous;
        else bearState = BearState::Neutral;
        if (overflowed) finishPour();
      }
    } else if (!showingResult) {
      openPercent = 0;
      updateBeer(dt * 0.15f);
    }

    if (timerRunning) {
      timeLeft = max(0.0f, timeLeft - dt);
      if (timeLeft <= 0.0f) endGame();
    }

    if (showingResult && (now / 1000.0f) >= resultUntil) {
      showingResult = false;
      perfectSplash = false;
      startMoveBeer(beerX, kBeerEndX, kLeaveTime, true);
      startMoveBear(kBearIdleX - (float)kBearW - kBearExitPad, kBearIdleY);
      beersPoured += 1;
    }
    if (beerMoveOut && beerMoveT >= 1 && screen == Screen::Game) spawnCustomer();

    if (screen == Screen::Game) {
      drawPlayfield();
      present();
    }
  } else if (screen == Screen::TimeUp) {
    drawTimeUp();
    present();
    if ((now / 1000.0f) >= resultUntil) {
      screen = isHighScore(score) ? Screen::NewHigh : Screen::GameOver;
    }
  } else if (screen == Screen::NewHigh) {
    drawNewHigh();
    present();
  } else if (screen == Screen::GameOver) {
    drawGameOver();
    present();
  } else if (screen == Screen::Scores) {
    drawScores();
    present();
  }
}
