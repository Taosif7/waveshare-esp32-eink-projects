// Bunny's Ascent — ESP32-C3 Super Mini + GMT130 ST7789 240x240, 1-bit.
// Exact firmware port of reference/bunny-s-ascent-game.html.
#include "game.h"

#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>
#include <Arduino.h>
#include <Preferences.h>
#include <SPI.h>
#include <driver/gpio.h>
#include <math.h>

namespace {

constexpr int TFT_SCLK = 6, TFT_MOSI = 7, TFT_DC = 4, TFT_RST = 10, TFT_BL = 5;
constexpr int JOY_X = 0, JOY_Y = 1, JOY_SW = 3, BOOT_GPIO = 9;
constexpr int PANEL = 240;

SPIClass spi(FSPI);
Adafruit_ST7789 tft(&spi, -1, TFT_DC, TFT_RST);
Preferences prefs;
BunnyGame game;
uint16_t scan[PANEL];

void present() {
  tft.startWrite();
  tft.setAddrWindow(0, 0, PANEL, PANEL);
  const uint8_t *fb = game.framebuffer();
  for (int y = 0; y < PANEL; y++) {
    const uint8_t *row = fb + y * (PANEL / 8);
    for (int x = 0; x < PANEL; x++) {
      bool white = (row[x >> 3] & (0x80u >> (x & 7))) != 0;
      scan[x] = white ? ST77XX_WHITE : ST77XX_BLACK;
    }
    tft.writePixels(scan, PANEL);
  }
  tft.endWrite();
}

int joyCx = 2048, joyCy = 2048;
bool stickReady = false, clickReady = false;

bool centreDown() {
  return (clickReady && gpio_get_level((gpio_num_t)JOY_SW) == 0) || gpio_get_level((gpio_num_t)BOOT_GPIO) == 0;
}
int readAxis(int p) {
  int s = 0;
  for (int i = 0; i < 4; i++) s += analogRead(p);
  return s / 4;
}
bool stickDeflected() {
  if (!stickReady) return false;
  int dx = readAxis(JOY_X) - joyCx, dy = readAxis(JOY_Y) - joyCy;
  return dx * dx + dy * dy > 280 * 280;
}
void calibrate() {
  long sx = 0, sy = 0;
  int mnx = 4095, mxx = 0, mny = 4095, mxy = 0;
  for (int i = 0; i < 24; i++) {
    int x = readAxis(JOY_X), y = readAxis(JOY_Y);
    sx += x;
    sy += y;
    mnx = min(mnx, x);
    mxx = max(mxx, x);
    mny = min(mny, y);
    mxy = max(mxy, y);
    delay(2);
  }
  joyCx = sx / 24;
  joyCy = sy / 24;
  stickReady = joyCx > 900 && joyCx < 3200 && joyCy > 900 && joyCy < 3200 && (mxx - mnx) < 220 && (mxy - mny) < 220;
  int sw = 0;
  for (int i = 0; i < 8; i++) sw += gpio_get_level((gpio_num_t)JOY_SW);
  clickReady = sw >= 6;
}

float lastAngle = 0;
bool angleValid = false;
float crankDelta() {
  if (!stickReady) return 0;
  int dx = readAxis(JOY_X) - joyCx, dy = readAxis(JOY_Y) - joyCy;
  if (dx * dx + dy * dy < 280 * 280) {
    angleValid = false;
    return 0;
  }
  float a = atan2f((float)dy, (float)dx), d = 0;
  if (angleValid) {
    d = a - lastAngle;
    while (d > (float)M_PI) d -= 2 * (float)M_PI;
    while (d < -(float)M_PI) d += 2 * (float)M_PI;
  }
  lastAngle = a;
  angleValid = true;
  return d;
}

bool centreEdge() {
  static bool prev = false;
  static uint32_t at = 0;
  bool now = centreDown();
  bool e = false;
  if (now && !prev && millis() - at > 60) {
    e = true;
    at = millis();
  }
  prev = now;
  return e;
}

void drawTestPattern() {
  Display240 d;
  d.clear(0);
  d.drawRect(0, 0, 240, 240, 1);
  d.drawLine(0, 0, 239, 239, 1);
  d.drawLine(239, 0, 0, 239, 1);
  d.drawCircle(120, 120, 60, 1);
  d.fillCircle(120, 120, 4, 1);
  d.drawCenteredText(120, 16, "BUNNY'S ASCENT TEST", 1, 1);
  d.drawCenteredText(120, 32, "ABCDEFGHIJKLM", 1, 2);
  d.drawCenteredText(120, 50, "NOPQRSTUVWXYZ", 1, 2);
  d.drawCenteredText(120, 68, "0123456789", 1, 2);
  for (int i = 0; i < 5; i++) d.ditherFillRect(20 + i * 42, 190, 40, 18, 0.15f + i * 0.2f);
  d.drawCenteredText(120, 216, "RELEASE BOOT", 1, 1);
  memcpy(game.disp.fb, d.fb, 7200);
  present();
}

}  // namespace

void setup() {
  Serial.begin(115200);
  delay(200);
  pinMode(TFT_BL, OUTPUT);
  digitalWrite(TFT_BL, HIGH);
  pinMode(JOY_SW, INPUT_PULLUP);
  pinMode(BOOT_GPIO, INPUT_PULLUP);
  analogReadResolution(12);

  spi.begin(TFT_SCLK, -1, TFT_MOSI, -1);
  tft.init(240, 240, SPI_MODE3);
  tft.setSPISpeed(40000000);
  tft.setRotation(2);
  tft.fillScreen(ST77XX_BLACK);

  prefs.begin("bunny", false);
  float best = prefs.getFloat("best", 0);
  calibrate();

  if (gpio_get_level((gpio_num_t)BOOT_GPIO) == 0) {
    drawTestPattern();
    while (gpio_get_level((gpio_num_t)BOOT_GPIO) == 0) delay(20);
    delay(300);
  }

  uint32_t seed = (uint32_t)micros() ^ ((uint32_t)analogRead(JOY_X) << 8) ^ (uint32_t)analogRead(JOY_Y);
  game.begin(seed ? seed : 1);
  game.setBest(best);
  present();
  Serial.println("Bunny's Ascent ready");
}

void loop() {
  float crank = crankDelta();
  bool centre = centreEdge();
  bool skip = stickDeflected() && game.state == BunnyState::Intro;
  int hold = 0;
  if (stickReady) {
    int dy = readAxis(JOY_Y) - joyCy;
    int dx = readAxis(JOY_X) - joyCx;
    if (dx * dx + dy * dy > 900 * 900 && abs(dy) > abs(dx) * 2) hold = dy < 0 ? 1 : -1;
  }
  game.step((float)millis(), crank, hold, centre, skip);
  present();
  static float savedBest = 0;
  if (game.best > savedBest + 0.05f) {
    savedBest = game.best;
    prefs.putFloat("best", savedBest);
  }
  delay(1);
}
