#pragma once
#include <math.h>
#include <stdint.h>
#include <stddef.h>

// Node/V8 Math.hypot for two arguments: scale by the larger abs value, then sqrt.
inline double jsHypot(double x, double y) {
  x = fabs(x);
  y = fabs(y);
  double m = x > y ? x : y;
  if (m == 0.0) return 0.0;
  if (!isfinite(m)) return m;
  x /= m;
  y /= m;
  return m * sqrt(x * x + y * y);
}

// 240x240 1-bit framebuffer matching the HTML Display240 engine.
struct Display240 {
  static constexpr int W = 240;
  static constexpr int H = 240;
  static constexpr int STRIDE = 30;
  uint8_t fb[7200];

  void clear(int c);
  void invert();
  void setPixel(int x, int y, int c);
  int getPixel(int x, int y) const;
  void fillRect(int x, int y, int w, int h, int c, float tone = 1.f);
  void drawRect(int x, int y, int w, int h, int c, float tone = 1.f);
  void ditherFillRect(int x, int y, int w, int h, float tone);
  void drawLine(int x0, int y0, int x1, int y1, int c, float tone = 1.f);
  void drawThickLine(int x0, int y0, int x1, int y1, int c, int thick, float tone = 1.f);
  void drawCircle(int cx, int cy, int r, int c, float tone = 1.f);
  void fillCircle(int cx, int cy, float r, int c, float tone = 1.f);
  void ditherFillCircle(int cx, int cy, int r, float tone);
  void ditherGradientCircle(int cx, int cy, int r, float maxTone);
  void ditherGradientRect(int x, int y, int w, int h, int cx, int cy, int r, float base, float peak);
  void ditherStonePool(int cx, int cy, int rx, int ry, int tx, int ty, int scrollX, int scrollY);
  void drawLimb(double x0, double y0, double x1, double y1, double width, int c, float tone = 1.f);
  void drawTaperedLimb(double x0, double y0, double x1, double y1, double w0, double w1, int c, float tone = 1.f);
  void fillEllipse(float cx, float cy, float rx, float ry, int c, float tone = 1.f);
  void drawEllipseArc(double cx, double cy, double rx, double ry, double a0, double a1, int c, float thick, float tone = 1.f);
  void fillTriangle(float x0, float y0, float x1, float y1, float x2, float y2, int c, float tone = 1.f);
  void drawBitmap(int x, int y, const uint8_t *bmp, int w, int h, int c, const uint8_t *mask, float tone = 1.f);
  void drawBitmapRegion(int x, int y, const uint8_t *bmp, int w, int h, int srcY, int rows, int c,
                        const uint8_t *mask, float tone = 1.f);
  void drawBitmapScaled(int x, int y, const uint8_t *bmp, int w, int h, int dw, int dh, int c,
                        const uint8_t *mask, float tone = 1.f);
  int textWidth(const char *str, int scale = 1) const;
  void drawText(int x, int y, const char *str, int c, int scale = 1, float tone = 1.f);
  void drawCenteredText(int cx, int y, const char *str, int c, int scale = 1, float tone = 1.f);
  void plot(float x, float y, int c);
  void tonePlot(float x, float y, int c, float tone);

 private:
  void hline(float x, float y, float w, int c, float tone);
  float *poolBase_ = nullptr;
  int poolKeyCx_ = 0x7fffffff, poolKeyCy_ = 0, poolKeyRx_ = 0, poolKeyRy_ = 0, poolKeyTx_ = 0, poolKeyTy_ = 0;
};
