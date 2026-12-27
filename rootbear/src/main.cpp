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
constexpr int kKeyPin = 3;  // External key to GND, active-low, same as the first port.
constexpr int kBootPin = 9;

constexpr int SRC_W = 400;
constexpr int SRC_H = 240;
constexpr int PANEL = 240;
constexpr int VIEW_W = 240;
constexpr int VIEW_H = 144;
constexpr int VIEW_Y = 48;
constexpr int HUD_BOT_Y = VIEW_Y + VIEW_H;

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
constexpr float kBeerStartX = 500.0f;
constexpr float kBeerIdleX = 283.0f;
constexpr float kBeerEndX = -200.0f;
constexpr float kBeerY = 151.0f;
constexpr float kBearIdleX = 100.0f;
constexpr float kBearIdleY = 120.0f;
constexpr uint32_t kDebounceMs = 25;
constexpr uint32_t kLongPressMs = 800;
constexpr float kTapRampPerSec = 2.4f;

const uint8_t kBayer8[8][8] = {
    {0, 32, 8, 40, 2, 34, 10, 42},  {48, 16, 56, 24, 50, 18, 58, 26},
    {12, 44, 4, 36, 14, 46, 6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
    {3, 35, 11, 43, 1, 33, 9, 41},  {51, 19, 59, 27, 49, 17, 57, 25},
    {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21}};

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

uint8_t fb[SRC_W * SRC_H / 8];
uint16_t scan[VIEW_W];

enum class Screen : uint8_t { Menu, Wipe, Game, TimeUp, GameOver, Scores, NewHigh };
enum class Grade : uint8_t { Perfect, Good, Okay, Fail };
enum class BearState : uint8_t { Neutral, Okay, Good, Perfect, Nervous, VeryNervous, Rage };
enum class GlassId : uint8_t { Pint, Highball, Shot, Pitcher };

struct GlassDef {
  GlassId id;
  const char *name;
  const rootbear_art::Bitmap *white;
  const rootbear_art::Bitmap *outline;
  const rootbear_art::Bitmap *rim;
  const rootbear_art::Bitmap *overflow;
  float volume;
  int height;
  int top;
  int perfectScore;
  int goodScore;
  int okayScore;
};

struct Order {
  GlassId glass;
  float goal;
};

const GlassDef kPint = {GlassId::Pint, "Pint", &rootbear_art::pintWhite, &rootbear_art::pintOutline,
                        &rootbear_art::pintRim, &rootbear_art::pintOverflow, 1.0f, 113, 52, 7, 4, 1};
const GlassDef kHighball = {GlassId::Highball, "Highball", &rootbear_art::highballWhite,
                            &rootbear_art::highballOutline, &rootbear_art::highballRim,
                            &rootbear_art::highballOverflow, 0.5f, 137, 27, 7, 4, 1};
const GlassDef kShot = {GlassId::Shot, "Shot", &rootbear_art::shotWhite, &rootbear_art::shotOutline,
                        &rootbear_art::shotRim, &rootbear_art::shotOverflow, 0.25f, 68, 97, 6, 3, 1};
const GlassDef kPitcher = {GlassId::Pitcher, "Pitcher", &rootbear_art::pitcherWhite,
                           &rootbear_art::pitcherOutline, &rootbear_art::pitcherRim,
                           &rootbear_art::pitcherOverflow, 2.0f, 138, 27, 8, 5, 1};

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
bool keyIgnored = false;

uint32_t lastMs = 0;
float menuTime = 0;
float bubble1Y = 120;
float bubble2Y = 120;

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
float beerTo = kBeerIdleX;
float beerMoveT = 1;
float beerMoveDur = kEnterTime;
bool beerMoveOut = false;
float bearX = kBearIdleX;
float bearY = kBearIdleY + 200;
float bearFromX = kBearIdleX;
float bearFromY = kBearIdleY + 200;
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

void setPx(int x, int y, bool white) {
  if ((unsigned)x >= SRC_W || (unsigned)y >= SRC_H) return;
  const uint32_t i = (uint32_t)y * SRC_W + x;
  const uint8_t mask = (uint8_t)(0x80u >> (i & 7));
  if (white) fb[i >> 3] |= mask;
  else fb[i >> 3] &= (uint8_t)~mask;
}

bool getPx(int x, int y) {
  if ((unsigned)x >= SRC_W || (unsigned)y >= SRC_H) return false;
  const uint32_t i = (uint32_t)y * SRC_W + x;
  return (fb[i >> 3] & (0x80u >> (i & 7))) != 0;
}

void clearFb(bool white) { memset(fb, white ? 0xFF : 0x00, sizeof(fb)); }

void drawBitmap(const rootbear_art::Bitmap &bmp, int cx, int cy, int dx = 0, int dy = 0,
                bool fillBlack = false) {
  const int left = cx - bmp.canvasW / 2 + bmp.left + dx;
  const int top = cy - bmp.canvasH / 2 + bmp.top + dy;
  for (int y = 0; y < bmp.h; ++y) {
    for (int x = 0; x < bmp.w; ++x) {
      if (bmp.mask && !bitAt(bmp.mask, bmp.stride, x, y)) continue;
      const bool white = bitAt(bmp.bits, bmp.stride, x, y);
      if (fillBlack) setPx(left + x, top + y, false);
      else setPx(left + x, top + y, white);
    }
  }
}

void drawBitmapTopLeft(const rootbear_art::Bitmap &bmp, int x, int y) {
  drawBitmap(bmp, x + bmp.canvasW / 2, y + bmp.canvasH / 2);
}

bool maskAt(const rootbear_art::Bitmap &bmp, int lx, int ly) {
  const int x = lx - bmp.left;
  const int y = ly - bmp.top;
  if ((unsigned)x >= bmp.w || (unsigned)y >= bmp.h) return false;
  if (bmp.mask && !bitAt(bmp.mask, bmp.stride, x, y)) return false;
  return bitAt(bmp.bits, bmp.stride, x, y);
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

int volumeY(float volume) {
  return (int)floorf(glass->top + glass->height - volume / glass->volume * glass->height);
}

float filledPercent() { return (foamVolume + beerVolume) / glass->volume; }

bool isOverflowed() { return foamVolume + beerVolume >= glass->volume; }

int scoringY() { return volumeY(beerVolume + foamVolume / kFoamToBeerRatio); }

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

void drawGlass() {
  const int cx = (int)lroundf(beerX);
  const int cy = (int)kBeerY;
  const int left = cx - glass->white->canvasW / 2;
  const int top = cy - glass->white->canvasH / 2;
  const int foamY = volumeY(foamVolume + beerVolume);
  const int beerY = volumeY(beerVolume);
  const int gY = goalY();

  for (int ly = 0; ly < glass->white->canvasH; ++ly) {
    for (int lx = 0; lx < glass->white->canvasW; ++lx) {
      if (!maskAt(*glass->white, lx, ly)) continue;
      bool white = true;
      if (ly >= foamY && ly < beerY) {
        white = ly > foamY + 1 ? true : kBayer8[ly & 7][lx & 7] > 10;
      } else if (ly >= beerY) {
        white = ly < beerY + 2 ? kBayer8[ly & 7][lx & 7] > 40 : false;
      }
      setPx(left + lx, top + ly, white);
    }
  }

  drawBitmap(*glass->outline, cx, cy, 0, 0, true);

  const int lineH = 7;
  const rootbear_art::Bitmap &goalBmp =
      rootbear_art::goalFrames[(millis() / 250) % rootbear_art::goalCount];
  for (int y = 0; y < lineH; ++y) {
    for (int x = 0; x < goalBmp.w; ++x) {
      if (goalBmp.mask && !bitAt(goalBmp.mask, goalBmp.stride, x, 0)) continue;
      const bool dotted = bitAt(goalBmp.bits, goalBmp.stride, x, 0);
      const int py = top + gY - lineH / 2 + y;
      if (!dotted) setPx(left + goalBmp.left + x, py, false);
      else if (y == 0 || y == lineH - 1) setPx(left + goalBmp.left + x, py, true);
    }
  }

  if (openPercent > 0.02f) {
    const float width = 0.1f + openPercent * 14.9f;
    const float amp = 1.0f + openPercent * 4.0f;
    const int x0 = left + glass->white->canvasW / 2;
    const int y0 = top + 18;
    const int y1 = top + foamY;
    for (int y = y0; y <= y1; ++y) {
      const float wave = sinf((y + streamTime) * 0.18f) * amp;
      const int cxStream = x0 + (int)lroundf(wave);
      const int half = max(2, (int)lroundf(width * 0.5f));
      for (int x = cxStream - half; x <= cxStream + half; ++x) setPx(x, y, false);
      setPx(cxStream - half - 1, y, true);
      setPx(cxStream + half + 1, y, true);
    }
  }

  drawBitmap(*glass->rim, cx, cy, 0, 0, true);
  if (overflowed) drawBitmap(*glass->overflow, cx, cy);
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
      dx = random(-10, 11);
      dy = random(-10, 11);
      break;
    default:
      bmp = blinking ? &rootbear_art::bearBlink : &rootbear_art::bearNeutral;
      break;
  }
  drawBitmap(*bmp, (int)lroundf(bearX), (int)lroundf(bearY), dx, dy);
}

void drawPlayfield() {
  clearFb(false);
  drawBitmap(rootbear_art::background, 200, 120);
  drawBitmap(rootbear_art::counter, 200, 120);
  drawBear();
  drawBitmap(rootbear_art::arm, 200, (int)lroundf(armY));
  drawGlass();
  drawBitmap(rootbear_art::counterItems, 200, 120);
  const int crankIndex = constrain((int)lroundf(openPercent * (rootbear_art::crankCount - 1)), 0,
                                   rootbear_art::crankCount - 1);
  drawBitmap(rootbear_art::crankFrames[crankIndex], 200, 120);
  drawBitmap(rootbear_art::label, 200, 120);

  if (perfectSplash) drawBitmap(rootbear_art::perfectPour, 200, 120);
  if (flashOn) {
    for (int i = 0; i < SRC_W * SRC_H; ++i) setPx(i % SRC_W, i / SRC_W, true);
  }
}

void drawPanelText(const char *text, int x, int y, uint16_t color, uint8_t size) {
  tft.setTextWrap(false);
  tft.setTextColor(color);
  tft.setTextSize(size);
  tft.setCursor(x, y);
  tft.print(text);
}

void drawPanelTextCentered(const char *text, int cx, int y, uint16_t color, uint8_t size) {
  const int w = (int)strlen(text) * 6 * size;
  drawPanelText(text, cx - w / 2, y, color, size);
}

void present() {
  tft.fillRect(0, 0, PANEL, VIEW_Y, ST77XX_BLACK);
  tft.fillRect(0, HUD_BOT_Y, PANEL, PANEL - HUD_BOT_Y, ST77XX_BLACK);
  tft.startWrite();
  for (int y = 0; y < VIEW_H; ++y) {
    const int sy0 = y * SRC_H / VIEW_H;
    const int sy1 = (y + 1) * SRC_H / VIEW_H;
    for (int x = 0; x < VIEW_W; ++x) {
      const int sx0 = x * SRC_W / VIEW_W;
      const int sx1 = (x + 1) * SRC_W / VIEW_W;
      int white = 0;
      int total = 0;
      for (int sy = sy0; sy < sy1; ++sy) {
        for (int sx = sx0; sx < sx1; ++sx) {
          white += getPx(sx, sy) ? 1 : 0;
          ++total;
        }
      }
      const uint8_t v = (uint8_t)(white * 255 / max(1, total));
      scan[x] = tft.color565(v, v, v);
    }
    tft.setAddrWindow(0, VIEW_Y + y, VIEW_W, 1);
    tft.writePixels(scan, VIEW_W);
  }
  tft.endWrite();
}

void presentChrome() {
  char line[24];
  if (flashOn) {
    tft.fillScreen(ST77XX_WHITE);
    return;
  }

  if (screen == Screen::Menu) {
    drawPanelTextCentered("ROOT BEAR", 120, 8, ST77XX_WHITE, 2);
    drawPanelTextCentered("TAP KEY TO START", 120, HUD_BOT_Y + 8, ST77XX_WHITE, 2);
    drawPanelTextCentered("HOLD FOR SCORES", 120, HUD_BOT_Y + 28, tft.color565(180, 180, 180), 1);
  } else if (screen == Screen::Game) {
    snprintf(line, sizeof(line), "$%d", score);
    drawPanelText("TIPS", 8, 6, tft.color565(255, 210, 64), 1);
    drawPanelText(line, 8, 18, ST77XX_WHITE, 3);

    snprintf(line, sizeof(line), "%d", (int)lroundf(timeLeft));
    const uint16_t timeColor =
        timeLeft <= 10.0f ? tft.color565(255, 72, 48) : ST77XX_WHITE;
    drawPanelText("TIME", 168, 6, tft.color565(120, 200, 255), 1);
    const int tw = (int)strlen(line) * 6 * 4;
    drawPanelText(line, 232 - tw, 16, timeColor, 4);

    if (showingResult) {
      const char *grade = "WEAK POUR";
      if (lastGrade == Grade::Perfect) grade = "PERFECT!";
      else if (lastGrade == Grade::Good) grade = "CLOSE ENOUGH";
      else if (lastGrade == Grade::Fail) grade = "OVERFLOW";
      drawPanelTextCentered(grade, 120, HUD_BOT_Y + 6, ST77XX_WHITE, 2);
      snprintf(line, sizeof(line), "+$%d", lastPourScore);
      drawPanelTextCentered(line, 120, HUD_BOT_Y + 28, tft.color565(255, 210, 64), 2);
    } else {
      drawPanelTextCentered("HOLD KEY TO POUR", 120, HUD_BOT_Y + 16, ST77XX_WHITE, 2);
    }
  } else if (screen == Screen::TimeUp) {
    drawPanelTextCentered("TIME'S UP", 120, 12, ST77XX_WHITE, 3);
    snprintf(line, sizeof(line), "SCORE $%d", score);
    drawPanelTextCentered(line, 120, HUD_BOT_Y + 14, tft.color565(255, 210, 64), 2);
  } else if (screen == Screen::Scores) {
    drawPanelTextCentered("HIGH SCORES", 120, 10, ST77XX_WHITE, 2);
    snprintf(line, sizeof(line), "POURS %d", beerCount);
    drawPanelTextCentered(line, 120, HUD_BOT_Y + 8, ST77XX_WHITE, 2);
    drawPanelTextCentered("TAP KEY FOR MENU", 120, HUD_BOT_Y + 28, tft.color565(180, 180, 180), 1);
  } else if (screen == Screen::GameOver) {
    snprintf(line, sizeof(line), "SCORE $%d", score);
    drawPanelTextCentered(line, 120, 12, ST77XX_WHITE, 2);
    drawPanelTextCentered("TAP: PLAY AGAIN", 120, HUD_BOT_Y + 8, ST77XX_WHITE, 2);
    drawPanelTextCentered("HOLD: MENU", 120, HUD_BOT_Y + 28, tft.color565(180, 180, 180), 1);
  } else if (screen == Screen::NewHigh) {
    drawPanelTextCentered("NEW HIGH SCORE", 120, 10, tft.color565(255, 210, 64), 2);
    snprintf(line, sizeof(line), "$%d", score);
    drawPanelTextCentered(line, 120, HUD_BOT_Y + 10, ST77XX_WHITE, 3);
  }
}

bool bootDown() { return gpio_get_level(static_cast<gpio_num_t>(kBootPin)) == 0; }

bool gpio3Down() { return gpio_get_level(static_cast<gpio_num_t>(kKeyPin)) == 0; }

bool keyDownRaw() {
  const bool ext = gpio3Down();
  if (!ext) {
    if (keyIgnored) Serial.println("GPIO3 key opened; key enabled");
    keyIgnored = false;
  }
  return bootDown() || (!keyIgnored && ext);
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
  gpio_reset_pin(static_cast<gpio_num_t>(kKeyPin));
  gpio_reset_pin(static_cast<gpio_num_t>(kBootPin));
  pinMode(kKeyPin, INPUT_PULLUP);
  pinMode(kBootPin, INPUT_PULLUP);
  delay(15);
  keyIgnored = gpio3Down();
  if (keyIgnored) Serial.println("GPIO3 is low at boot; ignoring it until it opens");
  keyHeld = keyDownRaw();
  Serial.printf("Root Bear keys: GPIO3=%d BOOT=%d (GPIO3 active-low, BOOT backup)\n",
                gpio3Down() ? 0 : 1, bootDown() ? 0 : 1);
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
  startMoveBeer(kBeerStartX, kBeerIdleX, kEnterTime, false);
  bearX = kBearIdleX;
  bearY = kBearIdleY + 200;
  startMoveBear(kBearIdleX, kBearIdleY);
  bearState = BearState::Neutral;
  const float worldGoal = kBeerY + goalY() - 13;
  startMoveArm(worldGoal - 13);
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
  armY = 240;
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
  startMoveArm(400);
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
  clearFb(true);
  drawBitmap(rootbear_art::mainMenu, 200, 120);
  drawBitmap(rootbear_art::menuBubble1, 200, (int)lroundf(bubble1Y));
  drawBitmap(rootbear_art::menuBubble2, 200, (int)lroundf(bubble2Y));
  drawBitmap(rootbear_art::highScoreButton, 340, 225);
}

void drawScores() {
  clearFb(false);
  drawBitmap(rootbear_art::allHighScores, 200, 120);
  char line[28];
  for (int i = 0; i < 3; ++i) {
    snprintf(line, sizeof(line), "%s  $%d", highs[i].name, highs[i].score);
    drawTextCentered(line, 200, 70 + i * 28, true, 3);
  }
}

void drawGameOver() {
  clearFb(true);
  drawBitmap(rootbear_art::gameOver, 200, 120);
}

void drawNewHigh() {
  clearFb(true);
  drawBitmap(rootbear_art::newHighScore, 200, 120);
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
  randomSeed(micros() ^ (uint32_t)gpio3Down() ^ ((uint32_t)bootDown() << 8));
  loadScores();

  tftSpi.begin(TFT_SCLK, -1, TFT_MOSI, -1);
  tft.init(240, 240, SPI_MODE3);
  tft.setSPISpeed(8000000);
  tft.setRotation(2);
  tft.fillScreen(ST77XX_BLACK);

  keyQueue = xQueueCreate(8, sizeof(KeyEvent));
  xTaskCreate(keyTask, "keys", 3072, nullptr, 4, nullptr);

  lastMs = millis();
  nextBlinkAt = millis() + 800;
  drawMenu();
  present();
  presentChrome();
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
    menuTime += dt * 6.0f;
    bubble1Y = 120 + sinf(menuTime) * 2.0f;
    bubble2Y = 120 + sinf(menuTime + 10) * 1.2f;
    drawMenu();
    present();
    presentChrome();
  } else if (screen == Screen::Wipe) {
    clearFb(false);
    if (wipeFrame < rootbear_art::wipeCount) drawBitmap(rootbear_art::wipeFrames[wipeFrame], 200, 120);
    present();
    presentChrome();
    if (now - wipeAt >= 40) {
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
      if (keyHeld) openPercent = clampf(openPercent + dt * kTapRampPerSec, 0.0f, 1.0f);
      else openPercent = 0.0f;
      if (!timerRunning && openPercent > 0.05f) timerRunning = true;
      if (openPercent > 0.05f) pourStarted = true;
      updateBeer(dt);
      const float fill = filledPercent();
      if (fill > kVeryNervousFill) bearState = BearState::VeryNervous;
      else if (fill > kNervousFill) bearState = BearState::Nervous;
      else bearState = BearState::Neutral;
      if ((pourStarted && !keyHeld) || overflowed) finishPour();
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
      startMoveBear(kBearIdleX - 200, kBearIdleY);
      beersPoured += 1;
    }
    if (beerMoveOut && beerMoveT >= 1 && screen == Screen::Game) spawnCustomer();

    if (screen == Screen::Game) {
      drawPlayfield();
      present();
      presentChrome();
    }
  } else if (screen == Screen::TimeUp) {
    clearFb(false);
    drawBitmap(rootbear_art::timeUp, 200, 120);
    present();
    presentChrome();
    if ((now / 1000.0f) >= resultUntil) {
      screen = isHighScore(score) ? Screen::NewHigh : Screen::GameOver;
    }
  } else if (screen == Screen::NewHigh) {
    drawNewHigh();
    present();
    presentChrome();
  } else if (screen == Screen::GameOver) {
    drawGameOver();
    present();
    presentChrome();
  } else if (screen == Screen::Scores) {
    drawScores();
    present();
    presentChrome();
  }

  delay(8);
}
