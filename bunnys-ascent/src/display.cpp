#include "display.h"
#include "assets.h"

#include <math.h>
#include <stdlib.h>
#include <string.h>

namespace {

const uint8_t BAYER[4][4] = {{0, 8, 2, 10}, {12, 4, 14, 6}, {3, 11, 1, 9}, {15, 7, 13, 5}};
const uint8_t BAYER8[8][8] = {
    {0, 32, 8, 40, 2, 34, 10, 42}, {48, 16, 56, 24, 50, 18, 58, 26},
    {12, 44, 4, 36, 14, 46, 6, 38}, {60, 28, 52, 20, 62, 30, 54, 22},
    {3, 35, 11, 43, 1, 33, 9, 41}, {51, 19, 59, 27, 49, 17, 57, 25},
    {15, 47, 7, 39, 13, 45, 5, 37}, {63, 31, 55, 23, 61, 29, 53, 21}};

int i32(float v) { return (int)v; }  // JS ToInt32 / `|0` toward 0 for finite values in range
int jsRound(double v) { return (int)floor(v + 0.5); }  // JS Math.round: half toward +inf
int imul(int a, int b) { return (int)((uint32_t)a * (uint32_t)b); }
uint32_t u32(int v) { return (uint32_t)v; }

}  // namespace

void Display240::plot(float xf, float yf, int c) {
  int x = i32(xf), y = i32(yf);
  if ((unsigned)x >= W || (unsigned)y >= H) return;
  int i = y * STRIDE + (x >> 3), m = 0x80 >> (x & 7);
  if (c) fb[i] |= (uint8_t)m;
  else fb[i] &= (uint8_t)~m;
}

void Display240::tonePlot(float xf, float yf, int c, float tone) {
  int x = i32(xf), y = i32(yf);
  if (tone >= 1.f) {
    plot((float)x, (float)y, c);
    return;
  }
  if (tone * 16.f > BAYER[y & 3][x & 3]) plot((float)x, (float)y, c);
}

void Display240::setPixel(int x, int y, int c) { plot((float)x, (float)y, c); }

int Display240::getPixel(int x, int y) const {
  if ((unsigned)x >= W || (unsigned)y >= H) return 0;
  return (fb[y * STRIDE + (x >> 3)] >> (7 - (x & 7))) & 1;
}

void Display240::clear(int c) { memset(fb, c ? 255 : 0, sizeof(fb)); }

void Display240::invert() {
  for (int i = 0; i < 7200; i++) fb[i] ^= 0xFF;
}

void Display240::hline(float x, float y, float w, int c, float tone) {
  int wi = i32(w);
  for (int i = 0; i < wi; i++) tonePlot(x + i, y, c, tone);
}

void Display240::fillRect(int x, int y, int w, int h, int c, float tone) {
  x = i32((float)x);
  y = i32((float)y);
  w = i32((float)w);
  h = i32((float)h);
  for (int j = 0; j < h; j++) hline(x, y + j, w, c, tone);
}

void Display240::drawRect(int x, int y, int w, int h, int c, float tone) {
  hline(x, y, w, c, tone);
  hline(x, y + h - 1, w, c, tone);
  for (int j = 0; j < h; j++) {
    tonePlot(x, y + j, c, tone);
    tonePlot(x + w - 1, y + j, c, tone);
  }
}

void Display240::ditherFillRect(int x, int y, int w, int h, float tone) {
  x = i32((float)x);
  y = i32((float)y);
  w = i32((float)w);
  h = i32((float)h);
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      int px = x + i, py = y + j;
      plot(px, py, (tone * 16.f > BAYER[py & 3][px & 3]) ? 1 : 0);
    }
}

void Display240::drawLine(int x0, int y0, int x1, int y1, int c, float tone) {
  x0 = i32((float)x0);
  y0 = i32((float)y0);
  x1 = i32((float)x1);
  y1 = i32((float)y1);
  int dx = abs(x1 - x0), sx = x0 < x1 ? 1 : -1;
  int dy = -abs(y1 - y0), sy = y0 < y1 ? 1 : -1, err = dx + dy;
  for (;;) {
    tonePlot(x0, y0, c, tone);
    if (x0 == x1 && y0 == y1) break;
    int e2 = 2 * err;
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

void Display240::drawThickLine(int x0, int y0, int x1, int y1, int c, int thick, float tone) {
  int r = thick / 2;
  for (int o = -r; o <= r; o++) drawLine(x0, y0 + o, x1, y1 + o, c, tone);
}

void Display240::drawCircle(int cx, int cy, int r, int c, float tone) {
  cx = i32((float)cx);
  cy = i32((float)cy);
  r = i32((float)r);
  int x = r, y = 0, err = 1 - r;
  while (x >= y) {
    int pts[8][2] = {{cx + x, cy + y}, {cx + y, cy + x}, {cx - y, cy + x}, {cx - x, cy + y},
                     {cx - x, cy - y}, {cx - y, cy - x}, {cx + y, cy - x}, {cx + x, cy - y}};
    for (int i = 0; i < 8; i++) tonePlot(pts[i][0], pts[i][1], c, tone);
    y++;
    if (err < 0) err += 2 * y + 1;
    else {
      x--;
      err += 2 * (y - x) + 1;
    }
  }
}

void Display240::fillCircle(int cx, int cy, float r, int c, float tone) {
  cx = i32((float)cx);
  cy = i32((float)cy);
  int rr = i32(r);
  for (int y = -rr; y <= rr; y++) {
    int w = (int)floorf(sqrtf((float)(rr * rr - y * y)));
    hline(cx - w, cy + y, 2 * w + 1, c, tone);
  }
}

void Display240::ditherFillCircle(int cx, int cy, int r, float tone) {
  cx = i32((float)cx);
  cy = i32((float)cy);
  r = i32((float)r);
  for (int y = -r; y <= r; y++) {
    int w = (int)floorf(sqrtf((float)(r * r - y * y)));
    for (int x = -w; x <= w; x++) {
      int px = cx + x, py = cy + y;
      plot(px, py, (tone * 16.f > BAYER[py & 3][px & 3]) ? 1 : 0);
    }
  }
}

void Display240::ditherGradientCircle(int cx, int cy, int r, float maxTone) {
  cx = i32((float)cx);
  cy = i32((float)cy);
  r = i32((float)r);
  if (r <= 0) return;
  for (int y = -r; y <= r; y++)
    for (int x = -r; x <= r; x++) {
      float d = sqrtf((float)(x * x + y * y)) / (float)r;
      if (d >= 1.f) continue;
      float tone = maxTone * (1.f - d) * (1.f - d);
      if (tone < 0.05f) continue;
      int hn = imul(cx + x, 374761393) + imul(cy + y, 668265263);
      hn = imul(hn ^ (int)(u32(hn) >> 13), 1274126177);
      int hash = (int)(u32(hn ^ (int)(u32(hn) >> 16)) >> 28);
      if (tone * 16.f > hash) plot(cx + x, cy + y, 1);
    }
}

void Display240::ditherGradientRect(int x, int y, int w, int h, int cx, int cy, int r, float base,
                                    float peak) {
  x = i32((float)x);
  y = i32((float)y);
  w = i32((float)w);
  h = i32((float)h);
  for (int j = 0; j < h; j++) {
    int py = y + j;
    if (py < 0 || py >= H) continue;
    int dy = py - cy, dy2 = dy * dy, row = py * STRIDE;
    const uint8_t *brow = BAYER8[py & 7];
    for (int i = 0; i < w; i++) {
      int px = x + i;
      if (px < 0 || px >= W) continue;
      int dx = px - cx;
      float d = sqrtf((float)(dx * dx + dy2)) / (float)r;
      float fall = d >= 1.f ? 0.f : (1.f - d);
      float tone = base + peak * fall * fall * (1.7f - 0.7f * fall);
      int idx = row + (px >> 3), m = 0x80 >> (px & 7);
      if (tone * 64.f > brow[px & 7]) fb[idx] |= (uint8_t)m;
      else fb[idx] &= (uint8_t)~m;
    }
  }
}

void Display240::ditherStonePool(int cx, int cy, int rx, int ry, int tx, int ty, int scrollX,
                                 int scrollY) {
  if (!poolBase_) poolBase_ = (float *)malloc(sizeof(float) * W * H);
  if (!poolBase_) return;
  if (poolKeyCx_ != cx || poolKeyCy_ != cy || poolKeyRx_ != rx || poolKeyRy_ != ry ||
      poolKeyTx_ != tx || poolKeyTy_ != ty) {
    poolKeyCx_ = cx;
    poolKeyCy_ = cy;
    poolKeyRx_ = rx;
    poolKeyRy_ = ry;
    poolKeyTx_ = tx;
    poolKeyTy_ = ty;
    for (int y = 0; y < H; y++)
      for (int x = 0; x < W; x++) {
        float dx = (float)(x - cx) / (float)rx, dy = (float)(y - cy) / (float)ry;
        float d2 = dx * dx + dy * dy;
        float tone = -1.f;
        if (d2 <= 1.15f) {
          int hn = imul((x >> 4) + 1, 374761393) ^ imul((y >> 4) + 1, 668265263);
          hn = imul(hn ^ (int)(u32(hn) >> 13), 1274126177);
          hn = (int)u32(hn ^ (int)(u32(hn) >> 16));
          float edge = 0.92f + (float)(u32(hn) % 100) / 100.f * 0.16f;
          if (d2 <= edge * edge) {
            float lx = (float)(x - tx), ly = (float)(y - ty);
            float ld = sqrtf(lx * lx + ly * ly) / 116.f;
            float light = ld >= 1.f ? 0.f : (1.f - ld);
            light = light * light * (1.6f - 0.6f * light);
            tone = (0.005f + 0.215f * light) * powf(fmaxf(0.f, 1.f - d2), 0.55f) * 1.12f;
            int ph = imul(x + 1, 374761393) ^ imul(y + 1, 668265263);
            ph = imul(ph ^ (int)(u32(ph) >> 13), 1274126177);
            ph = (int)u32(ph ^ (int)(u32(ph) >> 16));
            tone += (float)(u32(ph) % 100) / 100.f * 0.025f - 0.012f;
          }
        }
        poolBase_[y * W + x] = tone;
      }
  }
  for (int y2 = 0; y2 < H; y2++) {
    int row = y2 * STRIDE;
    const uint8_t *brow = BAYER8[y2 & 7];
    int course = (int)floorf((float)(y2 - scrollY) / 22.f);
    int mortarY = ((y2 - scrollY) % 22 + 22) % 22 < 2;
    for (int x2 = 0; x2 < W; x2++) {
      float t = poolBase_[y2 * W + x2];
      if (t < 0.f) continue;
      int bx = x2 - scrollX + ((course & 1) * 22), block = (int)floorf((float)bx / 44.f);
      int bh = imul(block + 7, (int)2246822519u) ^ imul(course + 3, (int)3266489917u);
      bh = imul(bh ^ (int)(u32(bh) >> 13), 668265263);
      bh = (int)u32(bh ^ (int)(u32(bh) >> 16));
      t += (float)(u32(bh) % 100) / 100.f * 0.16f - 0.07f;
      if (mortarY || ((bx % 44) + 44) % 44 < 2) t *= 0.06f;
      int idx = row + (x2 >> 3), m = 0x80 >> (x2 & 7);
      if (t * 64.f > brow[x2 & 7]) fb[idx] |= (uint8_t)m;
      else fb[idx] &= (uint8_t)~m;
    }
  }
}

void Display240::drawLimb(double x0, double y0, double x1, double y1, double width, int c, float tone) {
  double dist = fmax(1.0, jsHypot(x1 - x0, y1 - y0));
  int steps = (int)ceil(dist);
  int r = jsRound(width / 2.0);
  if (r < 1) r = 1;
  bool solid = tone >= 1.f;
  for (int i = 0; i <= steps; i++) {
    int x = jsRound(x0 + (x1 - x0) * (double)i / (double)steps);
    int y = jsRound(y0 + (y1 - y0) * (double)i / (double)steps);
    for (int oy = -r; oy <= r; oy++) {
      int py = y + oy;
      if (py < 0 || py >= H) continue;
      int w = (int)floorf(sqrtf(fmaxf(0.f, (float)(r * r - oy * oy))));
      int row = py * STRIDE;
      for (int px = x - w; px <= x + w; px++) {
        if (px < 0 || px >= W) continue;
        if (!solid && tone * 16.f <= BAYER[py & 3][px & 3]) continue;
        int idx = row + (px >> 3), m = 0x80 >> (px & 7);
        if (c) fb[idx] |= (uint8_t)m;
        else fb[idx] &= (uint8_t)~m;
      }
    }
  }
}

void Display240::drawTaperedLimb(double x0, double y0, double x1, double y1, double w0, double w1, int c,
                                 float tone) {
  double dist = fmax(1.0, jsHypot(x1 - x0, y1 - y0));
  int steps = (int)ceil(dist * 2.0);
  bool solid = tone >= 1.f;
  for (int i = 0; i <= steps; i++) {
    double t = (double)i / (double)steps;
    double x = x0 + (x1 - x0) * t, y = y0 + (y1 - y0) * t, r = (w0 + (w1 - w0) * t) / 2.0;
    int ri = (int)ceil(r);
    for (int py = (int)floor(y - ri); py <= (int)ceil(y + ri); py++) {
      if (py < 0 || py >= H) continue;
      double dy = (double)py - y;
      int row = py * STRIDE;
      for (int px = (int)floor(x - ri); px <= (int)ceil(x + ri); px++) {
        if (px < 0 || px >= W) continue;
        double dx = (double)px - x;
        if (dx * dx + dy * dy > r * r + 0.35) continue;
        if (!solid && tone * 16.f <= BAYER[py & 3][px & 3]) continue;
        int idx = row + (px >> 3), m = 0x80 >> (px & 7);
        if (c) fb[idx] |= (uint8_t)m;
        else fb[idx] &= (uint8_t)~m;
      }
    }
  }
}

void Display240::fillEllipse(float cx, float cy, float rx, float ry, int c, float tone) {
  for (float y = -ry; y <= ry; y += 1.f) {
    float ww = rx * sqrtf(fmaxf(0.f, 1.f - (y * y) / (ry * ry)));
    int w = (int)floorf(ww);
    hline(cx - w, cy + y, 2 * w + 1, c, tone);
  }
}

void Display240::drawEllipseArc(double cx, double cy, double rx, double ry, double a0, double a1, int c, float thick,
                                float tone) {
  int steps = (int)floor((rx + ry) * 3.0);
  if (steps < 24) steps = 24;
  int r = (int)floor((thick ? thick : 1.f) / 2.0);
  for (int i = 0; i <= steps; i++) {
    double a = a0 + (a1 - a0) * (double)i / (double)steps;
    int x = jsRound(cx + rx * cos(a));
    int y = jsRound(cy + ry * sin(a));
    for (int oy = -r; oy <= r; oy++)
      for (int ox = -r; ox <= r; ox++) tonePlot((float)(x + ox), (float)(y + oy), c, tone);
  }
}

void Display240::fillTriangle(float x0, float y0, float x1, float y1, float x2, float y2, int c,
                              float tone) {
  float minY = fminf(y0, fminf(y1, y2)), maxY = fmaxf(y0, fmaxf(y1, y2));
  auto edge = [](float ax, float ay, float bx, float by, float y) -> float {
    if (ay == by) return NAN;
    float t = (y - ay) / (by - ay);
    if (t < 0.f || t > 1.f) return NAN;
    return ax + t * (bx - ax);
  };
  for (float y = minY; y <= maxY; y += 1.f) {
    float xs[3];
    int n = 0;
    float e0 = edge(x0, y0, x1, y1, y);
    float e1 = edge(x1, y1, x2, y2, y);
    float e2 = edge(x2, y2, x0, y0, y);
    if (!isnan(e0)) xs[n++] = e0;
    if (!isnan(e1)) xs[n++] = e1;
    if (!isnan(e2)) xs[n++] = e2;
    if (n >= 2) {
      float mn = xs[0], mx = xs[0];
      for (int i = 1; i < n; i++) {
        if (xs[i] < mn) mn = xs[i];
        if (xs[i] > mx) mx = xs[i];
      }
      int a = jsRound(mn), b = jsRound(mx);
      hline((float)a, y, (float)(b - a + 1), c, tone);
    }
  }
}

void Display240::drawBitmap(int x, int y, const uint8_t *bmp, int w, int h, int c, const uint8_t *mask,
                            float tone) {
  x = i32((float)x);
  y = i32((float)y);
  int stride = (w + 7) >> 3;
  for (int j = 0; j < h; j++)
    for (int i = 0; i < w; i++) {
      uint8_t byte = pgm_read_byte(bmp + j * stride + (i >> 3));
      int bit = (byte >> (7 - (i & 7))) & 1;
      if (mask) {
        int m = (pgm_read_byte(mask + j * stride + (i >> 3)) >> (7 - (i & 7))) & 1;
        if (!m) continue;
        tonePlot(x + i, y + j, bit ? c : (c ? 0 : 1), bit ? tone : 1.f);
      } else if (bit)
        tonePlot(x + i, y + j, c, tone);
    }
}

void Display240::drawBitmapRegion(int x, int y, const uint8_t *bmp, int w, int h, int srcY, int rows,
                                  int c, const uint8_t *mask, float tone) {
  x = i32((float)x);
  y = i32((float)y);
  int stride = (w + 7) >> 3;
  bool solid = tone >= 1.f;
  for (int j = 0; j < rows; j++) {
    int sj = srcY + j, py = y + j;
    if (sj < 0 || sj >= h || py < 0 || py >= H) continue;
    int row = py * STRIDE, srow = sj * stride;
    for (int i = 0; i < w; i++) {
      int px = x + i;
      if (px < 0 || px >= W) continue;
      int bit = (pgm_read_byte(bmp + srow + (i >> 3)) >> (7 - (i & 7))) & 1;
      if (mask && !((pgm_read_byte(mask + srow + (i >> 3)) >> (7 - (i & 7))) & 1)) continue;
      if (!mask && !bit) continue;
      int col = mask ? (bit ? c : (c ? 0 : 1)) : c;
      if (bit && !solid && tone * 16.f <= BAYER[py & 3][px & 3]) continue;
      int idx = row + (px >> 3), m = 0x80 >> (px & 7);
      if (col) fb[idx] |= (uint8_t)m;
      else fb[idx] &= (uint8_t)~m;
    }
  }
}

void Display240::drawBitmapScaled(int x, int y, const uint8_t *bmp, int w, int h, int dw, int dh, int c,
                                  const uint8_t *mask, float tone) {
  x = i32((float)x);
  y = i32((float)y);
  dw = i32((float)dw);
  dh = i32((float)dh);
  if (dw <= 0 || dh <= 0) return;
  int stride = (w + 7) >> 3;
  for (int j = 0; j < dh; j++) {
    int sj = j * h / dh;
    for (int i = 0; i < dw; i++) {
      int si = i * w / dw;
      int bit = (pgm_read_byte(bmp + sj * stride + (si >> 3)) >> (7 - (si & 7))) & 1;
      if (mask) {
        int m = (pgm_read_byte(mask + sj * stride + (si >> 3)) >> (7 - (si & 7))) & 1;
        if (!m) continue;
        tonePlot(x + i, y + j, bit ? c : (c ? 0 : 1), bit ? tone : 1.f);
      } else if (bit)
        tonePlot(x + i, y + j, c, tone);
    }
  }
}

int Display240::textWidth(const char *str, int scale) const {
  int n = 0;
  while (str[n]) n++;
  return n ? n * 6 * scale - scale : 0;
}

void Display240::drawText(int x, int y, const char *str, int c, int scale, float tone) {
  if (scale < 1) scale = 1;
  for (int n = 0; str[n]; n++) {
    unsigned char ch = (unsigned char)str[n];
    if (ch > 127) ch = ' ';
    for (int row = 0; row < 7; row++) {
      uint8_t glyph = pgm_read_byte(&ba_art::FONT[ch][row]);
      for (int col = 0; col < 5; col++) {
        if ((glyph >> (4 - col)) & 1) {
          for (int oy = 0; oy < scale; oy++)
            for (int ox = 0; ox < scale; ox++)
              tonePlot(x + n * 6 * scale + col * scale + ox, y + row * scale + oy, c, tone);
        }
      }
    }
  }
}

void Display240::drawCenteredText(int cx, int y, const char *str, int c, int scale, float tone) {
  drawText(jsRound((float)cx - (float)textWidth(str, scale) / 2.f), y, str, c, scale, tone);
}
