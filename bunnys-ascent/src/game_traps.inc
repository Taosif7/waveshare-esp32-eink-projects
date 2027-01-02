struct SpearG {
  float crackX, crackY, edgeX, riserX, topY, stepW, ext, tipX, tipY, r;
  Proj p;
};
SpearG spearGeom(PhaseAt ph, float r) {
  float ext = 0;
  if (!strcmp(ph.name, "TELEGRAPH")) ext = 13;
  else if (!strcmp(ph.name, "THRUST")) ext = 13 + 19 * ph.k;
  else if (!strcmp(ph.name, "HOLD")) ext = 32;
  else if (!strcmp(ph.name, "RETRACT")) ext = 32 * (1 - ph.k);
  Proj p = proj(r);
  float w = 41 * p.sc * (0.55f + 0.45f * fmaxf(0, p.d));
  float edgeX = p.x - w * 0.58f, topY = p.y, riserX = edgeX + w, crackX = riserX - 9, crackY = topY + 10;
  return {crackX, crackY, edgeX, riserX, topY, w, ext, crackX + ext, crackY, r, p};
}
float spikesAmount(PhaseAt ph) {
  if (!strcmp(ph.name, "TELEGRAPH")) return 0.16f;
  if (!strcmp(ph.name, "RISE")) return ph.k;
  if (!strcmp(ph.name, "HOLD")) return 1;
  if (!strcmp(ph.name, "RETRACT")) return 1 - ph.k;
  return 0;
}
struct Reap {
  float delta, opacity;
  const char *mode, *facing;
};
Reap reaperState(PhaseAt ph) {
  if (!strcmp(ph.name, "FADE IN")) return {0.5f, ph.k, "fadein", "toward"};
  if (!strcmp(ph.name, "CHARGE")) return {0.5f - 2.85f * (ph.k * ph.k * 0.35f + ph.k * 0.65f), 1, "charge", "toward"};
  if (!strcmp(ph.name, "TURN")) return {-2.35f - 0.10f * ph.k, 1, "turn", ph.k < 0.5f ? "toward" : "away"};
  if (!strcmp(ph.name, "RUN AWAY")) return {-2.45f + 2.35f * ph.k, 1, "flee", "away"};
  if (!strcmp(ph.name, "FADE OUT")) return {-0.10f + 0.60f * ph.k, 1 - ph.k, "fadeout", "away"};
  return {0.5f, 0, "hidden", "toward"};
}
bool segHitsBox(float x0, float y0, float x1, float y1, float minX, float maxX, float minY, float maxY) {
  float t0 = 0, t1 = 1, dx = x1 - x0, dy = y1 - y0;
  float p[4] = {-dx, dx, -dy, dy}, q[4] = {x0 - minX, maxX - x0, y0 - minY, maxY - y0};
  for (int i = 0; i < 4; i++) {
    if (p[i] == 0) {
      if (q[i] < 0) return false;
    } else {
      float tt = q[i] / p[i];
      if (p[i] < 0) {
        if (tt > t1) return false;
        if (tt > t0) t0 = tt;
      } else {
        if (tt < t0) return false;
        if (tt < t1) t1 = tt;
      }
    }
  }
  return true;
}

struct BrickPatch {
  int dx, dy;
  bool hasComp;
  int cx, cy;
  int nb[2][4];
  int nbN;
};
const BrickPatch BRICK_PATCHES[8] = {
    {0, 0, true, -20, -18, {{33, 0, 26, 17}, {18, -18, 34, 15}}, 2},
    {22, -18, true, -2, -36, {{55, -18, 26, 17}, {40, -36, 34, 15}}, 2},
    {-16, 18, true, -36, 0, {{17, 18, 26, 17}, {-52, 18, 34, 15}}, 2},
    {38, 0, false, 0, 0, {{71, 0, 26, 17}, {60, -18, 34, 15}}, 2},
    {34, -36, false, 0, 0, {{67, -36, 26, 17}, {0, 0, 0, 0}}, 1},
    {-38, -36, false, 0, 0, {{-71, -36, 26, 17}, {-56, -18, 34, 15}}, 2},
    {22, 18, false, 0, 0, {{55, 18, 26, 17}, {0, 0, 0, 0}}, 1},
    {-20, 36, false, 0, 0, {{-53, 36, 26, 17}, {-56, 18, 34, 15}}, 2},
};
const BrickPatch *brickPatch() {
  if (!TC) return nullptr;
  int i = TC->brickPatch;
  if (i < 0 || i >= 8) return nullptr;
  return &BRICK_PATCHES[i];
}
struct BrickG {
  float r, w, h, homeX, homeY, Mx, My, shadowY, landX, angle, shake, shadowK, protrude, loosen, cx, cy;
  bool second, landed, valid;
  const char *mode;
};
BrickG brickGeom(PhaseAt ph, float r, bool second) {
  BrickG z{};
  const BrickPatch *patch = brickPatch();
  if (!patch || (second && !patch->hasComp)) return z;
  float rr = r + (second ? 1 : 0);
  Proj gp = proj(rr), mp = proj(r);
  float w = second ? 30 : 38, hh = second ? 15 : 17;
  float Mx = mp.x - 14, My = mp.y - 76;
  float odx = second ? (float)patch->cx : (float)patch->dx;
  float ody = second ? (float)patch->cy : (float)patch->dy;
  float homeX = Mx + odx, homeY = My + ody;
  float landX = gp.x + fminf(0, odx * 0.6f);
  z.valid = true;
  z.r = rr;
  z.second = second;
  z.w = w;
  z.h = hh;
  z.homeX = homeX;
  z.homeY = homeY;
  z.Mx = Mx;
  z.My = My;
  z.shadowY = gp.y;
  z.landX = landX;
  auto at = [&](float cx, float cy, float angle, const char *mode, float shake, float shadowK, float protrude,
                float loosen) {
    z.cx = cx;
    z.cy = cy;
    z.angle = angle;
    z.mode = mode;
    z.shake = shake;
    z.shadowK = shadowK;
    z.protrude = protrude;
    z.loosen = loosen;
    z.landed = strcmp(mode, "fall") != 0;
    return z;
  };
  auto wallAt = [&](float protrude, float loosen, float shake, float shadowK, float tilt) {
    return at(homeX + 3.5f * protrude, homeY + 2.5f * protrude, (second ? -0.05f : 0.07f) * protrude + tilt, "wall", shake,
              shadowK, protrude, loosen);
  };
  auto fallAt = [&](float d, float startP) {
    float sx = homeX + 3.5f * startP, sy = homeY + 2.5f * startP;
    float ex = landX, ey = gp.y - hh / 2 + 1;
    float ex2 = d * d * (3 - 2 * d);
    return at(sx + (ex - sx) * ex2, sy + (ey - sy) * d * d, second ? -0.11f - 0.34f * d : 0.07f + 0.43f * d, "fall", 0, 1, 0,
              1);
  };
  auto landedAt = [&]() { return at(landX, gp.y - hh / 2 + 1, second ? -0.45f : 0.5f, "landed", 0, 1, 0, 1); };
  if (second) {
    if (!strcmp(ph.name, "IDLE")) return wallAt(0, 0.10f * ph.k, 0, 0.06f * ph.k, 0);
    if (!strcmp(ph.name, "TELEGRAPH")) {
      float sk = ph.k, se = sk * sk * (3 - 2 * sk);
      return wallAt(0.7f * se, se, 0.10f + 1.8f * sk * sk * sk, 0.55f * se, 0);
    }
    if (!strcmp(ph.name, "DROP")) {
      float tk = ph.k;
      return wallAt(0.7f + 0.45f * tk, 1, 0.4f + 1.6f * (1 - tk), 0.55f + 0.45f * tk, -0.06f * tk);
    }
    if (!strcmp(ph.name, "SHATTER")) {
      float dk = fminf(1, ph.k / 0.66f);
      return dk < 1 ? fallAt(dk, 1.15f) : landedAt();
    }
    return landedAt();
  }
  if (!strcmp(ph.name, "IDLE")) return wallAt(0, 0.16f * ph.k, 0, 0.10f * ph.k, 0);
  if (!strcmp(ph.name, "TELEGRAPH")) {
    float k = ph.k, e = k * k * (3 - 2 * k);
    return wallAt(e, e, 0.12f + 2.4f * k * k * k, e, 0);
  }
  if (!strcmp(ph.name, "DROP")) return fallAt(ph.k, 1);
  return landedAt();
}

struct Contact {
  const char *cause;
  float rel;
  bool hit;
};
Contact trapContactAt(TrapCtx &ctx, float tVal, float hVal) {
  TC = &ctx;
  PhaseAt ph = phaseAt(ctx.type, tVal);
  float r = ctx.anchor - hVal;
  if (ctx.type == TrapType::Spear) {
    if (strcmp(ph.name, "THRUST") && strcmp(ph.name, "HOLD")) return {nullptr, 0, false};
    SpearG g = spearGeom(ph, r);
    if (segHitsBox(g.crackX, g.crackY, g.tipX, g.tipY, 130, 160, FEET_Y - 46, FEET_Y + 4)) return {trapCause(ctx.type), r, true};
  } else if (ctx.type == TrapType::Spikes) {
    if (spikesAmount(ph) <= 0.35f) return {nullptr, 0, false};
    if (fabsf(r) < 0.42f) return {trapCause(ctx.type), r, true};
    if (fabsf(r + 1) < 0.42f) return {trapCause(ctx.type), r + 1, true};
  } else if (ctx.type == TrapType::Reaper) {
    Reap gs = reaperState(ph);
    if (strcmp(gs.mode, "charge") || gs.opacity <= 0.55f) return {nullptr, 0, false};
    Proj gp = proj(r + gs.delta);
    if (ellipseHitsBox(gp.x, 30, 44, gp.y + 2, 133, 157, FEET_Y - 43, FEET_Y + 1)) return {trapCause(ctx.type), r + gs.delta, true};
  } else if (ctx.type == TrapType::Bricks) {
    BrickG bricks[2] = {brickGeom(ph, r, false), brickGeom(ph, r, true)};
    for (int ri = 0; ri < 2; ri++) {
      BrickG rk = bricks[ri];
      if (!rk.valid || rk.landed) continue;
      if (ellipseHitsBox(rk.cx, rk.w, rk.h, rk.cy + rk.h / 2, 133, 157, FEET_Y - 43, FEET_Y + 1))
        return {trapCause(ctx.type), rk.r, true};
    }
  }
  return {nullptr, 0, false};
}

CrumbleStep *crumbleStepForN(int n) {
  for (int i = 0; i < trapCount; i++) {
    if (runTraps[i].type != TrapType::Crumble) continue;
    int off = n - jsRound(runTraps[i].anchor);
    if (off >= 0 && off < runTraps[i].crumbleGroup) return &runTraps[i].crumbleSteps[off];
  }
  return nullptr;
}
bool stepGone(int n) {
  CrumbleStep *s = crumbleStepForN(n);
  return s && s->collapsed;
}

void drawBrick(float cx, float cy, float w, float h, float angle, float protrude, int seed, bool inWall,
               float reveal = 1.f) {
  float cosA = cosf(angle), sinA = sinf(angle), b = 2.5f;
  auto pt = [&](float x, float y, float *o) {
    o[0] = cx + x * cosA - y * sinA;
    o[1] = cy + x * sinA + y * cosA;
  };
  float local[8][2] = {{-w / 2 + b, -h / 2}, {w / 2 - b, -h / 2}, {w / 2, -h / 2 + b}, {w / 2, h / 2 - b},
                       {w / 2 - b, h / 2},   {-w / 2 + b, h / 2},  {-w / 2, h / 2 - b},  {-w / 2, -h / 2 + b}};
  float pts[16];
  for (int i = 0; i < 8; i++) pt(local[i][0], local[i][1], pts + i * 2);
  float faceTone = inWall ? 0.13f + (0.17f + 0.26f * protrude) * reveal : 0.46f;
  if (inWall && protrude > 0.03f) {
    float ox = -3.5f * protrude, oy = -2.5f * protrude;
    float a[8], c[8];
    pt(-w / 2 + b, -h / 2, a);
    pt(w / 2 - b, -h / 2, a + 2);
    pt(w / 2 - b + ox, -h / 2 + oy, a + 4);
    pt(-w / 2 + b + ox, -h / 2 + oy, a + 6);
    polyFill(a, 4, 1, 0.85f * (0.25f + 0.75f * reveal));
    pt(-w / 2, -h / 2 + b, c);
    pt(-w / 2, h / 2 - b, c + 2);
    pt(-w / 2 + ox, h / 2 - b + oy, c + 4);
    pt(-w / 2 + ox, -h / 2 + b + oy, c + 6);
    polyFill(c, 4, 1, 0.45f * (0.25f + 0.75f * reveal));
  }
  float outline[16];
  for (int i = 0; i < 8; i++) {
    outline[i * 2] = cx + (pts[i * 2] - cx) * 1.07f;
    outline[i * 2 + 1] = cy + (pts[i * 2 + 1] - cy) * 1.12f;
  }
  polyFill(outline, 8, 0, inWall ? 0.20f + 0.80f * reveal : 1);
  polyFill(pts, 8, 1, faceTone);
  float top[8];
  pt(-w / 2 + b, -h / 2, top);
  pt(w / 2 - b, -h / 2, top + 2);
  pt(w / 2 - b, -h / 2 + 4, top + 4);
  pt(-w / 2 + b, -h / 2 + 4, top + 6);
  polyFill(top, 4, 1, faceTone + 0.30f * reveal);
  float right[8];
  pt(w / 2 - 5, -h / 2 + b, right);
  pt(w / 2, -h / 2 + b, right + 2);
  pt(w / 2, h / 2 - b, right + 4);
  pt(w / 2 - 5, h / 2 - b, right + 6);
  polyFill(right, 4, 0, 0.5f * (0.4f + 0.6f * reveal));
  float under[8];
  pt(-w / 2 + b, h / 2 - 4, under);
  pt(w / 2 - b, h / 2 - 4, under + 2);
  pt(w / 2 - b, h / 2, under + 4);
  pt(-w / 2 + b, h / 2, under + 6);
  polyFill(under, 4, 0, 0.65f * (0.4f + 0.6f * reveal));
  if (reveal > 0.3f) {
    float cOff = (float)(((seed * 13) % 9) - 4);
    float c1[2], c2[2], c3[2], c4[2], c5[2];
    pt(-w / 4 + cOff, -h / 2 + 2, c1);
    pt(-w / 8 + cOff, -1, c2);
    pt(-w / 4 + cOff + 2, h / 2 - 3, c3);
    D->drawTaperedLimb(c1[0], c1[1], c2[0], c2[1], 1.6f, 1.3f, 0);
    D->drawTaperedLimb(c2[0], c2[1], c3[0], c3[1], 1.3f, 1.1f, 0);
    pt(w / 4 - cOff, -h / 2 + 3, c4);
    pt(w / 4 - cOff - 3, 1, c5);
    D->drawTaperedLimb(c4[0], c4[1], c5[0], c5[1], 1.4f, 1.1f, 0, 0.9f);
    float spk[4][2] = {{-0.32f, -0.18f}, {0.05f, -0.30f}, {0.30f, 0.12f}, {-0.12f, 0.22f}};
    for (int i = 0; i < 4; i++) {
      float sp[2];
      pt(spk[i][0] * w + ((seed * 7) % 5) - 2, spk[i][1] * h, sp);
      D->setPixel(jsRound(sp[0]), jsRound(sp[1]), 0);
    }
    float chip[2];
    pt(w / 2 - 1, h / 2 - 1, chip);
    D->fillCircle(jsRound(chip[0]), jsRound(chip[1]), 1.8f, 0);
  }
  polyEdge(pts, 8, 0, inWall ? 1.1f + 1.3f * protrude : 2.2f, inWall ? fmaxf(0.12f, reveal) : 1);
  float t1[2], t2[2];
  pt(-w / 2 + b + 1, -h / 2 + 0.5f, t1);
  pt(w / 2 - b - 1, -h / 2 + 0.5f, t2);
  D->drawTaperedLimb(t1[0], t1[1], t2[0], t2[1], 1.3f + 1.3f * protrude, 1.3f + 1.3f * protrude, 1,
                     inWall ? (0.55f + 0.4f * protrude) * fmaxf(0.15f, reveal) : 0.9f);
}

void cracksAround(float bx, float by, float w, float h, float k, float reveal) {
  if (k <= 0.03f) return;
  float L = 5 + 15 * k;
  int cn[4][2] = {{-1, -1}, {1, -1}, {-1, 1}, {1, 1}};
  for (int i = 0; i < 4; i++) {
    float sx = bx + cn[i][0] * (w / 2 + 1), sy = by + cn[i][1] * (h / 2);
    float ct = 0.30f + 0.70f * reveal;
    D->drawLine(jsRound(sx), jsRound(sy), jsRound(sx + cn[i][0] * L), jsRound(sy + cn[i][1] * L * 0.45f), 0, 0.9f * ct);
    D->drawLine(jsRound(sx + cn[i][0] * L * 0.55f), jsRound(sy + cn[i][1] * L * 0.25f), jsRound(sx + cn[i][0] * L * 0.8f),
                jsRound(sy + cn[i][1] * L * 0.75f), 0, 0.75f * ct);
    D->drawLine(jsRound(sx), jsRound(sy + 1), jsRound(sx + cn[i][0] * L * 0.7f), jsRound(sy + cn[i][1] * L * 0.3f + 1), 1,
                0.35f * ct);
  }
  D->drawThickLine(jsRound(bx - w / 2 - 3), jsRound(by - h / 2 - 1), jsRound(bx + w / 2 + 3), jsRound(by - h / 2 - 1), 0,
                   1 + jsRound(2 * k));
}
void mortarGap(float bx, float by, float w, float h, float p, float reveal) {
  if (p <= 0.03f) return;
  D->fillRect(jsRound(bx - w / 2 - 1), jsRound(by - h / 2 - 1), jsRound(w + 2), jsRound(h + 2), 0, 0.30f + 0.70f * reveal);
}
void brickHoleAt(float hx, float hy, float w, float h) {
  D->fillRect(jsRound(hx - w / 2 - 2), jsRound(hy - h / 2 - 2), jsRound(w + 4), jsRound(h + 4), 0);
  D->ditherFillRect(jsRound(hx - w / 2 + 2), jsRound(hy - h / 2 + 3), jsRound(w - 4), jsRound(h - 5), 0.10f);
  D->fillRect(jsRound(hx - w / 2 - 2), jsRound(hy - h / 2 - 2), jsRound(w + 4), 3, 0);
  D->fillRect(jsRound(hx + w / 2 - 2), jsRound(hy - h / 2), 4, jsRound(h), 0, 0.85f);
  D->drawLine(jsRound(hx - w / 2 - 2), jsRound(hy + h / 2 + 2), jsRound(hx + w / 2 + 2), jsRound(hy + h / 2 + 2), 1, 0.8f);
  D->drawLine(jsRound(hx - w / 2 - 2), jsRound(hy - h / 2 - 2), jsRound(hx - w / 2 - 2), jsRound(hy + h / 2 + 2), 1, 0.4f);
  float chips[5][4] = {{-0.42f, -0.5f, 5, 3}, {0.1f, -0.5f, 7, 2}, {0.44f, 0.2f, 3, 5}, {-0.46f, 0.28f, 3, 4}, {0.28f, 0.5f, 6, 2}};
  for (int i = 0; i < 5; i++)
    D->fillRect(jsRound(hx + chips[i][0] * w), jsRound(hy + chips[i][1] * h), (int)chips[i][2], (int)chips[i][3], 1, 0.5f);
  cracksAround(hx, hy, w, h, 1, 1);
}

void drawBrickWall() {
  PhaseAt ph = phaseAt(TC->type, TC->t);
  float r = TC->anchor - h;
  const BrickPatch *patch = brickPatch();
  float reveal = 1;
  if (!TC->activated && TC->scarCount == 0) return;
  if (!strcmp(ph.name, "IDLE")) reveal = 0.30f * ph.k;
  else if (!strcmp(ph.name, "TELEGRAPH")) reveal = 0.30f + 0.70f * (ph.k * ph.k * (3 - 2 * ph.k));
  BrickG main = brickGeom(ph, r, false), comp = brickGeom(ph, r, true);
  Proj mp0 = proj(r);
  float Mx = mp0.x - 14, My = mp0.y - 76;
  float Px = Mx + (patch ? patch->dx : 0), Py = My + (patch ? patch->dy : 0);
  float loosen = !patch ? 0
                        : (!strcmp(ph.name, "IDLE") ? 0.16f * ph.k
                                                    : (!strcmp(ph.name, "TELEGRAPH") ? ph.k * ph.k * (3 - 2 * ph.k) : 1));
  bool shaking = patch && (!strcmp(ph.name, "TELEGRAPH") || !strcmp(ph.name, "DROP"));
  float rows[4][5] = {{Py - 36, 16, Px - 52, Px + 46, 10},
                      {Py - 18, 16, Px - 60, Px + 52, 0},
                      {Py, 18, Px - 56, Px + 58, 16},
                      {Py + 18, 16, Px - 48, Px + 42, 6}};
  float panelK = fmaxf(0, (reveal - 0.45f) / 0.55f);
  if (panelK > 0)
    for (int ri = 0; ri < 4; ri++) {
      float y = rows[ri][0], rh = rows[ri][1], x0 = rows[ri][2], x1 = rows[ri][3], off = rows[ri][4];
      float joints[8];
      int jn = 0;
      for (float jx = x0 + off; jx < x1 && jn < 8; jx += 40) joints[jn++] = jx;
      float edges[10];
      int en = 0;
      edges[en++] = x0;
      for (int i = 0; i < jn; i++) edges[en++] = joints[i];
      edges[en++] = x1;
      for (int bi = 0; bi < en - 1; bi++) {
        float bx0 = edges[bi], bx1 = edges[bi + 1];
        if (bx1 - bx0 < 8) continue;
        float hash = ((bi * 37 + ri * 17) % 10) / 10.f;
        float edgeFade = (bi == 0 || bi == en - 2) ? 0.6f : 1;
        float rowFade = (ri == 0 || ri == 3) ? 0.72f : 1;
        D->ditherFillRect(jsRound(bx0) + 2, jsRound(y - rh / 2) + 2, jsRound(bx1 - bx0) - 4, (int)rh - 4,
                          (0.19f + hash * 0.10f) * edgeFade * rowFade * panelK);
      }
      D->drawLine(jsRound(x0), jsRound(y - rh / 2), jsRound(x1), jsRound(y - rh / 2), 0, 0.8f * panelK);
      D->drawLine(jsRound(x0), jsRound(y + rh / 2), jsRound(x1), jsRound(y + rh / 2), 0, 0.8f * panelK);
      for (int i = 0; i < jn; i++)
        D->drawLine(jsRound(joints[i]), jsRound(y - rh / 2), jsRound(joints[i]), jsRound(y + rh / 2), 0, 0.75f * panelK);
    }
  for (int si = 0; si < TC->scarCount; si++) {
    int pi = TC->brickScars[si];
    if (pi < 0 || pi >= 8) continue;
    const BrickPatch &v = BRICK_PATCHES[pi];
    brickHoleAt(Mx + v.dx, My + v.dy, 38, 17);
    if (v.hasComp) brickHoleAt(Mx + v.cx, My + v.cy, 30, 15);
  }
  if (main.valid) mortarGap(main.homeX, main.homeY, main.w, main.h, main.protrude, reveal);
  if (comp.valid) mortarGap(comp.homeX, comp.homeY, comp.w, comp.h, comp.protrude, reveal);
  if (patch)
    for (int i = 0; i < patch->nbN; i++) {
      float p = (i ? 0.35f : 0.45f) * loosen;
      mortarGap(Mx + patch->nb[i][0], My + patch->nb[i][1], (float)patch->nb[i][2], (float)patch->nb[i][3], p, reveal);
    }
  if (main.valid) cracksAround(main.homeX, main.homeY, main.w, main.h, loosen, reveal);
  if (comp.valid) cracksAround(comp.homeX, comp.homeY, comp.w, comp.h, loosen * 0.85f, reveal);
  if (patch)
    for (int i = 0; i < patch->nbN; i++)
      cracksAround(Mx + patch->nb[i][0], My + patch->nb[i][1], (float)patch->nb[i][2], (float)patch->nb[i][3], loosen * 0.55f,
                   reveal);
  if (main.valid && strcmp(main.mode, "wall")) brickHoleAt(main.homeX, main.homeY, main.w, main.h);
  if (comp.valid && strcmp(comp.mode, "wall")) brickHoleAt(comp.homeX, comp.homeY, comp.w, comp.h);
  auto wallBrick = [&](float cx, float cy, float w, float hh, float angle, float shake, float protrude, int seed) {
    float jx = shake ? sinf(nowMs / 27 + seed * 2) * shake : 0;
    float jy = shake ? fabsf(sinf(nowMs / 34 + seed)) * shake * 0.45f : 0;
    float jr = shake ? sinf(nowMs / 31 + seed) * shake * 0.02f : 0;
    drawBrick(cx + jx, cy - jy, w, hh, angle + jr, protrude, seed, true, reveal);
  };
  if (patch)
    for (int i = 0; i < patch->nbN; i++) {
      float p = (i ? 0.35f : 0.45f) * loosen;
      float sh = shaking ? loosen * 0.8f : 0;
      wallBrick(Mx + patch->nb[i][0] + 3.5f * p, My + patch->nb[i][1] + 2.5f * p, (float)patch->nb[i][2], (float)patch->nb[i][3],
                0.05f * p, sh, p, 3 + i);
    }
  if (comp.valid && !strcmp(comp.mode, "wall")) wallBrick(comp.cx, comp.cy, comp.w, comp.h, comp.angle, comp.shake, comp.protrude, 2);
  if (main.valid && !strcmp(main.mode, "wall")) wallBrick(main.cx, main.cy, main.w, main.h, main.angle, main.shake, main.protrude, 1);
  bool stirring = !strcmp(ph.name, "IDLE") && ph.k > 0.35f && patch;
  if ((shaking && loosen > 0.12f) || stirring) {
    BrickG bks[2] = {main, comp};
    for (int bi2 = 0; bi2 < 2; bi2++) {
      BrickG bk = bks[bi2];
      if (!bk.valid || strcmp(bk.mode, "wall")) continue;
      int n = stirring ? 3 : 7;
      for (int gi = 0; gi < n; gi++) {
        float fall = fmodf(nowMs / 6 + gi * 17 + bi2 * 29, 36);
        D->setPixel(jsRound(bk.homeX - bk.w / 2 + 4 + gi * (bk.w - 8) / 6 + sinf(gi * 3 + bi2) * 1.5f),
                    jsRound(bk.homeY + bk.h / 2 + 2 + fall), 1);
        if (gi % 2)
          D->setPixel(jsRound(bk.homeX - bk.w / 2 + 6 + gi * (bk.w - 8) / 6), jsRound(bk.homeY + bk.h / 2 + 4 + fall * 0.7f), 1);
      }
    }
  }
  if (main.valid && !strcmp(ph.name, "TELEGRAPH") && ph.k > 0.5f) {
    float pk = (ph.k - 0.5f) / 0.5f;
    int px = jsRound(main.homeX + 12), py = jsRound(main.homeY + 11 + 40 * pk * pk);
    D->fillCircle(px, py, 2, 1, 0.85f);
    D->setPixel(px, py - 4, 1);
    D->setPixel(px + 1, py - 7, 1);
    if (comp.valid && ph.k > 0.78f) {
      float pk2 = (ph.k - 0.78f) / 0.22f;
      int px2 = jsRound(comp.homeX + 8), py2 = jsRound(comp.homeY + 10 + 34 * pk2 * pk2);
      D->fillCircle(px2, py2, 1.6f, 1, 0.8f);
      D->setPixel(px2, py2 - 4, 1);
    }
  }
}

void drawRubblePile(float x, float y, float w, bool dim) {
  D->fillEllipse(jsRound(x), jsRound(y) + 1, (float)jsRound(w * 0.40f), 2, 1, dim ? 0.45f : 0.65f);
  float qs[3][4] = {{-9, 0, 9, 4}, {1, -2, 11, 5}, {9, 0, 7, 3}};
  for (int qi = 0; qi < 3; qi++) {
    float rx2 = x + qs[qi][0] * (w / 38), ry2 = y + qs[qi][1];
    D->fillRect(jsRound(rx2 - qs[qi][2] / 2) - 1, jsRound(ry2 - qs[qi][3]) - 1, (int)qs[qi][2] + 2, (int)qs[qi][3] + 2, 0);
    D->fillRect(jsRound(rx2 - qs[qi][2] / 2), jsRound(ry2 - qs[qi][3]), (int)qs[qi][2], (int)qs[qi][3], 1,
                (dim ? 0.42f : 0.55f) + qi * 0.12f);
    D->drawLine(jsRound(rx2 - qs[qi][2] / 2), jsRound(ry2 - qs[qi][3]), jsRound(rx2 + qs[qi][2] / 2), jsRound(ry2 - qs[qi][3]), 1,
                0.9f);
  }
}

void drawSpearCrack(SpearG g, PhaseAt ph) {
  int rx = jsRound(g.riserX), cy = jsRound(g.crackY), topY = jsRound(g.topY);
  int rumble = (!strcmp(ph.name, "TELEGRAPH") && ((int)floorf(nowMs / 45) % 2)) ? 1 : 0;
  rx += rumble;
  float toneS = fmaxf(0.03f, 0.30f - fabsf(g.r - 0.6f) * 0.055f) * (0.45f + 0.55f * fmaxf(0, g.p.d));
  float ks = fminf(1, (g.stepW - 3) / 28);
  D->ditherFillRect(rx - 3, topY + 3, 3, 12, fminf(0.6f, toneS + 0.24f));
  D->fillRect(rx - 1, topY + 3, 1, 12, 1, 0.55f);
  auto crack = [&](float x0, float y0, float x1, float y1, float tone) {
    D->drawLine((int)(rx + x0 * ks), (int)(cy + y0 + 1), (int)(rx + x1 * ks), (int)(cy + y1 + 1), 1, 0.42f);
    D->drawLine((int)(rx + x0 * ks), (int)(cy + y0), (int)(rx + x1 * ks), (int)(cy + y1), 0, tone);
  };
  crack(-15, -2, -22, -5, 0.9f);
  crack(-22, -5, -27, -6, 0.65f);
  crack(-15, 2, -21, 5, 0.9f);
  crack(-21, 5, -26, 5, 0.65f);
  crack(-8, -3, -11, -6, 0.7f);
  crack(-9, 3, -12, 5, 0.7f);
  crack(-17, 0, -24, -1, 0.6f);
  const float slit[11][2] = {{1, -1}, {-3, -3}, {-9, -2}, {-15, -3}, {-20, -1}, {-21, 0}, {-19, 2}, {-13, 3}, {-7, 2}, {-2, 3}, {1, 1}};
  float a[22], b[22], c[22];
  for (int i = 0; i < 11; i++) {
    a[i * 2] = rx + slit[i][0] * ks;
    a[i * 2 + 1] = cy + slit[i][1];
    b[i * 2] = rx - 1 + slit[i][0] * 0.88f * ks;
    b[i * 2 + 1] = cy + 0.8f + slit[i][1] * 0.72f;
    c[i * 2] = rx - 2 + slit[i][0] * 0.78f * ks;
    c[i * 2 + 1] = cy + 0.6f + slit[i][1] * 0.45f;
  }
  polyFill(a, 11, 1, 0.24f);
  polyFill(b, 11, 0, 0.85f);
  polyFill(c, 11, 0);
  float chips[6][4] = {{-19, -5, 4, 2}, {-12, -5, 5, 2}, {-5, -5, 4, 2}, {-17, 3, 4, 2}, {-10, 3, 5, 2}, {-4, 3, 3, 2}};
  for (int i = 0; i < 6; i++) {
    D->fillRect((int)(rx + chips[i][0] * ks), (int)(cy + chips[i][1]), (int)fmaxf(2, chips[i][2] * ks), (int)chips[i][3], 1, 0.58f);
    D->setPixel((int)(rx + chips[i][0] * ks), (int)(cy + chips[i][1]), 1);
  }
  float n1[4][2] = {{0, -4}, {0, 4}, {-14, -6}, {-7, 5}};
  for (int i = 0; i < 4; i++) {
    D->setPixel((int)(rx + n1[i][0] * ks), (int)(cy + n1[i][1]), 0);
    D->setPixel((int)(rx + n1[i][0] * ks - 1), (int)(cy + n1[i][1]), 0);
  }
  float n2[4][2] = {{-24, -3}, {-23, 3}, {-16, 5}, {-25, 1}};
  for (int i = 0; i < 4; i++) D->setPixel((int)(rx + n2[i][0] * ks), (int)(cy + n2[i][1]), 0);
  float n3[3][2] = {{-22, -1}, {-10, -6}, {-18, 4}};
  for (int i = 0; i < 3; i++) D->setPixel((int)(rx + n3[i][0] * ks), (int)(cy + n3[i][1]), 1);
}
void drawSpearCrackLip(SpearG g) {
  if (g.riserX > 134) return;
  int rx = jsRound(g.riserX), cy = jsRound(g.crackY);
  float lip[12] = {(float)rx - 7, (float)cy - 2, (float)rx - 3, (float)cy - 3, (float)rx + 1, (float)cy - 2,
                   (float)rx + 1, (float)cy + 2, (float)rx - 3, (float)cy + 3, (float)rx - 7, (float)cy + 2};
  polyFill(lip, 6, 0);
  float chips[2][4] = {{-6, -5, 4, 2}, {-5, 3, 4, 2}};
  for (int i = 0; i < 2; i++) {
    D->fillRect(rx + (int)chips[i][0], cy + (int)chips[i][1], (int)chips[i][2], (int)chips[i][3], 1, 0.58f);
    D->setPixel(rx + (int)chips[i][0] + 1, cy + (int)chips[i][1] - 1, 1);
  }
}

void drawBrickDebris(PhaseAt ph, float r) {
  for (int si = 0; si < TC->scarCount; si++) {
    int pi = TC->brickScars[si];
    if (pi < 0 || pi >= 8) continue;
    const BrickPatch &v = BRICK_PATCHES[pi];
    Proj pA = proj(r), pB = proj(r + 1);
    drawRubblePile(pA.x + fminf(0, v.dx * 0.6f), pA.y, 38, true);
    if (v.hasComp) drawRubblePile(pB.x + fminf(0, v.cx * 0.6f), pB.y, 30, true);
  }
  BrickG rks[2] = {brickGeom(ph, r, false), brickGeom(ph, r, true)};
  for (int idx = 0; idx < 2; idx++) {
    BrickG rk = rks[idx];
    if (!rk.valid || strcmp(rk.mode, "landed")) continue;
    float sk;
    if (!strcmp(ph.name, "COOLDOWN")) sk = 1;
    else if (idx == 0) sk = fminf(1, ph.k * 1.7f);
    else sk = fmaxf(0, (ph.k - 0.66f) / 0.34f);
    for (int fi3 = 0; fi3 < 7; fi3++) {
      float fa = fi3 * 0.9f + 0.4f, fd = sk * (11 + fi3 * 2.2f);
      float fx3 = rk.landX + cosf(fa) * fd;
      float fy3 = rk.shadowY - 2 - sinf(fminf(1, sk) * 3.14159265f) * (6 + fi3 % 3 * 3) + sk * sk * 5;
      float fw = (rk.w * 0.30f) - (fi3 % 3) * 2.2f, fh2 = fw * 0.45f;
      float fang = fi3 * 0.7f + sk * 1.2f, fc = cosf(fang), fs3 = sinf(fang);
      float loc[4][2] = {{-fw / 2, -fh2 / 2}, {fw / 2, -fh2 / 2}, {fw / 2, fh2 / 2}, {-fw / 2, fh2 / 2}};
      float shard[8], halo[8];
      for (int i = 0; i < 4; i++) {
        shard[i * 2] = fx3 + loc[i][0] * fc - loc[i][1] * fs3;
        shard[i * 2 + 1] = fy3 + loc[i][0] * fs3 + loc[i][1] * fc;
        halo[i * 2] = fx3 + (shard[i * 2] - fx3) * 1.25f;
        halo[i * 2 + 1] = fy3 + (shard[i * 2 + 1] - fy3) * 1.35f;
      }
      polyFill(halo, 4, 0);
      polyFill(shard, 4, 1, 0.55f + ((fi3 * 37) % 40) / 100.f);
      D->drawLine(jsRound(shard[0]), jsRound(shard[1]), jsRound(shard[2]), jsRound(shard[3]), 1);
    }
    if (sk > 0 && sk < 0.7f)
      for (int du = 0; du < 6; du++)
        D->setPixel(jsRound(rk.landX - 14 + du * 5.5f + sk * 8 * (du % 2 ? 1 : -1)),
                    jsRound(rk.shadowY - 4 - ((du * 7) % 9) - sk * 6), 1);
    drawRubblePile(rk.landX, rk.shadowY, rk.w, false);
  }
}

void drawTrapBase() {
  PhaseAt ph = phaseAt(TC->type, TC->t);
  float r = TC->anchor - h;
  if (TC->type == TrapType::Spear) {
    SpearG g = spearGeom(ph, r);
    drawSpearCrack(g, ph);
    if (!strcmp(ph.name, "TELEGRAPH")) {
      int hintY = jsRound(g.crackY), hintEnd = jsRound(g.crackX + 32), hintStart = jsRound(g.crackX);
      D->drawThickLine(hintStart, hintY, hintEnd, hintY, 0, 3);
      D->drawThickLine(hintEnd, hintY - 3, hintEnd, hintY + 3, 0, 3);
      for (int hx3 = hintStart; hx3 < hintEnd; hx3 += 9) D->drawThickLine(hx3, hintY, hx3 + 5 < hintEnd ? hx3 + 5 : hintEnd, hintY, 1, 2);
      D->drawLine(hintEnd, hintY - 3, hintEnd, hintY + 3, 1);
      for (int di = 0; di < 7; di++) {
        float drift = fmodf(nowMs / 7 + di * 11, 24);
        D->setPixel(jsRound(g.riserX + 2 + drift * 0.7f), jsRound(g.crackY - 2 + sinf(di * 3 + nowMs / 120) * 2.5f), 1);
        if (di % 2) D->setPixel(jsRound(g.riserX - 16 + di * 2), jsRound(g.crackY + 4 + drift * 0.45f), 1);
      }
    }
  } else if (TC->type == TrapType::Spikes) {
    for (int off = 0; off < 2; off++) {
      Proj p = proj(r + off);
      int count = off ? 3 : 5;
      for (int i = 0; i < count; i++) {
        int hx = jsRound(p.x - 16 + i * (32.f / (count - 1 ? count - 1 : 1)));
        D->fillEllipse(hx, jsRound(p.y) + 2, 4, 2, 0);
        D->drawLine(hx - 5, jsRound(p.y) + 4, hx + 5, jsRound(p.y) + 4, 0, 0.8f);
      }
      if (!strcmp(ph.name, "TELEGRAPH") && ((int)floorf(nowMs / 160) % 2) == 0) {
        D->drawLine(jsRound(p.x) - 14, jsRound(p.y) - 16, jsRound(p.x) - 17, jsRound(p.y) - 21, 1);
        D->drawLine(jsRound(p.x), jsRound(p.y) - 18, jsRound(p.x), jsRound(p.y) - 24, 1);
        D->drawLine(jsRound(p.x) + 14, jsRound(p.y) - 16, jsRound(p.x) + 17, jsRound(p.y) - 21, 1);
      }
    }
  } else if (TC->type == TrapType::Bricks) {
    BrickG rks[2] = {brickGeom(ph, r, false), brickGeom(ph, r, true)};
    for (int i = 0; i < 2; i++) {
      BrickG rk = rks[i];
      if (!rk.valid || rk.shadowK <= 0.02f) continue;
      float k = rk.shadowK;
      float shX = rk.cx + (rk.landX - rk.cx) * k * 0.75f;
      int srw = jsRound((4 + rk.w * 0.42f) * k);
      D->fillEllipse(jsRound(shX), jsRound(rk.shadowY) + 3, (float)(srw < 2 ? 2 : srw), 2, 0, 0.3f + 0.7f * k);
      D->fillEllipse(jsRound(shX), jsRound(rk.shadowY) + 3, (float)(jsRound(srw * 0.55f) < 1 ? 1 : jsRound(srw * 0.55f)), 1, 0);
      D->drawEllipseArc(jsRound(shX), jsRound(rk.shadowY) + 3, srw < 2 ? 2 : srw, 3, 0.15f * 3.14159265f, 0.85f * 3.14159265f, 1, 1,
                        0.5f);
    }
    drawBrickDebris(ph, r);
  } else if (TC->type == TrapType::Crumble) {
    for (int si = 0; si < TC->crumbleGroup; si++) {
      CrumbleStep &s = TC->crumbleSteps[si];
      if (s.collapsed) continue;
      Proj p2 = proj(r + s.off);
      int cx2 = jsRound(p2.x), cy2 = jsRound(p2.y);
      float reach = 8 + fminf(1, s.t / 0.9f) * 15;
      bool onIt = s.stepped && fabsf(r + s.off) < 0.45f;
      int wob = onIt ? (((int)floorf(nowMs / 60) % 2) ? 1 : 0) : 0;
      D->drawThickLine(cx2 - (int)reach, cy2 + 2 + wob, cx2 + (int)reach, cy2 + 3 - wob, 1, 1);
      D->drawThickLine(cx2 - (int)reach, cy2 + 1 + wob, cx2 - 3, cy2 + 3, 0, 3);
      D->drawThickLine(cx2 - 3, cy2 + 3, cx2 + 5, cy2 + 1 - wob, 0, 3);
      D->drawThickLine(cx2 + 5, cy2 + 1, cx2 + (int)reach, cy2 + 4 + wob, 0, 3);
      D->fillTriangle((float)cx2 - 4, (float)cy2, (float)cx2 + 4, (float)cy2, (float)cx2, cy2 + 5 + reach * 0.3f, 0);
      D->drawLine(cx2 - 3, cy2 + 3, cx2 - 7, (int)(cy2 + 3 + reach * 0.5f), 0);
      D->drawLine(cx2 + 5, cy2 + 1, cx2 + 9, (int)(cy2 + 1 + reach * 0.45f), 0);
      D->drawLine(cx2 + 1, cy2 + 2, cx2 + 1, (int)(cy2 + 2 + reach * 0.6f), 0);
      if (onIt)
        for (int ci = 0; ci < 4; ci++) D->setPixel(cx2 - 12 + ci * 8, cy2 + 6 + (int)fmodf(nowMs / 7 + ci * 11, 14), 1);
    }
  }
}

bool trapBehindHero(TrapType type) {
  return type == TrapType::Spear || type == TrapType::Spikes || type == TrapType::Reaper;
}

void drawReaper(float r, PhaseAt ph) {
  Reap gs = reaperState(ph);
  Proj gp = proj(r + gs.delta);
  int gx = jsRound(gp.x), feetY = jsRound(gp.y) + 2;
  if (!strcmp(gs.mode, "hidden") || gs.opacity <= 0.03f) {
    D->fillEllipse(gx - 4, feetY - 36, 1.6f, 2.4f, 1, 0.45f);
    D->fillEllipse(gx + 4, feetY - 36, 1.6f, 2.4f, 1, 0.45f);
    return;
  }
  float op = gs.opacity;
  bool toward = !strcmp(gs.facing, "toward");
  bool turning = !strcmp(gs.mode, "turn");
  bool running = !strcmp(gs.mode, "charge") || !strcmp(gs.mode, "flee");
  float runPh = nowMs / 88;
  float bob = running ? -fabsf(sinf(runPh)) * 3 : (turning ? 2 : sinf(nowMs / 420) * 1.2f);
  float topY = feetY - 44 + bob;
  float trail = !strcmp(gs.mode, "charge") ? -4 : (!strcmp(gs.mode, "flee") ? 4 : 0);
  float sway = sinf(nowMs / (running ? 150 : 360)) * 1.6f;
  float raised[4][2] = {{(float)gx - 17, topY - 9}, {(float)gx + 14, feetY - 5 + bob * 0.4f},
                        {(float)gx - 31, topY + 13}, {(float)gx - 20, topY + 3}};
  float bAng = running ? 0.055f * sinf(runPh - 0.85f) : 0.02f * sinf(nowMs / 360);
  float bX = running ? sinf(runPh - 0.85f) * 1.7f : sinf(nowMs / 360) * 0.8f;
  float bY = running ? -fabsf(sinf(runPh - 0.6f)) * 1.7f : 0;
  auto slungPt = [&](float qx, float qy, float *o) {
    float cx = (float)gx, cy = topY + 20, dx = qx - cx, dy = qy - cy;
    float ca = cosf(bAng), sa = sinf(bAng);
    o[0] = cx + dx * ca - dy * sa + bX;
    o[1] = cy + dx * sa + dy * ca + bY;
  };
  float slung[4][2];
  slungPt((float)gx + 13, topY - 7, slung[0]);
  slungPt((float)gx - 16, feetY - 6 + bob * 0.3f, slung[1]);
  slungPt((float)gx + 30, topY + 15, slung[2]);
  slungPt((float)gx + 18, topY + 3, slung[3]);
  float sc[4][2];
  if (turning) {
    float tk = ph.k;
    tk = tk * tk * (3 - 2 * tk);
    for (int i = 0; i < 4; i++) {
      sc[i][0] = raised[i][0] + (slung[i][0] - raised[i][0]) * tk;
      sc[i][1] = raised[i][1] + (slung[i][1] - raised[i][1]) * tk;
    }
  } else {
    for (int i = 0; i < 4; i++) {
      sc[i][0] = toward ? raised[i][0] : slung[i][0];
      sc[i][1] = toward ? raised[i][1] : slung[i][1];
    }
  }
  auto drawScythe = [&]() {
    float sgn = sc[2][0] >= sc[0][0] ? 1.f : -1.f;
    float blade[12] = {sc[0][0], sc[0][1],
                       (sc[0][0] + sc[2][0]) / 2 + sgn * 6, (sc[0][1] + sc[2][1]) / 2 - 3,
                       sc[2][0], sc[2][1],
                       (sc[2][0] + sc[3][0]) / 2 + sgn * 1, (sc[2][1] + sc[3][1]) / 2 + 1,
                       sc[3][0], sc[3][1],
                       (sc[3][0] + sc[0][0]) / 2 + sgn * 1.5f, (sc[3][1] + sc[0][1]) / 2 + 2};
    float halo[12];
    for (int i = 0; i < 6; i++) {
      halo[i * 2] = (float)gx + (blade[i * 2] - gx) * 1.10f;
      halo[i * 2 + 1] = blade[i * 2 + 1] - 1;
    }
    polyFill(halo, 6, 0, op);
    polyFill(blade, 6, 1, op);
    D->drawTaperedLimb(sc[0][0], sc[0][1], sc[1][0], sc[1][1], 5.6f, 4.8f, 0, op);
    D->drawTaperedLimb(sc[0][0], sc[0][1], sc[1][0], sc[1][1], 3.2f, 2.7f, 1, op);
  };
  auto drawStrap = [&](float a) {
    if (a <= 0.03f) return;
    float x0 = (float)gx - 11 + sway * 0.3f, y0 = topY + 14, x1 = (float)gx + 12, y1 = feetY - 13;
    D->drawTaperedLimb(x0, y0, x1, y1, 4.6f, 4.6f, 0, op * a);
    D->drawTaperedLimb(x0, y0, x1, y1, 3.0f, 3.0f, 1, 0.30f * op * a);
    D->drawTaperedLimb(x0, y0 - 1.8f, x1, y1 - 1.8f, 1.1f, 1.1f, 1, 0.55f * op * a);
    float bx = (x0 + x1) / 2 + 1, by = (y0 + y1) / 2;
    D->fillRect(jsRound(bx - 2), jsRound(by - 2), 4, 4, 0, op * a);
    D->drawRect(jsRound(bx - 2), jsRound(by - 2), 4, 4, 1, 0.8f * op * a);
  };
  bool scytheOnBack = !toward;
  if (!scytheOnBack) drawScythe();
  float hem[12];
  for (int hi = 0; hi <= 5; hi++) {
    float hx2 = (float)gx - 15 + hi * 6 + trail + sway * (hi / 5.f);
    float kick = running ? sinf(runPh + hi * 1.25f) * 2.6f : sinf(nowMs / 330 + hi) * 1.1f;
    hem[hi * 2] = hx2;
    hem[hi * 2 + 1] = feetY - 2 - fabsf(kick) - (hi % 2 ? 2.5f : 0);
  }
  float shW = toward ? 14 : 15;
  float robe[34];
  int rn = 0;
  auto rp = [&](float x, float y) {
    robe[rn++] = x;
    robe[rn++] = y;
  };
  rp((float)gx - 8 + sway * 0.3f, topY + 2);
  rp((float)gx + 2, topY - 1);
  rp((float)gx + 10 + sway * 0.3f, topY + 3);
  rp((float)gx + shW, topY + 13);
  rp((float)gx + 15 + trail * 0.5f, topY + 26);
  for (int hi = 5; hi >= 0; hi--) rp(hem[hi * 2], hem[hi * 2 + 1]);
  rp((float)gx - 15 + trail * 0.5f, topY + 26);
  rp((float)gx - shW, topY + 13);
  int robeN = rn / 2;
  float robeHalo[34];
  for (int i = 0; i < robeN; i++) {
    robeHalo[i * 2] = (float)gx + (robe[i * 2] - gx) * 1.09f;
    robeHalo[i * 2 + 1] = robe[i * 2 + 1] - 0.8f;
  }
  polyFill(robeHalo, robeN, 1, 0.85f * op);
  polyFill(robe, robeN, 0, op);
  if (toward && !turning) {
    float fos[3] = {-7, 0, 7};
    for (int fi = 0; fi < 3; fi++) {
      float fo = fos[fi];
      float drift = sinf(runPh * 0.7f + fi * 1.8f) * (running ? 2 : 0.8f);
      D->drawTaperedLimb((float)gx + fo * 0.7f, topY + 17, (float)gx + fo + trail + drift, feetY - 7, 1.4f, 1.8f, 1,
                         0.34f * op);
    }
  } else {
    D->drawEllipseArc((float)gx, topY + 13, 13.5f, 7, 0.08f * 3.14159265f, 0.92f * 3.14159265f, 1, 1.5f, 0.40f * op);
    D->drawEllipseArc((float)gx, topY + 15, 11, 6, 0.12f * 3.14159265f, 0.88f * 3.14159265f, 1, 1.2f, 0.22f * op);
    float fos[5] = {-10, -5, 0, 5, 10};
    for (int fi = 0; fi < 5; fi++) {
      float fo = fos[fi];
      float drift = sinf(runPh * 0.7f + fi * 1.5f) * (running ? 2.2f : 0.9f);
      float mx = (float)gx + fo * 0.82f + drift * 0.5f, my = (topY + 19 + feetY - 8) / 2;
      D->drawTaperedLimb((float)gx + fo * 0.62f, topY + 19, mx, my, 1.3f, 1.5f, 1, (fo == 0 ? 0.42f : 0.26f) * op);
      D->drawTaperedLimb(mx, my, (float)gx + fo + trail + drift, feetY - 8, 1.5f, 1.9f, 1, (fo == 0 ? 0.42f : 0.26f) * op);
    }
  }
  if (scytheOnBack) {
    drawStrap(turning ? fminf(1, (ph.k - 0.5f) * 2.4f) : 1);
    drawScythe();
  }
  if (running || turning) {
    int toeDir = toward ? 1 : -1;
    int sds[2] = {-1, 1};
    for (int si = 0; si < 2; si++) {
      int sd = sds[si];
      float stride = sinf(runPh + (sd > 0 ? 3.14159265f : 0));
      float fx = (float)gx + sd * 6 + stride * (!strcmp(gs.mode, "charge") ? 6 : -6);
      float fy = feetY - 1 - fmaxf(0, cosf(runPh + (sd > 0 ? 3.14159265f : 0))) * 3;
      D->drawTaperedLimb(fx - toeDir * 3, fy, fx + toeDir * 4, fy, 3.4f, 2.6f, 0, op);
      D->drawTaperedLimb(fx - toeDir * 3, fy, fx + toeDir * 4, fy, 2, 1.6f, 1, op);
      D->setPixel(jsRound(fx + toeDir * 5), jsRound(fy), 1);
      D->setPixel(jsRound(fx + toeDir * 5), jsRound(fy - 2), 1);
    }
  }
  float headX = (float)gx + (toward ? 1 : -1), headY = topY + 10;
  float squash = turning ? 0.55f + 0.45f * fabsf(2 * ph.k - 1) : 1;
  if (toward) {
    D->fillEllipse(headX, headY, 10.5f * squash, 12, 0, op);
    D->drawEllipseArc(headX, headY, 10.5f * squash, 12, 3.14159265f * 0.95f, 3.14159265f * 2.05f, 1, 2, 0.9f * op);
    D->fillEllipse(headX, headY - 1, 7 * squash, 8.2f, 1, op);
    D->fillRect(jsRound(headX - 4.5f * squash), jsRound(headY + 5), (int)fmaxf(2, (float)jsRound(9 * squash)), 5, 1, op);
    D->fillEllipse(headX - 3.4f * squash, headY - 1, 2.2f, 3.1f, 0, op);
    D->fillEllipse(headX + 3.4f * squash, headY - 1, 2.2f, 3.1f, 0, op);
    D->fillTriangle(headX, headY + 1.5f, headX - 1.6f, headY + 4.6f, headX + 1.6f, headY + 4.6f, 0, op);
    D->drawLine(jsRound(headX - 4 * squash), jsRound(headY + 7), jsRound(headX + 4 * squash), jsRound(headY + 7), 0, op);
    int txs[4] = {-3, -1, 1, 3};
    for (int i = 0; i < 4; i++)
      D->drawLine(jsRound(headX + txs[i] * squash), jsRound(headY + 5.6f), jsRound(headX + txs[i] * squash),
                  jsRound(headY + 8.6f), 0, op);
  } else {
    float hw2 = 10.5f * squash;
    float hood[18] = {headX - hw2, headY + 9, headX - hw2 - 1, headY - 1, headX - hw2 * 0.62f, headY - 9,
                      headX + 1, headY - 12.5f, headX + hw2 * 0.72f, headY - 10, headX + hw2 + 3.5f,
                      headY - 5 + trail * 0.4f, headX + hw2, headY + 3, headX + hw2 * 0.6f, headY + 11,
                      headX - hw2 * 0.55f, headY + 11};
    float hoodHalo[18];
    for (int i = 0; i < 9; i++) {
      hoodHalo[i * 2] = headX + (hood[i * 2] - headX) * 1.10f;
      hoodHalo[i * 2 + 1] = hood[i * 2 + 1] - 0.8f;
    }
    polyFill(hoodHalo, 9, 1, 0.60f * op);
    polyFill(hood, 9, 0, op);
    for (int ri = 1; ri < 5; ri++)
      D->drawTaperedLimb(hood[ri * 2], hood[ri * 2 + 1], hood[(ri + 1) * 2], hood[(ri + 1) * 2 + 1], 1.5f, 1.5f, 1,
                         0.8f * op);
    float ffs[4] = {-0.72f, -0.3f, 0.18f, 0.62f};
    for (int fi = 0; fi < 4; fi++) {
      float ff = ffs[fi];
      float drift = sinf(runPh * 0.7f + fi * 1.7f) * (running ? 1.4f : 0.6f);
      D->drawTaperedLimb(headX + 1, headY - 10, headX + ff * hw2 + drift * 0.4f, headY - 1, 1.2f, 1.4f, 1, 0.30f * op);
      D->drawTaperedLimb(headX + ff * hw2 + drift * 0.4f, headY - 1, headX + ff * hw2 * 1.05f + drift, headY + 10, 1.4f,
                         1.6f, 1, 0.24f * op);
    }
    D->drawEllipseArc(headX, headY + 4, hw2 * 0.92f, 8, 0.15f * 3.14159265f, 0.85f * 3.14159265f, 1, 1.3f, 0.38f * op);
  }
  if (toward) {
    float hfs[2] = {0.42f, 0.74f};
    for (int i = 0; i < 2; i++) {
      float hf = hfs[i];
      float hx3 = sc[0][0] + (sc[1][0] - sc[0][0]) * hf;
      float hy3 = sc[0][1] + (sc[1][1] - sc[0][1]) * hf;
      D->fillCircle(jsRound(hx3), jsRound(hy3), 3.4f, 0, op);
      D->fillCircle(jsRound(hx3), jsRound(hy3), 2.3f, 1, op);
      for (int fi2 = -1; fi2 <= 1; fi2++)
        D->drawLine(jsRound(hx3), jsRound(hy3), jsRound(hx3 + fi2 * 3), jsRound(hy3 + 4), 1, op);
    }
  } else {
    int sds[2] = {-1, 1};
    for (int si = 0; si < 2; si++) {
      int sd = sds[si];
      float swing = sinf(runPh + (sd > 0 ? 0 : 3.14159265f)) * (running ? 4.5f : 1.2f);
      float shx = (float)gx + sd * 13, shy = topY + 16;
      float hdx = (float)gx + sd * 16 + swing * 0.5f, hdy = topY + 29 + fabsf(swing) * 0.35f;
      float sleeve[8] = {shx, shy, hdx + sd * 3, hdy - 2, hdx + sd * 1, hdy + 4, (float)gx + sd * 11, topY + 27};
      polyFill(sleeve, 4, 0, op);
      D->drawTaperedLimb(shx, shy, hdx + sd * 2, hdy - 1, 1.4f, 1.4f, 1, 0.40f * op);
      D->fillCircle(jsRound(hdx), jsRound(hdy), 2.9f, 0, op);
      D->fillCircle(jsRound(hdx), jsRound(hdy), 1.9f, 1, op);
      for (int fi3 = -1; fi3 <= 1; fi3++)
        D->drawLine(jsRound(hdx), jsRound(hdy), jsRound(hdx + fi3 * 2.4f), jsRound(hdy + 4), 1, op);
    }
  }
  if (turning)
    for (int di = 0; di < 6; di++)
      D->setPixel(jsRound((float)gx - 12 + di * 5 + sinf(di * 3) * 2), jsRound(feetY - 1 - fmodf(nowMs / 7 + di * 9, 8)),
                  1);
}

void drawTrapBody() {
  PhaseAt ph = phaseAt(TC->type, TC->t);
  float r = TC->anchor - h;
  if (TC->type == TrapType::Spear) {
    SpearG g = spearGeom(ph, r);
    if (g.ext > 1) {
      float sy2 = g.crackY, mouthX = g.riserX + 1, headBaseX = g.tipX - 12;
      if (g.tipX > mouthX) {
        if (headBaseX > mouthX - 3) {
          float shaftX = fmaxf(mouthX - 3, headBaseX - 24);
          D->drawTaperedLimb(shaftX, sy2, headBaseX, sy2, 5, 5, 0);
          D->drawTaperedLimb(shaftX, sy2, headBaseX, sy2, 3, 3, 1);
          D->drawLine(jsRound(shaftX), jsRound(sy2 + 1), jsRound(headBaseX), jsRound(sy2 + 1), 0, 0.75f);
          float colX = headBaseX - 2;
          if (colX >= mouthX + 1) {
            D->drawTaperedLimb(colX, sy2 - 5, colX, sy2 + 5, 4.5f, 4.5f, 0);
            D->drawTaperedLimb(colX, sy2 - 4, colX, sy2 + 4, 2.2f, 2.2f, 1);
          }
        }
        float clipX = fmaxf(headBaseX, mouthX);
        float hOut = 7 * (g.tipX + 1.5f - clipX) / 13.5f, hIn = 5.2f * (g.tipX - clipX) / 12;
        D->fillTriangle(g.tipX + 1.5f, sy2, clipX, sy2 - hOut, clipX, sy2 + hOut, 0);
        D->fillTriangle(g.tipX, sy2, clipX, sy2 - hIn, clipX, sy2 + hIn, 1);
        D->drawLine(jsRound(g.tipX - 2), jsRound(sy2), jsRound(clipX), jsRound(sy2), 0);
      }
      drawSpearCrackLip(g);
      if (!strcmp(ph.name, "THRUST") || (!strcmp(ph.name, "HOLD") && ph.k < 0.4f)) {
        for (int di2 = 0; di2 < 7; di2++) {
          float da2 = di2 * 2.4f + floorf(nowMs / 60);
          float dr2 = 5 + fmodf(di2 * 7 + floorf(nowMs / 40), 9);
          D->setPixel(jsRound(g.riserX + 3 + cosf(da2) * dr2), jsRound(sy2 + sinf(da2) * dr2 * 0.55f), 1);
        }
      }
      if (!strcmp(ph.name, "TELEGRAPH")) {
        int gl = 3 + jsRound(2 * (0.5f + 0.5f * sinf(nowMs / 90)));
        int glx = jsRound(g.tipX), gly = jsRound(sy2);
        D->drawLine(glx - gl, gly, glx + gl, gly, 1);
        D->drawLine(glx, gly - gl, glx, gly + gl, 1);
      }
    } else {
      drawSpearCrackLip(g);
    }
  } else if (TC->type == TrapType::Spikes) {
    float amt = spikesAmount(ph);
    if (amt > 0.02f)
      for (int off = 0; off < 2; off++) {
        Proj p = proj(r + off);
        int count = off ? 3 : 5;
        int shake = !strcmp(ph.name, "TELEGRAPH") ? (((int)floorf(nowMs / 50) % 2) ? 1 : -1) : 0;
        for (int i = 0; i < count; i++) {
          int hx = jsRound(p.x - 16 + i * (32.f / (count - 1 ? count - 1 : 1))) + shake;
          int hh = jsRound(19 * amt), by = jsRound(p.y) + 2;
          D->fillTriangle((float)(hx - 5), (float)by, (float)(hx + 5), (float)by, (float)hx, (float)(by - hh), 0);
          D->fillTriangle((float)(hx - 3), (float)by, (float)(hx + 3), (float)by, (float)hx, (float)(by - hh), 1);
          if (amt > 0.5f) D->drawLine(hx, by - hh + 3, hx, by - 3, 0, 0.7f);
        }
      }
  } else if (TC->type == TrapType::Reaper) {
    drawReaper(r, ph);
  } else if (TC->type == TrapType::Bricks) {
    BrickG rks[2] = {brickGeom(ph, r, false), brickGeom(ph, r, true)};
    for (int idx = 0; idx < 2; idx++) {
      BrickG rk = rks[idx];
      if (!rk.valid || strcmp(rk.mode, "fall")) continue;
      for (int di3 = 0; di3 < 5; di3++)
        D->setPixel(jsRound(rk.cx - rk.w / 2 + 4 + di3 * (rk.w - 8) / 4), jsRound(rk.cy - rk.h / 2 - 3 - di3 * 5), 1);
      drawBrick(rk.cx, rk.cy, rk.w, rk.h, rk.angle, 0, idx + 1, false);
    }
  } else if (TC->type == TrapType::Crumble) {
    bool any = false;
    for (int i = 0; i < TC->crumbleGroup; i++)
      if (TC->crumbleSteps[i].collapsed) any = true;
    if (!any) return;
    for (int ci = 0; ci < TC->crumbleGroup; ci++) {
      CrumbleStep &cs = TC->crumbleSteps[ci];
      if (!cs.collapsed) continue;
      Proj p3 = proj(r + cs.off);
      float age = cs.age;
      for (int chi = 0; chi < 7; chi++) {
        float cf = 0.82f + chi * 0.07f;
        float fall = 2 + 190 * powf(fmaxf(0, age - 0.07f), 2) * cf + chi * 2;
        int chx = jsRound(p3.x - 22 + chi * 7 + sinf(age * 3 + chi) * 2);
        int chy = jsRound(p3.y + 3 + fall);
        if (chy > 246) continue;
        int cw = 8 - (chi % 3) * 2, chh = 5 + (chi % 2) * 2;
        int tumble = ((int)floorf(age * 9 + chi)) % 2;
        float chunk[12] = {(float)chx, (float)chy + 1, (float)chx + 2, (float)chy - 1, (float)(chx + cw - 1), (float)chy,
                           (float)(chx + cw), (float)(chy + chh - 1), (float)(chx + cw - 3), (float)(chy + chh),
                           (float)(chx + 1), (float)(chy + chh - 1)};
        float halo[12];
        for (int i = 0; i < 6; i++) {
          halo[i * 2] = chx + cw / 2.f + (chunk[i * 2] - chx - cw / 2.f) * 1.3f;
          halo[i * 2 + 1] = chy + chh / 2.f + (chunk[i * 2 + 1] - chy - chh / 2.f) * 1.35f;
        }
        polyFill(halo, 6, 0);
        polyFill(chunk, 6, 1, tumble ? 0.72f : 0.92f);
        D->drawLine(chx + 2, chy - 1, chx + cw - 1, chy, 1);
        D->drawLine(chx + 2, chy + 2, chx + cw - 3, chy + chh - 1, 0, 0.8f);
        if (age > 0.12f && age < 0.8f) D->setPixel(chx + 2, chy - 4 - chi, 1);
      }
    }
  }
}

const float FLAME_FLICKER[8][3] = {{1.00f, 1.00f, 0.0f}, {1.13f, 0.92f, 1.7f}, {0.93f, 1.07f, -1.5f},
                                   {1.19f, 0.87f, 2.5f}, {1.03f, 0.98f, -0.7f}, {1.15f, 0.93f, -2.1f},
                                   {0.95f, 1.05f, 0.9f}, {1.09f, 0.90f, 1.3f}};
int flameBeat() { return ((int)floorf(nowMs / 95)) % 8; }

void drawFlame(float bx, float by) {
  const float *f = FLAME_FLICKER[flameBeat()];
  float speed = fminf(1, fabsf(velSm) / 2.3f);
  float H = 23 * f[0] * (1 + 0.15f * walkW + 0.10f * speed);
  float W = 14.5f * f[1] * (1 + 0.07f * walkW);
  float curl = f[2] + sinf(nowMs / 310) * 1.3f + velSm * 2.7f;
  if (curl > 9) curl = 9;
  if (curl < -8) curl = -8;
  int beat = flameBeat();
  float pts[16];
  if (beat == 1 || beat == 3 || beat == 5) {
    float side = beat == 5 ? -1.f : 1.f;
    float lx = bx + side * W * 0.36f, ly = by - H * 0.40f;
    tearPts(lx, ly, H * 0.46f, 7, curl * 0.7f + side * 2.4f, pts);
    polyFill(pts, 8, 0);
    tearPts(lx, ly, H * 0.42f, 5.2f, curl * 0.7f + side * 2.4f, pts);
    polyFill(pts, 8, 1);
    tearPts(lx, ly - 1, H * 0.20f, 2.6f, curl * 0.4f + side * 1.2f, pts);
    polyFill(pts, 8, 0);
  }
  tearPts(bx, by + 1, H + 2, W + 3.2f, curl, pts);
  polyFill(pts, 8, 0);
  tearPts(bx, by, H, W, curl, pts);
  polyFill(pts, 8, 1);
  tearPts(bx + curl * 0.16f, by - 1, H * 0.62f, W * 0.58f, curl * 0.55f, pts);
  polyFill(pts, 8, 0);
  tearPts(bx - curl * 0.04f, by - 1, H * 0.37f, W * 0.34f, curl * 0.30f, pts);
  polyFill(pts, 8, 1);
  D->fillEllipse(jsRound(bx), jsRound(by - 2), (float)jsRound(W * 0.32f), 3, 1);
  D->drawTaperedLimb(bx - W * 0.36f, by - 4, bx - W * 0.30f + curl * 0.4f, by - H * 0.62f, 1.7f, 1.1f, 1);
  for (int ei = 0; ei < 3; ei++) {
    float cyc = fmodf((nowMs / 1000) + ei * 0.77f, 2.3f);
    if (cyc > 0.85f) continue;
    float k = cyc / 0.85f;
    int ex = jsRound(bx + curl + sinf(k * 9 + ei * 2.1f) * 3 + velSm * k * 2);
    int ey = jsRound(by - H - 2 - k * 17);
    D->setPixel(ex, ey, 1);
    if (k < 0.35f) D->setPixel(ex + 1, ey, 1);
  }
}

void drawCape(float sprX, float sprY, bool falling, float fallK, float cyc) {
  float A = falling ? 5 : 1.7f + 3.4f * walkW;
  float phase = nowMs / (falling ? 95 : 175);
  auto wave = [&](float y) { return sinf(phase - (y - 38) * 0.42f + cyc * 0.55f) * A * (0.35f + 0.65f * (y - 38) / 20); };
  float sway = falling ? 4 + sinf(nowMs / 80) * 2.2f : velSm * 2.1f + sinf(nowMs / 260 + 1) * A * 0.65f;
  float lift = falling ? 16 * fallK : walkW * 3.2f + sinf(nowMs / 230) * (0.8f + 1.8f * walkW);
  float rel[11][2] = {{43, 34},
                      {50, 36 + wave(38) * 0.3f},
                      {56 + wave(40), 40},
                      {58 + wave(42), 42},
                      {58.5f + wave(46), 46},
                      {57 + wave(50), 50},
                      {54 + wave(54) * 1.1f, 54 - (falling ? 6 * fallK : 0)},
                      {50 + sway, 59 - lift},
                      {43, 53},
                      {41, 46},
                      {42, 39}};
  float pts[22];
  for (int i = 0; i < 11; i++) {
    pts[i * 2] = sprX + rel[i][0];
    pts[i * 2 + 1] = sprY + rel[i][1];
  }
  polyFill(pts, 11, 0);
  float cxp = sprX + 50, cyp = sprY + 46, inner[22];
  for (int i = 0; i < 11; i++) {
    inner[i * 2] = cxp + (pts[i * 2] - cxp) * 0.90f;
    inner[i * 2 + 1] = cyp + (pts[i * 2 + 1] - cyp) * 0.92f;
  }
  polyFill(inner, 11, 1, 0.15f);
  float fos[3] = {-4, 1, 6};
  for (int fi = 0; fi < 3; fi++) {
    float fo = fos[fi];
    float drift = sinf(phase * 0.8f + fi * 1.7f) * 1.8f;
    float x0 = sprX + 46 + fo * 0.4f, y0 = sprY + 38 + fabsf(fo) * 0.5f;
    float x1 = sprX + 52 + fo + wave(48) * 0.7f + drift, y1 = sprY + 48 - (falling ? 4 * fallK : 0);
    float x2 = sprX + 50 + sway + fo * 0.8f, y2 = sprY + 57 - lift;
    D->drawTaperedLimb(x0 + 2, y0, x1 + 2, y1, 1.2f, 1.2f, 0, 0.8f);
    D->drawTaperedLimb(x1 + 2, y1, x2 + 2, y2, 1.2f, 1, 0, 0.8f);
    D->drawTaperedLimb(x0, y0, x1, y1, 1.5f, 1.4f, 1, 0.5f);
    D->drawTaperedLimb(x1, y1, x2, y2, 1.4f, 1.1f, 1, 0.5f);
  }
  for (int i = 1; i < 8; i++)
    D->drawTaperedLimb(pts[i * 2], pts[i * 2 + 1], pts[(i + 1) * 2], pts[(i + 1) * 2 + 1], 2, 2, 1, i < 3 ? 0.75f : 0.95f);
  D->drawTaperedLimb(pts[0], pts[1], pts[2], pts[3], 1.6f, 1.6f, 1, 0.7f);
}
