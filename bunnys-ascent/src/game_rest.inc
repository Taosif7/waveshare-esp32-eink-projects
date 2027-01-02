void drawLogoDivider(int cx, int y, int halfW, int c, float s) {
  int x0 = cx - halfW, x1 = cx + halfW;
  auto diamond = [&](int dx, float dy, int rx, float ry, int col) {
    D->fillTriangle((float)dx, dy - ry, (float)(dx + rx), dy, (float)dx, dy + ry, col);
    D->fillTriangle((float)dx, dy - ry, (float)(dx - rx), dy, (float)dx, dy + ry, col);
  };
  D->drawLine(x0 + 10, y, x1 - 10, y, c);
  D->drawLine(x0 + 10, (int)(y + 3 * s), cx - 14, (int)(y + 3 * s), c, 0.55f);
  D->drawLine(cx + 14, (int)(y + 3 * s), x1 - 10, (int)(y + 3 * s), c, 0.55f);
  D->drawLine(x0 + 10, y, x0 + 10, (int)(y + 5 * s), c);
  D->drawLine(x0 + 10, (int)(y + 5 * s), x0 + 2, (int)(y + 5 * s), c);
  D->drawLine(x1 - 10, y, x1 - 10, (int)(y + 5 * s), c);
  D->drawLine(x1 - 10, (int)(y + 5 * s), x1 - 2, (int)(y + 5 * s), c);
  diamond(x0 + 2, y + 5 * s, 4, 4 * s, c);
  diamond(x1 - 2, y + 5 * s, 4, 4 * s, c);
  diamond(cx, (float)y, 8, 7 * s, c);
  diamond(cx, (float)y, 4, 3 * s, c ? 0 : 1);
  diamond(cx - 22, (float)y, 4, 3 * s, c);
  diamond(cx + 22, (float)y, 4, 3 * s, c);
}
void drawDeathOverlay(float deadAge) {
  float HOLD = fallDeath ? 340 : 800, SLIDE = 360;
  if (deadAge < HOLD) return;
  float kk = fminf(1, (deadAge - HOLD) / SLIDE);
  float ease = 1 - powf(1 - kk, 3);
  int tw = 192, th = 80, tx = 24, ty = jsRound(14 - (th + 20) * (1 - ease));
  D->fillRect(tx, ty, tw, th, 0);
  D->drawRect(tx + 3, ty + 3, tw - 6, th - 6, 1);
  D->drawCenteredText(120, ty + 9, "YOU DIED", 1, 2);
  char by[40];
  snprintf(by, sizeof(by), "BY %s", deathCause);
  D->drawCenteredText(120, ty + 29, by, 1, 1);
  drawLogoDivider(120, ty + 41, 62, 1, 0.5f);
  char score[40];
  snprintf(score, sizeof(score), "%dM / BEST %dM", (int)floor(height), (int)floor(best));
  D->drawCenteredText(120, ty + 46, score, 1, 1);
  D->drawCenteredText(120, ty + 62, "CIRCLE: RETRY - CENTRE: TITLE", 1, 1);
}

bool ellipseHitsBox(double cx, double dw, double dh, double botY, double x0, double x1, double y0, double y1) {
  double rx = dw * 0.34, ry = dh * 0.38, cy = botY - dh / 2;
  double qx = fmax(x0, fmin(x1, cx)), qy = fmax(y0, fmin(y1, cy));
  double dx = (cx - qx) / rx, dy = (cy - qy) / ry;
  return dx * dx + dy * dy <= 1;
}
BarrelGeom barrelGeom(const Barrel &b, double pos, double hVal);
BarrelGeom barrelGeom(const Barrel &b) { return barrelGeom(b, b.pos, h); }
BarrelGeom barrelGeom(const Barrel &b, double pos, double hVal) {
  double r = pos - hVal, span = !strcmp(b.type, "fast") ? 3 : 2;
  double hopH = !strcmp(b.type, "normal") ? 88 : 80;
  double upper = ceil(pos / span - 1e-9) * span;
  double s = (upper - pos) / span;
  if (s < 0) s = 0;
  if (s > 0.999) s = 0.999;
  Proj p = proj(r);
  double bsDepth = 0.70 + 0.24 * fmax(0.0, p.d);
  double bs = bsDepth * (!strcmp(b.type, "fast") ? 0.80 : !strcmp(b.type, "heavy") ? 1.14 : 1);
  double heightPx = hopH * bsDepth * pow(sin(3.141592653589793 * s), 0.8);
  double surfY = p.y, botY = surfY + 2 - heightPx;
  bool contact = s < 0.045;
  double sx = 1, sy = 1;
  if (contact) {
    double cq = s / 0.045, sq = !strcmp(b.type, "heavy") ? 0.74 : 0.82;
    sy = sq + (1.05 - sq) * sin(cq * 3.141592653589793 / 2);
    sx = 1.16 - 0.18 * cq;
  } else if (s < 0.22) {
    double rq = s / 0.22;
    sy = 1.05 - 0.05 * rq;
    sx = 0.97 + 0.03 * rq;
  } else if (s > 0.78) {
    double fq = (s - 0.78) / 0.22;
    sy = 1 + 0.08 * fq;
    sx = 1 - 0.05 * fq;
  }
  double dw = jsRound(46 * bs * sx), dh = jsRound(32 * bs * sy);
  return {r, span, s, bs, heightPx, surfY, botY, dw, dh, p.x, (upper - span) - hVal, heightPx / (hopH * bsDepth),
          jsRound(p.x - dw / 2), jsRound(botY - dh), contact, p};
}
bool barrelTouchesHero(const BarrelGeom &g) {
  return ellipseHitsBox(g.cx, g.dw, g.dh, g.botY, 133, 157, FEET_Y - 43 + 6 * duckSm, FEET_Y + 1);
}
bool barrelGrazesEars(const BarrelGeom &g) {
  return ellipseHitsBox(g.cx, g.dw, g.dh, g.botY, 138, 152, FEET_Y - 63 + 6 * duckSm, FEET_Y - 44 + 6 * duckSm);
}
bool frontLethal(double rel) { return rel >= -0.25; }

struct Foot {
  double x, y, groundY, lift, toe;
  bool stance;
};
Foot footPose(int k) {
  double u = fmod(fmod(h / 2.0 + k * 0.5, 1.0) + 1.0, 1.0);
  bool stance;
  double s, j, lift = 0, toe = 0;
  if (u < 0.5) {
    stance = true;
    s = u * 2;
    j = 0.65 - s;
    toe = s > 0.75 ? (s - 0.75) / 0.25 : 0;
  } else {
    stance = false;
    s = (u - 0.5) * 2;
    double e = s * s * (3 - 2 * s);
    j = -0.35 + e;
    lift = sin(3.141592653589793 * s) * 11;
    toe = sin(3.141592653589793 * fmin(1.0, s * 1.2));
  }
  Proj gp = proj(j);
  double gx = gp.x + (k ? 2 : -6), gy = gp.y - lift;
  Proj ip = proj(k ? -0.15 : 0.45);
  double ix = ip.x + (k ? 2 : -6), iy = ip.y, w = walkW, dist = jsHypot(gx - ix, gy - iy);
  return {ix + (gx - ix) * w, iy + (gy - iy) * w - sin(3.141592653589793 * w) * fmin(7.0, dist * 0.3),
          iy + (gp.y - iy) * w, lift * w, toe * w, stance};
}
struct Pt { double x, y; };
Pt kneeIK(Pt hip, Pt foot, double L1, double L2) {
  double dx = foot.x - hip.x, dy = foot.y - 3 - hip.y, hd = jsHypot(dx, dy);
  double d = fmax(4.0, fmin(L1 + L2 - 0.5, hd));
  double ux = dx / hd, uy = dy / hd, a = (L1 * L1 - L2 * L2 + d * d) / (2 * d);
  double hh = sqrt(fmax(0.0, L1 * L1 - a * a));
  return {hip.x + ux * a - uy * hh, hip.y + uy * a + ux * hh};
}
Pt drawLeg(Pt hip, Foot foot, bool near) {
  Pt knee = kneeIK(hip, {foot.x, foot.y}, 14, 14);
  double tw0 = near ? 5.4 : 4.8, tw1 = near ? 4.6 : 4.0, sw0 = near ? 4.6 : 4.0, sw1 = near ? 3.6 : 3.2;
  float tone = near ? 1 : 0.88f, halo = 2.2f;
  D->drawTaperedLimb(hip.x, hip.y, knee.x, knee.y, tw0 + halo, tw1 + halo, 0);
  D->drawTaperedLimb(knee.x, knee.y, foot.x, foot.y - 3, sw0 + halo, sw1 + halo, 0);
  D->drawTaperedLimb(hip.x, hip.y, knee.x, knee.y, tw0, tw1, 1, tone);
  D->drawTaperedLimb(knee.x, knee.y, foot.x, foot.y - 3, sw0, sw1, 1, tone);
  double heelX = foot.x + 3, toeX = foot.x - 7, heelY = foot.y - 3 - foot.toe * 3, toeY = foot.y - 3 + foot.toe * 2;
  D->drawTaperedLimb(heelX, heelY, toeX, toeY, 4.6 + halo, 3.8 + halo, 0);
  D->drawTaperedLimb(heelX, heelY, toeX, toeY, 4.6, 3.8, 1, tone);
  double fdx = toeX - heelX, fdy = toeY - heelY, flen = jsHypot(fdx, fdy);
  double ux = fdx / flen, uy = fdy / flen, px = -uy, py = ux;
  double offs[2] = {-0.9, 0.9};
  for (int i = 0; i < 2; i++) {
    double off = offs[i];
    D->drawLine(jsRound(toeX - ux * 0.2 + px * off), jsRound(toeY - uy * 0.2 + py * off),
                jsRound(toeX - ux * 2.8 + px * off), jsRound(toeY - uy * 2.8 + py * off), 0);
  }
  if (foot.toe < 0.35) D->drawLine((int)toeX, (int)(foot.y + 1), (int)heelX, (int)(foot.y + 1), 0);
  return knee;
}

void drawBarrelShadow(const Barrel &b) {
  BarrelGeom g = barrelGeom(b, b.pos, h);
  if (g.p.d < -0.30) return;
  if (g.r < 6.5 && g.s > 0.12 && g.landingR > -2.6 && g.landingR < 6.5) {
    Proj lp = proj(g.landingR);
    int lx = jsRound(lp.x), ly = jsRound(lp.y);
    float lt = (float)(0.22 + 0.6 * g.s);
    D->drawLine(lx - 8, ly - 7, lx, ly - 2, 1, lt);
    D->drawLine(lx, ly - 2, lx + 8, ly - 7, 1, lt);
    D->drawLine(lx - 8, ly - 11, lx, ly - 6, 1, lt * 0.55f);
    D->drawLine(lx, ly - 6, lx + 8, ly - 11, 1, lt * 0.55f);
  }
  int shRx = (int)fmax(4.0, (double)jsRound(g.dw * (0.54 - 0.36 * g.frac)));
  D->fillEllipse(jsRound(g.cx), jsRound(g.surfY + 3), (float)shRx, 2, 0,
                 g.contact ? 1 : (float)fmax(0.16, 0.92 - 0.72 * g.frac));
}
void drawBarrel(const Barrel &b) {
  BarrelGeom g = barrelGeom(b, b.pos, h);
  if (g.p.d < -0.30) return;
  double tilt = fmax(0.08, fmin(1.0, 0.55 - 0.45 * sin(g.p.a)));
  int ti = tilt < 0.4 ? 0 : tilt < 0.72 ? 1 : 2;
  float tilts[3] = {0.25f, 0.55f, 0.9f};
  double roll = fmod(fmod(b.roll, 2 * 3.141592653589793) + 2 * 3.141592653589793, 2 * 3.141592653589793);
  int phase = (int)floor(roll / (2 * 3.141592653589793) * BARREL_PHASES) % BARREL_PHASES;
  makeBarrelSprite(tilts[ti], (float)(phase * 2 * 3.141592653589793 / BARREL_PHASES));
  D->drawBitmapScaled(g.x - 2, g.y - 2, barrelSpr.mask, barrelSpr.w, barrelSpr.h, (int)g.dw + 4, (int)g.dh + 4, 0, barrelSpr.mask);
  D->drawBitmapScaled(g.x, g.y, barrelSpr.bmp, barrelSpr.w, barrelSpr.h, (int)g.dw, (int)g.dh, 1, barrelSpr.mask,
                      g.p.d < 0.15 ? 0.45f : 1);
  if (g.contact && g.p.d > 0.1) {
    int dd = jsRound(3 + (g.s / 0.045) * 9), dy2 = jsRound(g.botY);
    double ox[6] = {-g.dw / 2 - dd, g.dw / 2 + dd, -g.dw / 2 - dd + 3, g.dw / 2 + dd - 3, -g.dw / 2 - dd - 2, g.dw / 2 + dd + 2};
    double oy[6] = {0, 0, -3, -3, -1, -1};
    for (int i = 0; i < 6; i++) D->setPixel(jsRound(g.cx + ox[i]), dy2 + (int)oy[i] - 1, 1);
  }
  if (state == BunnyState::Play && g.r < 3.8 && g.r > 1.1 && g.y > 18) {
    bool blink = ((int)floorf(nowMs / 240) % 2) == 0;
    int wx2 = jsRound(g.p.x);
    if (blink) {
      D->drawLine(wx2 - 8, g.y - 6, wx2 - 11, g.y - 11, 1);
      D->drawLine(wx2, g.y - 8, wx2, g.y - 14, 1);
      D->drawLine(wx2 + 8, g.y - 6, wx2 + 11, g.y - 11, 1);
    }
  }
}
