// Intro cinematic. Compiled only when BUNNY_ENABLE_INTRO is defined.
struct Cam { float cx, cy, s; };
Cam introCam(float t) {
  const float K[10][4] = {{0.0f, 120, 118, 1.02f}, {1.7f, 92, 92, 1.22f}, {2.75f, 88, 90, 1.28f},
                          {4.0f, 80, 132, 1.35f}, {4.7f, 52, 138, 1.60f}, {6.7f, 50, 136, 1.62f},
                          {8.6f, 168, 86, 1.28f}, {9.0f, 168, 86, 1.28f}, {10.1f, 104, 114, 1.07f},
                          {11.25f, 120, 120, 1.0f}};
  if (t <= K[0][0]) return {K[0][1], K[0][2], K[0][3]};
  for (int i = 1; i < 10; i++)
    if (t <= K[i][0]) {
      float k = smooth((t - K[i - 1][0]) / (K[i][0] - K[i - 1][0]));
      return {lerp(K[i - 1][1], K[i][1], k), lerp(K[i - 1][2], K[i][2], k), lerp(K[i - 1][3], K[i][3], k)};
    }
  return {K[9][1], K[9][2], K[9][3]};
}
void introLayerCam(const char *name, float wx, float wy, float scale, float tone, Cam cam, float par) {
  const ba_art::Bitmap &L = titleBmp(name);
  float sc = scale * cam.s;
  float x = 120 + (wx - cam.cx) * cam.s + (120 - cam.cx) * par;
  float y = 120 + (wy - cam.cy) * cam.s + (120 - cam.cy) * par * 0.6f;
  D->drawBitmapScaled(jsRound(x), jsRound(y), L.bits, L.w, L.h, (int)fmaxf(1, (float)jsRound(L.w * sc)),
                      (int)fmaxf(1, (float)jsRound(L.h * sc)), 1, nullptr, tone);
}
void introLayerCamC(const char *name, float wx, float wy, float scale, float tone, Cam cam, float par) {
  const ba_art::Bitmap &L = titleBmp(name);
  float sc = scale * cam.s;
  int dw = (int)fmaxf(1, (float)jsRound(L.w * sc)), dh = (int)fmaxf(1, (float)jsRound(L.h * sc));
  float x = 120 + (wx + L.w / 2.f - cam.cx) * cam.s + (120 - cam.cx) * par - dw / 2.f;
  float y = 120 + (wy + L.h / 2.f - cam.cy) * cam.s + (120 - cam.cy) * par * 0.6f - dh / 2.f;
  D->drawBitmapScaled(jsRound(x), jsRound(y), L.bits, L.w, L.h, dw, dh, 1, nullptr, tone);
}
void introText(const char *str, int cx, int y, float tone, float prog) {
  if (tone <= 0.03f) return;
  int len = (int)strlen(str), adv = 12, w = (len - 1) * adv + 10, x0 = jsRound((float)cx - w / 2.f);
  auto draw = [&](int col, int dx, int dy) {
    for (int n = 0; n < len; n++) {
      float lt = tone * clamp01(prog * (len + 4) - n);
      if (lt <= 0.03f) continue;
      lt = lt >= 0.55f ? 1 : lt * 1.5f;
      unsigned char ch = (unsigned char)str[n];
      if (ch > 127) ch = ' ';
      for (int row = 0; row < 7; row++) {
        uint8_t glyph = pgm_read_byte(&ba_art::FONT[ch][row]);
        for (int col2 = 0; col2 < 5; col2++) {
          if (!((glyph >> (4 - col2)) & 1)) continue;
          for (int oy = 0; oy < 2; oy++)
            for (int ox = 0; ox < 2; ox++)
              D->tonePlot((float)(x0 + n * adv + col2 * 2 + ox + dx), (float)(y + row * 2 + oy + dy), col, lt);
        }
      }
    }
  };
  int offs[8][2] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}, {-1, -1}, {1, 1}, {-1, 1}, {1, -1}};
  for (int i = 0; i < 8; i++) draw(0, offs[i][0], offs[i][1]);
  draw(1, 0, 0);
}
void drawIntroMoon(float cx, float cy, float r, float drain, float alpha) {
  if (alpha <= 0.03f || r < 1) return;
  D->ditherGradientCircle(jsRound(cx), jsRound(cy), jsRound(r + 24 * (1 - drain)), 0.13f * (1 - drain) * alpha);
  float cs = r / 40;
  const float craters[5][3] = {{-14, -10, 4}, {10, 4, 3}, {-4, 16, 3}, {16, -16, 2}, {-22, 8, 2}};
  for (int y = (int)floorf(cy - r); y <= (int)(cy + r); y++)
    for (int x = (int)floorf(cx - r); x <= (int)(cx + r); x++) {
      float dx = x - cx, dy = y - cy, d = sqrtf(dx * dx + dy * dy);
      if (d > r) continue;
      float tone = alpha * (1 - 0.35f * drain);
      if (d > r - 2) tone *= 0.75f;
      bool crater = false;
      for (int i = 0; i < 5; i++)
        if (jsHypot(x - (cx + craters[i][0] * cs), y - (cy + craters[i][1] * cs)) < craters[i][2] * cs) crater = true;
      if (crater) D->tonePlot((float)x, (float)y, 0, alpha * 0.18f * (1 - drain));
      else D->tonePlot((float)x, (float)y, 1, tone);
    }
}
void drawIntroReaper(float x, float y, float op, float t, float s) {
  if (op <= 0.03f) return;
  float bob = -fabsf(sinf(t * 7)) * 1.6f * s;
  float robe[16] = {x - 7 * s, y, x - 5 * s, y - 15 * s + bob, x - 2 * s, y - 23 * s + bob, x + 3 * s, y - 24 * s + bob,
                    x + 6 * s, y - 16 * s + bob, x + 8 * s, y, x + 3 * s, y - 2 * s, x - 2 * s, y};
  polyFill(robe, 8, 0, op);
  polyEdge(robe, 8, 1, 1.2f * s, 0.8f * op);
  D->fillEllipse(jsRound(x), jsRound(y - 19 * s + bob), fmaxf(1, (float)jsRound(4.5f * s)),
                 fmaxf(1, (float)jsRound(5.5f * s)), 0, op);
  D->setPixel(jsRound(x - 2 * s), jsRound(y - 19 * s + bob), 1);
  D->setPixel(jsRound(x + 2 * s), jsRound(y - 19 * s + bob), 1);
  D->drawTaperedLimb(x + 9 * s, y - 29 * s + bob, x - 7 * s, y - 3 * s, 2.2f * s, 1.8f * s, 1, 0.9f * op);
  D->drawEllipseArc(jsRound(x + 9 * s), jsRound(y - 27 * s + bob), jsRound(8 * s), jsRound(5 * s), -0.4f, 1.5f, 1,
                    1.6f * s, 0.9f * op);
}

void drawIntroScreen() {
  if (introStart < 0 && nowMs > 0) introStart = nowMs;
  float t = introStart < 0 ? 0 : (nowMs - introStart) / 1000.f;
  if (t >= INTRO_DUR) {
    state = BunnyState::Title;
    titleStart = introStart;
    introStart = -1;
    titleAccum = 0;
    drawTitleScreen();
    return;
  }
  if (t >= 11.25f) {
    titleStart = introStart;
    drawTitleScreen();
    return;
  }
  D->clear(0);
  Cam cam = introCam(t);
  auto X = [&](float wx) { return 120 + (wx - cam.cx) * cam.s; };
  auto Y = [&](float wy) { return 120 + (wy - cam.cy) * cam.s; };
  float entry = smooth(seg(t, 0, 0.7f));
  float drain = smooth(seg(t, 1.55f, 2.75f));
  float reveal = smooth(seg(t, 6.9f, 8.2f));
  float bloom = smooth(seg(t, 5.75f, 6.3f));
  float settle = lerp(1, TORCH_SETTLE, smooth(seg(t, 6.35f, 7.0f)));
  float k = smooth(seg(t, 9.0f, 11.25f));
  float kLet = smooth(seg(t, 9.35f, 11.05f));
  float kRule = smooth(seg(t, 10.1f, 11.2f));
  float kPrompt = smooth(seg(t, 10.7f, 11.25f));
  for (int i = 0; i < 42; i++) {
    float sx2 = fmodf((i * 67 + ((i * 31) % 23)) % 240 + (120 - cam.cx) * 0.22f + 240, 240);
    float sy2 = fmodf((i * 43 + ((i * 17) % 19)) % 170 + (120 - cam.cy) * 0.13f + 170, 170);
    float tw = 0.35f + 0.65f * (0.5f + 0.5f * sinf(t * 2.2f + i * 2.4f));
    D->tonePlot((float)jsRound(sx2), (float)jsRound(sy2), 1, entry * tw * (1 - 0.55f * drain + 0.25f * reveal) * (1 - k));
  }
  if (k > 0.02f)
    for (int ei = 0; ei < 12; ei++) {
      float rise = fmodf(t * (6 + (ei % 5) * 1.7f) + ei * 47, 196);
      int eex = 10 + ((ei * 61) % 220) + jsRound(sinf(t * 0.9f + ei * 2.1f) * 3);
      int eey = jsRound(206 - rise);
      float eetone = k * fminf(1, rise / 18) * fminf(1, (196 - rise) / 26);
      if (eetone > 0.05f) D->fillRect(eex, eey, 1, 1, 1, 0.25f + 0.75f * eetone);
    }
  float moonK = drain * drain;
  drawIntroMoon(X(lerp(72, 98, moonK)), Y(lerp(66, 88, moonK)), 40 * cam.s * (1 - 0.85f * drain), drain,
                entry * (1 - smooth(seg(t, 2.45f, 2.9f))));
  introLayerCam("topCloud", 36 + 2 * sinf(t * 0.32f), 41, 1, lerp(entry * (1 - 0.35f * drain), 1, k), cam, 0.10f);
  float baseTone = entry * (0.06f + 0.13f * reveal) * (1 - k);
  int byTop = jsRound(Y(106)), byBot = jsRound(Y(198));
  for (int by2 = byTop; by2 <= byBot; by2++) {
    float wy = cam.cy + (by2 - 120) / cam.s;
    if (wy < 106 || wy > 198) continue;
    float bk = (wy - 106) / 92;
    int bx0 = jsRound(X(158 - 18 * bk)), bx1 = jsRound(X(220 + 12 * bk));
    for (int bx2 = bx0; bx2 <= bx1; bx2++) {
      float wx = cam.cx + (bx2 - 120) / cam.s;
      int hn = imul(jsRound(wx) + 1, 374761393) ^ imul(jsRound(wy) + 1, 668265263);
      hn = imul(hn ^ (int)((uint32_t)hn >> 13), 1274126177);
      hn = (int)((uint32_t)(hn ^ (int)((uint32_t)hn >> 16)));
      if ((uint32_t)hn % 1000 / 1000.f < baseTone) D->plot((float)bx2, (float)by2, 1);
    }
  }
  float edge[8] = {X(158), Y(106), X(220), Y(106), X(232), Y(198), X(140), Y(198)};
  polyEdge(edge, 4, 1, 1.4f * cam.s, entry * (0.35f + 0.4f * reveal) * (1 - k));
  float stairTone = entry * reveal * (1 - k);
  for (int st = 0; st < 9; st++) {
    float stx = 94 + st * 8, sty = 174 - st * 6;
    D->drawLine(jsRound(X(stx)), jsRound(Y(sty)), jsRound(X(stx + 11)), jsRound(Y(sty)), 1, 0.75f * stairTone);
    D->drawLine(jsRound(X(stx + 11)), jsRound(Y(sty)), jsRound(X(stx + 11)), jsRound(Y(sty + 6)), 1, 0.45f * stairTone);
  }
  float twScale = 1 + 0.06f * reveal * (1 - k);
  float twX = 142 - 5 * reveal * (1 - k), twY = 24 + 3 * reveal * (1 - k);
  introLayerCam("tower", twX, twY, twScale, fminf(1, entry * 1.5f), cam, 0);
  float haloWX = twX + 22 * twScale, haloWY = twY + 7 * twScale + jsRound(sinf(t * 1.7f));
  introLayerCam("halo", haloWX, haloWY, twScale,
                lerp(entry * (0.24f + 0.22f * reveal), 0.82f + 0.18f * (0.5f + 0.5f * sinf(t * 2.6f)), k), cam, 0);
  for (int gk = 0; gk < 2; gk++) {
    float a = t * 1.9f + gk * 3.14159265f;
    D->fillRect(jsRound(X(haloWX + 26 * twScale + 33 * twScale * cosf(a))) - 1,
                jsRound(Y(haloWY + 8 * twScale + 8 * twScale * sinf(a))) - 1, 3, 2, 0);
    float sa = a + 0.55f;
    D->tonePlot((float)jsRound(X(haloWX + 26 * twScale + 33 * twScale * cosf(sa))),
                (float)jsRound(Y(haloWY + 8 * twScale + 8 * twScale * sinf(sa))), 1, lerp(0.55f, 1, k));
  }
  introLayerCamC("starTower", 179 + (twX - 142), 7 + (twY - 24), lerp(1, 1 + 0.15f * sinf(t * 2 * 3.14159265f / 2.2f), k),
                 lerp(entry * (1 - 0.85f * reveal), 1, k), cam, 0.05f);
  introLayerCamC("starBig", 135, 38, lerp(1, 1 + 0.15f * sinf(t * 2 * 3.14159265f / 1.7f + 2.1f), k),
                 lerp(entry * (1 - 0.45f * drain), 1, k), cam, 0.05f);
  introLayerCamC("starSmall", 123, 55, lerp(1, 1 + 0.15f * sinf(t * 2 * 3.14159265f / 1.4f + 4.0f), k),
                 lerp(entry * (1 - 0.45f * drain), 1, k), cam, 0.05f);
  introLayerCamC("starLeft", 19, 91, lerp(1, 1 + 0.15f * sinf(t * 2 * 3.14159265f / 1.9f + 1.2f), k),
                 lerp(entry * (1 - 0.45f * drain), 1, k), cam, 0.05f);
  float reapK = seg(t, 7.4f, 8.8f);
  if (reapK > 0 && reapK < 1)
    drawIntroReaper(X(lerp(166, 124, smooth(reapK))), Y(lerp(126, 158, smooth(reapK))), sinf(reapK * 3.14159265f) * entry,
                    t, cam.s);
  introLayerCam("botCloud", 72 - 2 * sinf(t * 0.26f + 1.2f), 159, 1, lerp(entry * (0.92f - 0.32f * drain + 0.18f * bloom), 1, k),
                cam, 0.20f);
  introLayerCam("bridge", 2, 160, 1, fminf(1, entry * 1.5f), cam, 0.06f);
  D->fillRect(jsRound(X(181)), jsRound(Y(150)), jsRound(20 * cam.s), jsRound(48 * cam.s), 0, 1 - k);
  D->fillCircle(jsRound(X(191)), jsRound(Y(150)), (float)jsRound(10 * cam.s), 0, 1 - k);
  D->drawEllipseArc(jsRound(X(191)), jsRound(Y(150)), jsRound(11 * cam.s), jsRound(11 * cam.s), 3.14159265f,
                    2 * 3.14159265f, 1, fmaxf(1, (float)jsRound(2 * cam.s)), entry * (0.35f + 0.65f * reveal) * (1 - k));
  float hopIn = smooth(seg(t, 4.0f, 4.9f));
  float bunX = lerp(-52, 20, hopIn);
  float bunY = 119 - fabsf(sinf(hopIn * 3.14159265f * 2)) * 10 * (1 - hopIn * 0.35f);
  bunY += sinf(seg(t, 5.5f, 5.95f) * 3.14159265f) * 3;
  float stepK = smooth(seg(t, 8.9f, 9.8f));
  bunX += 22 * stepK;
  bunY -= 3 * stepK + fabsf(sinf(stepK * 3.14159265f * 3)) * 4 * (stepK < 1 ? 1 : 0);
  if (k > 0) {
    bunX = lerp(bunX, 20, k);
    bunY = lerp(bunY, 119 + jsRound(sinf(t * 2.3f) * 0.8f), k) - sinf(k * 3.14159265f) * 5 * stepK;
  }
  float flameWX = bunX + 44, flameWY = bunY + 30, flameX = X(flameWX), flameY = Y(flameWY);
  if (bloom > 0.02f)
    D->ditherGradientCircle(jsRound(flameX), jsRound(flameY - 10 * cam.s * settle), jsRound((8 + 34 * bloom * settle) * cam.s),
                            0.20f * bloom * (0.4f + 0.6f * settle) * (1 - k));
  float drop = smooth(seg(t, 2.9f, 4.0f));
  if (drain > 0.85f && bloom < 0.98f) {
    float ex, ey;
    if (drop < 1) {
      float u = 1 - drop;
      ex = u * u * 98 + 2 * u * drop * 92 + drop * drop * 64;
      ey = u * u * 88 + 2 * u * drop * 128 + drop * drop * 156;
      for (int tr = 1; tr <= 9; tr++) {
        float tu = fmaxf(0, drop - tr * 0.04f), tv = 1 - tu;
        D->setPixel(jsRound(X(tv * tv * 98 + 2 * tv * tu * 92 + tu * tu * 64)),
                    jsRound(Y(tv * tv * 88 + 2 * tv * tu * 128 + tu * tu * 156)), 1);
      }
    } else {
      ex = lerp(64, flameWX, bloom);
      ey = lerp(156, flameWY - 3, bloom);
    }
    float pausePulse = 1 + 0.5f * seg(t, 4.9f, 5.5f) * (1 - bloom);
    float pulse = (0.75f + 0.25f * sinf(t * 7)) * pausePulse;
    D->ditherGradientCircle(jsRound(X(ex)), jsRound(Y(ey)), jsRound((13 * pulse + 7 * bloom) * cam.s), 0.34f * entry);
    D->fillCircle(jsRound(X(ex)), jsRound(Y(ey)), fmaxf(1, (float)jsRound(2 * cam.s)), 1, entry);
    D->setPixel(jsRound(X(ex)), jsRound(Y(ey) - 4 * cam.s), 1);
    D->setPixel(jsRound(X(ex) - 4 * cam.s), jsRound(Y(ey)), 1);
    D->setPixel(jsRound(X(ex) + 4 * cam.s), jsRound(Y(ey)), 1);
  }
  float overshoot = t > 5.8f ? 0.45f * expf(-(t - 5.8f) * 4) : 0;
  float flameScale = bloom * (1 + overshoot) * (0.94f + 0.06f * sinf(t * 9)) * cam.s * settle;
  drawIntroFlame(flameX, flameY, flameScale, t, 0, 1);
  if (hopIn > 0)
    drawTitleBunnyAt((float)jsRound(X(bunX)), (float)jsRound(Y(bunY)), t, entry,
                     (t > 4.9f && t < 5.6f && fmodf(t, 1.7f) > 1.45f) || (t >= 8.9f && fmodf(t, 3.7f) > 3.42f), cam.s);
  if (bloom > 0.02f) drawTorchStick(X(bunX + 40.5f), Y(bunY + 33.5f), cam.s, bloom);
  drawIntroFlame(flameX, flameY, flameScale, t, 1, 1);
  if (kLet > 0.02f) introLayerCam("letters", 14, 68 + 8 * (1 - kLet), 1, kLet, cam, 0);
  if (kRule > 0.02f) {
    introLayerCam("rule", 51, 197, 1, kRule, cam, 0);
    introLayerCamC("diamond", 119, 191, (1 + 0.12f * sinf(t * 2.6f)) * (0.55f + 0.45f * kRule), kRule, cam, 0);
  }
  if (kLet > 0.02f && bloom > 0.02f) {
    drawIntroFlame(flameX, flameY, flameScale, t, 0, 1);
    drawTorchStick(X(bunX + 40.5f), Y(bunY + 33.5f), cam.s, bloom);
    drawIntroFlame(flameX, flameY, flameScale, t, 1, 1);
  }
  if (kPrompt > 0.02f) {
    if (best >= 1) {
      char bl[24];
      snprintf(bl, sizeof(bl), "BEST %dM", (int)floor(best));
      D->drawText(jsRound(X(236 - D->textWidth(bl, 1))), jsRound(Y(206)), bl, 1, 1, 0.85f * kPrompt);
    }
    float pulse = (0.78f + 0.22f * (0.5f + 0.5f * sinf(t * 3.4f))) * kPrompt;
    D->drawCenteredText(jsRound(X(120)), jsRound(Y(219)), "Circle to start", 1, 2, pulse);
    int dxs[2] = {18, 222};
    for (int i = 0; i < 2; i++) {
      int sxp = jsRound(X((float)dxs[i]));
      D->fillTriangle((float)sxp, (float)jsRound(Y(221)), (float)(sxp + 4), (float)jsRound(Y(226)), (float)sxp,
                      (float)jsRound(Y(231)), 1, pulse);
      D->fillTriangle((float)sxp, (float)jsRound(Y(221)), (float)(sxp - 4), (float)jsRound(Y(226)), (float)sxp,
                      (float)jsRound(Y(231)), 1, pulse);
    }
  }
  float moonTxt = seg(t, 0.5f, 1.0f) * (1 - seg(t, 2.2f, 2.65f));
  if (moonTxt > 0.03f) D->fillRect(8, 188, 224, 24, 0, 0.9f * moonTxt);
  introText("The moon went dark.", 120, 194, moonTxt, seg(t, 0.5f, 1.5f));
  float carry = (1 - seg(t, 9.55f, 10.0f));
  if (carry > 0.03f && t > 8.3f) D->fillRect(28, 192, 184, 40, 0, 0.9f * carry);
  introText("Carry its last", 120, 198, carry, seg(t, 8.3f, 9.0f));
  introText("ember home.", 120, 216, carry, seg(t, 8.5f, 9.2f));
  float veil = 0.55f * (1 - seg(t, 0, 0.7f)) + 0.82f * seg(t, 2.62f, 2.88f) * (1 - seg(t, 2.98f, 3.25f)) +
               0.55f * seg(t, 6.65f, 6.9f) * (1 - seg(t, 7.05f, 7.35f));
  if (veil > 0.02f) D->fillRect(0, 0, 240, 240, 0, fminf(0.92f, veil));
  if (t > 5.8f) {
    float flash = 0.32f * expf(-(t - 5.8f) * 6);
    if (flash > 0.02f) D->fillRect(0, 0, 240, 240, 1, flash);
  }
  D->drawText(8, 7, "TAP / CIRCLE TO SKIP", 1, 1, entry * (1 - seg(t, 8.8f, 9.4f)));
}

