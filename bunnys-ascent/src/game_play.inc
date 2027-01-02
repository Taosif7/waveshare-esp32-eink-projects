int trapIndex(TrapType t) { return (int)t; }

int trapGapSteps(float anchorM) {
  int lo, hi;
  if (anchorM < 10) {
    lo = 15;
    hi = 19;
  } else if (anchorM < 25) {
    lo = 14;
    hi = 20;
  } else if (anchorM < 50) {
    lo = 12;
    hi = 18;
  } else {
    lo = 11;
    hi = 16;
  }
  return lo + (int)floorf(runRand() * (hi - lo + 1));
}

TrapType pickTrapType(float anchorM) {
  if (nextTrapForce >= 0) {
    TrapType f = (TrapType)nextTrapForce;
    nextTrapForce = -1;
    return f;
  }
  if (trapLogN == 0) return TrapType::Spear;
  if (trapLogN == 1) return TrapType::Spikes;
  if (trapLogN == 2) return TrapType::Bricks;
  if (anchorM >= 34 && trapCounts[trapIndex(TrapType::Crumble)] == 0) return TrapType::Crumble;
  if (anchorM >= 54 && trapCounts[trapIndex(TrapType::Reaper)] == 0) return TrapType::Reaper;
  const TrapType keys[5] = {TrapType::Spear, TrapType::Spikes, TrapType::Bricks, TrapType::Crumble, TrapType::Reaper};
  TrapType last = trapLog[trapLogN - 1];
  TrapType prev = trapLog[trapLogN - 2];
  TrapType pool[5];
  float weights[5];
  int n = 0;
  float total = 0;
  for (int i = 0; i < 5; i++) {
    TrapType k = keys[i];
    if (anchorM < trapUnlock(k)) continue;
    if (k == last && k == prev) continue;
    float w = k == TrapType::Spear ? (anchorM < 40 ? 3.f : 2.2f)
                                   : k == TrapType::Spikes ? 2.6f
                                                           : k == TrapType::Bricks ? 2.2f
                                                                                   : k == TrapType::Crumble ? 2.2f : 1.7f;
    pool[n] = k;
    weights[n] = w;
    total += w;
    n++;
  }
  float roll = runRand() * total;
  for (int i = 0; i < n; i++) {
    roll -= weights[i];
    if (roll <= 0) return pool[i];
  }
  return pool[n - 1];
}

TrapCtx makeTrap(TrapType type, int stepN) {
  TrapCtx ctx{};
  ctx.type = type;
  ctx.t = 0;
  ctx.tPrev = 0;
  ctx.anchor = stepN + (type == TrapType::Spikes ? 0.4f : type == TrapType::Bricks ? 0.2f : type == TrapType::Reaper ? 0.6f : 0);
  ctx.step = stepN;
  ctx.activated = type == TrapType::Crumble;
  ctx.brickPatch = 0;
  ctx.scarCount = 0;
  if (type == TrapType::Crumble) {
    ctx.crumbleGroup = runRand() < 0.5f ? 2 : 3;
    for (int i = 0; i < ctx.crumbleGroup; i++) ctx.crumbleSteps[i] = {i, 0, 0, false, false};
  }
  if (type == TrapType::Bricks) ctx.brickPatch = (int)floorf(runRand() * 8);
  return ctx;
}

void genTraps() {
  while (trapCursor < h + 28 && trapCount < MAX_TRAPS) {
    float anchorM = trapCursor * 0.6f;
    bool wasForced = nextTrapForce >= 0;
    TrapType type = pickTrapType(anchorM);
    TrapCtx ctx = makeTrap(type, trapCursor);
    ctx.paired = wasForced;
    runTraps[trapCount++] = ctx;
    trapCounts[trapIndex(type)]++;
    if (trapLogN < 128) trapLog[trapLogN++] = type;
    else {
      memmove(trapLog, trapLog + 1, sizeof(TrapType) * 127);
      trapLog[127] = type;
    }
    int gap = trapGapSteps(anchorM);
    if (anchorM >= 50 && !ctx.paired && runRand() < 0.22f &&
        (type == TrapType::Spear || type == TrapType::Spikes || type == TrapType::Bricks)) {
      gap = 8;
      nextTrapForce = (int)(type == TrapType::Spear ? (runRand() < 0.5f ? TrapType::Spikes : TrapType::Bricks)
                                                    : TrapType::Spear);
    }
    trapCursor += gap;
  }
}

void resetTraps(int seed) {
  rngState = seed;
  trapCount = 0;
  trapLogN = 0;
  memset(trapCounts, 0, sizeof(trapCounts));
  memset(seenTrap, 0, sizeof(seenTrap));
  nextTrapForce = -1;
  trapCursor = 10;
  genTraps();
}

bool trapEngaged(const TrapCtx &ctx) {
  float r = ctx.anchor - h;
  return ctx.activated && !ctx.passed && r > -1 && r < 9;
}
bool anyTrapEngaged() {
  for (int i = 0; i < trapCount; i++)
    if (trapEngaged(runTraps[i])) return true;
  return false;
}
bool barrelSpawnBlocked() {
  for (int i = 0; i < trapCount; i++) {
    TrapCtx &ctx = runTraps[i];
    if (!trapEngaged(ctx)) continue;
    if (ctx.type == TrapType::Reaper || ctx.type == TrapType::Crumble) return true;
    float r = ctx.anchor - h;
    if (height < 50 && r < 5.5f) return true;
    if (height >= 50 && r < 3) return true;
  }
  return false;
}

void startFallDeath(const char *cause) {
  state = BunnyState::Falling;
  fallT = 0;
  fallDeath = true;
  heroFallY = 0;
  retryAccum = 0;
  deathCause = cause;
  deathFrozen = false;
  walkW = 0;
  duckSm = 0;
}

void die(const char *cause) {
  state = BunnyState::Dead;
  deadT = nowMs;
  retryAccum = 0;
  fallDeath = false;
  deathCause = cause ? cause : "A ROLLING BARREL";
  deathFrozen = false;
}

void resetRun() {
  h = 0;
  prevH = 0;
  height = 0;
  barrelCount = 0;
  spawnT = 2.6f;
  resetTraps((int)(rngBarrel ^= rngBarrel << 13));
  warned = false;
  walkW = velSm = duckSm = 0;
  particleCount = 0;
  lastFloor = lastStepI = 0;
  deathFrozen = false;
  earBendT = -9999;
  state = BunnyState::Play;
}

void goToTitle() {
  h = 0;
  prevH = 0;
  height = 0;
  barrelCount = 0;
  spawnT = 3.2f;
  resetTraps((int)(rngBarrel ^= rngBarrel << 13));
  warned = false;
  walkW = velSm = duckSm = 0;
  particleCount = 0;
  lastFloor = lastStepI = 0;
  deathFrozen = false;
  fallDeath = false;
  heroFallY = 0;
  retryAccum = 0;
  titleAccum = 0;
  titleStart = -1;
  state = BunnyState::Title;
}

#ifdef BUNNY_ENABLE_INTRO
void skipIntro() {
  if (state != BunnyState::Intro) return;
  bool settled = introStart >= 0 && (nowMs - introStart) / 1000.f >= 11.25f;
  state = BunnyState::Title;
  titleStart = settled ? introStart : -1;
  introStart = -1;
  titleAccum = 0;
  render();
}

void replayIntro() {
  state = BunnyState::Intro;
  introStart = nowMs > 0 ? nowMs : -1;
  titleStart = -1;
  titleAccum = 0;
  render();
}
#endif

void updateTraps(float dt, float hFrom) {
  genTraps();
  for (int i = trapCount - 1; i >= 0; i--) {
    TrapCtx &ctx = runTraps[i];
    float r = ctx.anchor - h;
    if (r < -9) {
      runTraps[i] = runTraps[trapCount - 1];
      trapCount--;
      continue;
    }
    if (ctx.type == TrapType::Crumble) {
      ctx.tPrev = ctx.t;
      ctx.t += dt;
      bool fell = false;
      for (int si = 0; si < ctx.crumbleGroup; si++) {
        CrumbleStep &s = ctx.crumbleSteps[si];
        if (s.collapsed) {
          s.age += dt;
          continue;
        }
        float rs = ctx.anchor + s.off - h;
        if (fabsf(rs) < 0.55f) {
          s.stepped = true;
          s.t += dt;
          if (frand() < 0.6f) {
            Proj cp = proj(rs);
            addParticle(cp.x + (frand() - 0.5f) * 24, cp.y + 2, (frand() - 0.5f) * 10, frand() * 14 + 4, 0.5f);
          }
          if (s.t >= 0.9f) {
            s.collapsed = true;
            s.age = 0;
            if (fabsf(rs) < 0.6f) fell = true;
          }
        }
      }
      if (ctx.anchor + ctx.crumbleGroup - 1 - h < -1) ctx.passed = true;
      if (fell) {
        startFallDeath(trapCause(ctx.type));
        return;
      }
      continue;
    }
    if (r < -2) ctx.passed = true;
    if (!ctx.activated) {
      if (r > trapActivateR(ctx.type) || r < -2) continue;
      bool barrelNear = false, comboOk = height >= 50 && (ctx.type == TrapType::Spear || ctx.type == TrapType::Bricks);
      for (int bi = 0; bi < barrelCount; bi++) {
        double br = barrels[bi].pos - h;
        if (br > -0.5f && br < 4.5f) barrelNear = true;
        if (!(br > 3 || br < -0.5f)) comboOk = false;
      }
      if (barrelCount == 0) comboOk = height >= 50 && (ctx.type == TrapType::Spear || ctx.type == TrapType::Bricks);
      if (barrelNear && !comboOk) continue;
      ctx.activated = true;
    }
    float dtEff = dt;
    if (ctx.type == TrapType::Bricks && ctx.t < 1.6f) {
      if (r > 6.4f) dtEff = -dt * 1.6f;
      else if (r > 5.4f) dtEff = 0;
    }
    ctx.tPrev = ctx.t;
    ctx.t = fmaxf(0, ctx.t + dtEff);
    if (ctx.type == TrapType::Bricks && ctx.t == 0 && r > 6.4f) ctx.activated = false;
    const char *cause = nullptr;
    bool anyContact = false, rearBump = false;
    float fs[3] = {0, 0.5f, 1};
    for (int fi = 0; fi < 3; fi++) {
      float f = fs[fi];
      Contact c = trapContactAt(ctx, ctx.tPrev + (ctx.t - ctx.tPrev) * f, hFrom + (h - hFrom) * f);
      if (!c.hit || cause) continue;
      anyContact = true;
      if (ctx.rearPass) continue;
      if (frontLethal(c.rel)) cause = c.cause;
      else {
        ctx.rearPass = true;
        rearBump = true;
      }
    }
    if (!anyContact) ctx.rearPass = false;
    if (rearBump) {
      nearMissT = nowMs;
      earBendT = nowMs;
    }
    if (cause) {
      die(cause);
      return;
    }
  }
}

void drawRunTrapLayer(bool front) {
  int idx[MAX_TRAPS], n = 0;
  for (int i = 0; i < trapCount; i++) {
    float r = runTraps[i].anchor - h;
    if (r > -8.5f && r < 9.5f) idx[n++] = i;
  }
  for (int i = 0; i < n; i++)
    for (int j = i + 1; j < n; j++)
      if (runTraps[idx[j]].anchor > runTraps[idx[i]].anchor) {
        int t = idx[i];
        idx[i] = idx[j];
        idx[j] = t;
      }
  for (int i = 0; i < n; i++) {
    TC = &runTraps[idx[i]];
    if (front) {
      if (!trapBehindHero(TC->type)) drawTrapBody();
    } else {
      drawTrapBase();
      if (trapBehindHero(TC->type)) drawTrapBody();
    }
  }
}

void render() {
  if (state == BunnyState::Dead && deathFrozen) {
    if (fallDeath && nowMs - deadT < 150) D->clear(1);
    else {
      memcpy(D->fb, deathFb, 7200);
      D->invert();
      drawDeathOverlay(nowMs - deadT);
    }
    return;
  }
  if (state == BunnyState::Intro) {
#ifdef BUNNY_ENABLE_INTRO
    drawIntroScreen();
#else
    state = BunnyState::Title;
    drawTitleScreen();
#endif
    return;
  }
  if (state == BunnyState::Title) {
    drawTitleScreen();
    return;
  }
  titleStart = -1;
  D->clear(0);
  Proj hp = proj(0);
  int heroX = jsRound(hp.x);
  int torchX = heroX - 32, torchY = (int)FEET_Y - 50;
  const double WALL_DX = 17, WALL_DY = 12.3;
  for (int i = 0; i < 22; i++) {
    int mx = ((i * 67 + ((i * 31) % 17)) + jsRound(h * 2)) % 240;
    if (mx < 0) mx += 240;
    int my = ((i * 97 + ((i * 13) % 29)) + jsRound(h * 1.45)) % 240;
    if (my < 0) my += 240;
    if ((i * 7) % 5 < 2) D->setPixel(mx, my, 1);
  }
  D->ditherStonePool(112, 146, 98, 106, torchX, torchY, jsRound(h * WALL_DX), jsRound(h * WALL_DY));
  for (int i = 0; i < trapCount; i++) {
    if (runTraps[i].type != TrapType::Bricks) continue;
    float br2 = runTraps[i].anchor - h;
    if (br2 > -8.5f && br2 < 9.5f) {
      TC = &runTraps[i];
      drawBrickWall();
    }
  }
  double floorPhase = fmod(fmod(h, 17) + 17, 17);
  double archDa = 8.5 - floorPhase;
  double offs[2] = {-8.5, 8.5};
  for (int oi = 0; oi < 2; oi++) {
    double da = archDa + offs[oi];
    if (fabs(da) > 6.4) continue;
    if (150 - da * WALL_DX < 18 || 150 - da * WALL_DX > 222) continue;
    int wx = jsRound(150 - da * WALL_DX), ww = jsRound(24 * (1 - fabs(da) * 0.05));
    int whw = jsRound(ww / 2.0), wTop = jsRound(74 - da * WALL_DY), wBot = wTop + 44, wCy = wTop + whw;
    D->fillRect(wx - whw, wCy, ww, wBot - wCy, 0);
    D->fillCircle(wx, wCy, (float)whw, 0);
    D->drawEllipseArc(wx, wCy, whw + 2, whw + 2, 3.141592653589793, 2 * 3.141592653589793, 1, 2, 0.35f);
    D->fillRect(wx - whw - 1, wCy, 2, wBot - wCy, 1, 0.35f);
    D->fillRect(wx + whw - 1, wCy, 2, wBot - wCy, 1, 0.22f);
    D->drawLine(wx, wTop + 3, wx, wBot, 1, 0.35f);
    D->drawLine(wx - whw + 2, wCy + 11, wx + whw - 2, wCy + 11, 1, 0.35f);
    D->fillRect(wx - whw - 3, wBot, ww + 6, 3, 1, 0.3f);
  }
  if (fabs(archDa) < 3.6) {
    int ax = jsRound(150 - archDa * WALL_DX);
    int aw = jsRound(46 * (1 - fabs(archDa) * 0.045)), hw = jsRound(aw / 2.0);
    int archTop = jsRound(76 - archDa * WALL_DY), ay = jsRound(220 - archDa * WALL_DY), arcCy = archTop + hw;
    D->fillRect(ax - hw, arcCy, aw, ay - arcCy, 0);
    D->fillCircle(ax, arcCy, (float)hw, 0);
    D->ditherFillRect(ax - hw + 3, arcCy - 4, aw - 6, ay - arcCy + 4, 0.018f);
    for (int plx = ax - hw + 9; plx < ax + hw - 3; plx += 9) D->drawLine(plx, arcCy - 8, plx, ay, 0, 0.9f);
    D->drawLine(ax - hw + 3, arcCy + 34, ax + hw - 3, arcCy + 34, 1, 0.13f);
    D->drawLine(ax - hw + 3, arcCy + 80, ax + hw - 3, arcCy + 80, 1, 0.13f);
    D->fillCircle(ax + hw - 9, arcCy + 58, 2, 1, 0.45f);
    D->drawCircle(ax + hw - 9, arcCy + 62, 3, 1, 0.45f);
    for (int va = 0; va <= 8; va++) {
      float ang = 3.14159265f + va * 3.14159265f / 8;
      D->drawLine(ax + jsRound(cosf(ang) * (hw + 1)), arcCy + jsRound(sinf(ang) * (hw + 1)),
                  ax + jsRound(cosf(ang) * (hw + 4)), arcCy + jsRound(sinf(ang) * (hw + 4)), 1, 0.22f);
    }
    D->drawEllipseArc(ax, arcCy, hw, hw, 3.141592653589793, 2 * 3.141592653589793, 1, 2, 0.38f);
    D->fillRect(ax - hw - 2, arcCy, 3, ay - arcCy, 1, 0.30f);
    D->fillRect(ax + hw - 1, arcCy, 2, ay - arcCy, 1, 0.22f);
    D->fillRect(ax - 3, archTop - 2, 7, 8, 1, 0.35f);
    D->fillRect(ax - hw - 6, ay, aw + 12, 3, 1, 0.28f);
    int floorNo = (int)floor(h / 17) + 1;
    char floorStr[16];
    snprintf(floorStr, sizeof(floorStr), "%d", floorNo);
    int plaqueW = (int)fmaxf(17, (float)(D->textWidth(floorStr, 1) + 6));
    D->fillRect(ax + hw + 7, arcCy + 44, plaqueW, 13, 0);
    D->drawRect(ax + hw + 7, arcCy + 44, plaqueW, 13, 1, 0.45f);
    D->drawCenteredText(ax + hw + 7 + plaqueW / 2, arcCy + 47, floorStr, 1, 1, 0.7f);
  }
  struct Step {
    int n;
    double j, x, y, d, sc, w;
  } steps[20];
  int stepN = 0;
  for (int n = (int)floor(h) - 4; n <= (int)floor(h) + 9; n++) {
    double j = n - h;
    Proj p = proj(j);
    if (p.d < -0.12f || p.y < 46 || p.y > 234 || j < -2.6f || j > 7.6f) continue;
    steps[stepN++] = {n, j, p.x, p.y, p.d, p.sc, 41 * p.sc * (0.55 + 0.45 * fmax(0.0, p.d))};
  }
  for (int i = 0; i < stepN; i++)
    for (int j = i + 1; j < stepN; j++)
      if (steps[j].d < steps[i].d || (steps[j].d == steps[i].d && steps[j].n < steps[i].n)) {
        Step t = steps[i];
        steps[i] = steps[j];
        steps[j] = t;
      }
  for (int i = 0; i < stepN - 1; i++) {
    Step &s = steps[i], &s2 = steps[i + 1];
    if (s2.n == s.n + 1) D->drawLimb(s.x - 6, s.y + 14, s2.x - 6, s2.y + 14, 15, 1, fmaxf(0.06f, 0.30f - fabsf(s.j) * 0.04f));
  }
  struct Top {
    int n;
    float j, d;
    int x, y;
  } tops[20];
  int topN = 0;
  for (int i = 0; i < stepN; i++) {
    Step &s = steps[i];
    if (s.j > 5.2f || stepGone(s.n)) continue;
    int psx = jsRound(s.x - s.w * 0.58f), psw = jsRound(s.w);
    int px = psx + psw - 3, ptop = jsRound(s.y - 24 * s.sc), sy = jsRound(s.y);
    D->fillRect(px - 3, ptop + 5, 7, sy - ptop + 1, 1, 0.42f);
    D->fillRect(px - 3, ptop + 5, 2, sy - ptop + 1, 1, fmaxf(0.35f, 1 - fabsf(s.j) * 0.14f));
    D->fillCircle(px, ptop + 2, 2, 1, 0.85f);
    D->fillRect(px - 4, ptop + 6, 9, 2, 1, 0.8f);
    tops[topN++] = {s.n, (float)s.j, (float)s.d, px, ptop + 4};
  }
  for (int i = 0; i < topN; i++)
    for (int j = i + 1; j < topN; j++)
      if (tops[j].n < tops[i].n) {
        Top t = tops[i];
        tops[i] = tops[j];
        tops[j] = t;
      }
  for (int i = 0; i < topN - 1; i++) {
    Top &A = tops[i], &B = tops[i + 1];
    if (B.n == A.n + 1 && A.d > -0.05f && B.d > -0.05f) {
      D->drawThickLine(A.x, A.y + 4, B.x, B.y + 4, 0, 3);
      D->drawThickLine(A.x, A.y, B.x, B.y, 1, 5, fmaxf(0.4f, 1 - fabsf(A.j) * 0.12f));
    }
  }
  for (int i = 0; i < stepN; i++) {
    Step &s = steps[i];
    if (stepGone(s.n)) continue;
    int sx = jsRound(s.x - s.w * 0.58f), sw = jsRound(s.w), syy = jsRound(s.y);
    CrumbleStep *cs = crumbleStepForN(s.n);
    if (cs && cs->stepped && !cs->collapsed && fabsf(s.j) < 0.45f)
      syy += (((int)floorf(nowMs / 60) % 2) ? 1 : 0) * (int)fminf(2, 1 + cs->t * 2);
    float toneS = fmaxf(0.03f, 0.30f - fabsf(s.j - 0.6f) * 0.055f) * (0.45f + 0.55f * fmaxf(0, s.d));
    D->ditherFillRect(sx, syy, sw, (int)STEP_H + 2, toneS);
    D->fillRect(sx, syy + (int)STEP_H - 1, sw, 3, 0);
    D->ditherFillRect(sx, syy + 3, 6, (int)STEP_H - 3, fminf(0.55f, toneS + 0.22f));
    D->fillRect(sx, syy, sw, 3, 1, fmaxf(0.35f, 1 - fabsf(s.j) * 0.13f));
    if (s.j > -0.65f && s.j <= 0.35f) D->fillRect(heroX - 9, syy, 22, 2, 0);
    D->fillRect(sx, syy, 3, (int)STEP_H, 1, fmaxf(0.3f, 1 - fabsf(s.j) * 0.15f));
    D->fillRect(sx + sw - 2, syy + 3, 2, (int)STEP_H - 3, 0, 0.8f);
    for (int sp = 0; sp < 3; sp++) {
      int hx2 = sx + 3 + ((s.n * 37 + sp * 13) % (int)fmaxf(4, sw - 6));
      int hy2 = syy + 5 + ((s.n * 17 + sp * 7) % ((int)STEP_H - 6));
      D->setPixel(hx2, hy2, 0);
    }
  }
  for (int i = 0; i < barrelCount; i++) drawBarrelShadow(barrels[i]);
  drawRunTrapLayer(false);
  double cyc = 2 * 3.141592653589793 * h;
  bool falling = state == BunnyState::Falling;
  double fallK = falling ? fmin(1.0, fallT / 0.85) : 0;
  int bobY = falling ? 0 : jsRound(-2 * (0.5 - 0.5 * cos(cyc)) * walkW);
  int leanX = falling ? jsRound(3 * fallK) : jsRound((-1 + 1 * sin(cyc - 0.6)) * walkW);
  int earLag = falling ? -2 : jsRound(1.6 * sin(cyc - 1.2) * walkW);
  int sprX = heroX - 38 + leanX;
  double sprY = FEET_Y - 63 + bobY + jsRound(6 * duckSm) + heroFallY;
  double hipY = sprY + 45;
  Pt hip = {(double)(sprX + 33), hipY}, farHip = {(double)(sprX + 37), hipY - 1};
  Foot feet[2] = {footPose(0), footPose(1)};
  if (falling) {
    double kick = fallT * 26;
    feet[0] = {heroX - 15 + sin(kick) * 6, FEET_Y + heroFallY - 7 + cos(kick) * 6, FEET_Y + heroFallY, 12, 1, false};
    feet[1] = {heroX + 3 + sin(kick + 3.141592653589793) * 6, FEET_Y + heroFallY - 13 + cos(kick + 3.141592653589793) * 6,
               FEET_Y + heroFallY, 12, 1, false};
  } else if (heroFallY) {
    for (int i = 0; i < 2; i++) {
      feet[i].y += heroFallY;
      feet[i].groundY += heroFallY;
    }
  }
  if (!falling)
    for (int i = 0; i < 2; i++)
      D->fillEllipse((float)jsRound(feet[i].x - 2), (float)jsRound(feet[i].groundY + 3), feet[i].lift > 3 ? 5 : 7, 2, 0,
                     feet[i].lift > 3 ? 0.45f : 1);
  bool hasTorch = false;
  float torchPx = 0, torchPy = 0, torchAng = 0;
  if (falling) {
    double tdx = -6 * fallK - 30 * fallK * fallK;
    double tdy = -14 * sin(fmin(1.0, fallT / 0.35) * 3.141592653589793 * 0.5) - heroFallY * 0.38;
    torchPx = sprX + 10 + tdx;
    torchPy = sprY + 26 + tdy;
    torchAng = (float)(fallT * 9.5);
    hasTorch = true;
  }
  if (hasTorch) D->ditherGradientCircle(jsRound(torchPx), jsRound(torchPy - 12), 20, 0.16f);
  else D->ditherGradientCircle(sprX + 6, i32(sprY + 11), jsRound(23 + FLAME_FLICKER[flameBeat()][0] * 3), 0.16f);
  Pt farKnee = drawLeg(farHip, feet[1], false);
  Pt nearKnee = drawLeg(hip, feet[0], true);
  Pt hips[2] = {farHip, hip};
  Pt knees[2] = {farKnee, nearKnee};
  for (int i = 0; i < 2; i++) {
    double mx = hips[i].x + (knees[i].x - hips[i].x) * 0.36, my = hips[i].y + (knees[i].y - hips[i].y) * 0.36;
    D->drawTaperedLimb(hips[i].x, hips[i].y - 1, mx, my, 9.7, 8.7, 1);
    D->drawTaperedLimb(hips[i].x, hips[i].y - 1, mx, my, 7.5, 6.5, 0);
    D->drawLine((int)(mx - 4), (int)(my + 3), (int)(mx + 4), (int)(my - 3), 1);
  }
    D->fillTriangle((float)(sprX + 26), hipY - 4, (float)(sprX + 44), hipY - 4, (float)(sprX + 41), hipY + 6, 0);
  D->fillTriangle((float)(sprX + 26), hipY - 4, (float)(sprX + 41), hipY + 6, (float)(sprX + 29), hipY + 6, 0);
  D->drawLine(sprX + 26, (int)(hipY - 4), sprX + 29, (int)(hipY + 6), 1, 0.85f);
  D->drawLine(sprX + 29, (int)(hipY + 6), sprX + 41, (int)(hipY + 6), 1, 0.85f);
  int frameI = walkW > 0.3 ? ((int)floor(h * 2) < 0 ? -(int)floor(h * 2) : (int)floor(h * 2)) % 4
                           : ((int)floorf(nowMs / 240)) % 4;
  Sprite &hs = falling ? heroAnimFall[frameI] : heroAnim[frameI];
  int earBend = (nowMs - earBendT < 240) ? 1 : 0;
  int earX = sprX + earLag + jsRound(2 * duckSm) + 3 * earBend + (falling ? jsRound(2 * fallK) : 0);
  float earY = sprY + jsRound(2 * duckSm) + 2 * earBend - (falling ? jsRound(7 * fallK) : 0);
  int oxs[8] = {-1, 1, 0, 0, -1, 1, -1, 1}, oys[8] = {0, 0, -1, 1, -1, -1, 1, 1};
  for (int i = 0; i < 8; i++) {
    D->drawBitmap(earX + oxs[i], i32(earY + oys[i]), hs.mask, hs.w, 20, 0, hs.mask);
    D->drawBitmapRegion(sprX + oxs[i], i32(sprY + 20 + oys[i]), hs.mask, hs.w, hs.h, 20, 44, 0, hs.mask);
  }
  D->drawBitmapRegion(earX, i32(earY), hs.bmp, hs.w, hs.h, 0, 20, 1, hs.mask);
  D->drawBitmapRegion(sprX, i32(sprY + 20), hs.bmp, hs.w, hs.h, 20, 44, 1, hs.mask);
  drawCape((float)sprX, (float)sprY, falling, (float)fallK, cyc);
  if (!falling) drawFlame((float)(sprX + 6), (float)(sprY + 21));
  if (falling) {
    float flailA = fallT * 22;
    float arms[2][4] = {{(float)(sprX + 25), (float)(sprY + 35), flailA, 1},
                        {(float)(sprX + 34), (float)(sprY + 33), flailA + 3.14159265f, 0.85f}};
    for (int ai = 0; ai < 2; ai++) {
      float shx = arms[ai][0], shy = arms[ai][1], a = arms[ai][2], tone = arms[ai][3];
      float hx4 = shx + cosf(a) * 19 - 5, hy4 = shy + sinf(a) * 17 - 9;
      float ex4 = (shx + hx4) / 2 - sinf(a) * 5, ey4 = (shy + hy4) / 2 + cosf(a) * 5;
      D->drawTaperedLimb(shx, shy, ex4, ey4, 8, 6.5f, 0);
      D->drawTaperedLimb(ex4, ey4, hx4, hy4, 6.5f, 5, 0);
      D->drawTaperedLimb(shx, shy, ex4, ey4, 5.4f, 4.2f, 1, tone);
      D->drawTaperedLimb(ex4, ey4, hx4, hy4, 4.2f, 3.4f, 1, tone);
      D->fillCircle(jsRound(hx4), jsRound(hy4), 4, 0);
      D->fillCircle(jsRound(hx4), jsRound(hy4), 2.8f, 1, tone);
      for (int fi2 = -1; fi2 <= 1; fi2++)
        D->drawLine(jsRound(hx4), jsRound(hy4), jsRound(hx4 + cosf(a + fi2 * 0.55f) * 6),
                    jsRound(hy4 + sinf(a + fi2 * 0.55f) * 6), 1, tone);
    }
    if (hasTorch) {
      float ux2 = cosf(torchAng), uy2 = sinf(torchAng);
      float cupX = torchPx + ux2 * 4, cupY = torchPy + uy2 * 4;
      float endX = torchPx - ux2 * 13, endY = torchPy - uy2 * 13;
      D->drawTaperedLimb(endX, endY, cupX, cupY, 6.5f, 5, 0);
      D->drawTaperedLimb(endX, endY, cupX, cupY, 3.6f, 2.8f, 1);
      D->fillCircle(jsRound(cupX), jsRound(cupY), 4.5f, 0);
      D->fillCircle(jsRound(cupX), jsRound(cupY), 3.2f, 1);
      float flick2 = 1 + 0.25f * sinf(nowMs / 55);
      float flX = cupX + ux2 * 16 * flick2, flY = cupY + uy2 * 16 * flick2 - 6;
      D->drawTaperedLimb(cupX, cupY, flX, flY, 11, 1.2f, 0);
      D->drawTaperedLimb(cupX, cupY, flX, flY, 7.5f, 0.8f, 1);
      D->drawTaperedLimb(cupX, cupY, cupX + (flX - cupX) * 0.62f, cupY + (flY - cupY) * 0.62f, 3.4f, 1, 0);
      D->drawTaperedLimb(cupX, cupY, cupX + (flX - cupX) * 0.34f, cupY + (flY - cupY) * 0.34f, 1.7f, 0.8f, 1);
      for (int spi = 0; spi < 5; spi++) D->setPixel(jsRound(flX + ((spi * 7) % 9) - 4), jsRound(flY - spi * 6 - fallK * 10), 1);
    }
    float sls[4][2] = {{(float)(sprX - 10), 18}, {(float)(sprX + 64), 26}, {(float)(sprX + 56), 44}, {(float)(sprX - 4), 52}};
    for (int i = 0; i < 4; i++) {
      float sll = 14 + 22 * fallK, sly = sprY + sls[i][1] - fmodf(nowMs / 6, 18);
      D->drawLine((int)sls[i][0], jsRound(sly), (int)sls[i][0], jsRound(sly + sll), 1, 0.65f);
    }
  }
  for (int i = 0; i < barrelCount; i++) drawBarrel(barrels[i]);
  drawRunTrapLayer(true);
  for (int i = 0; i < particleCount; i++) D->setPixel(jsRound(particles[i].x), jsRound(particles[i].y), 1);
  if (nowMs - nearMissT < 900) {
    D->fillRect(heroX - 52, (int)FEET_Y - 108, 64, 13, 0);
    D->drawCenteredText(heroX - 20, (int)FEET_Y - 105, "CLOSE!", 1, 1);
    D->drawLine(heroX - 46, (int)FEET_Y - 92, heroX - 30, (int)FEET_Y - 92, 1, 0.7f);
    D->drawLine(heroX - 50, (int)FEET_Y - 88, heroX - 34, (int)FEET_Y - 88, 1, 0.5f);
  }
  if (nowMs - floorBannerT < 1700 && lastFloor > 0) {
    char fb2[24];
    snprintf(fb2, sizeof(fb2), "FLOOR %d", lastFloor + 1);
    int fw = D->textWidth(fb2, 1) + 26, fx = jsRound(120 - fw / 2.f);
    D->fillRect(fx, 34, fw, 16, 1);
    D->fillTriangle((float)fx, 34, (float)fx, 50, (float)(fx + 6), 42, 0);
    D->fillTriangle((float)(fx + fw), 34, (float)(fx + fw), 50, (float)(fx + fw - 6), 42, 0);
    D->drawCenteredText(120, 38, fb2, 0, 1);
  }
  D->fillRect(11, 10, 12, 10, 1);
  D->fillTriangle(11, 20, 22, 20, 16, 27, 1);
  D->fillRect(15, 13, 3, 7, 0);
  D->fillRect(13, 15, 7, 3, 0);
  char label[12];
  snprintf(label, sizeof(label), "%d", (int)floor(height));
  int tw = D->textWidth(label, 1), rx = 228 - tw - 26;
  D->fillRect(rx, 9, tw + 26, 15, 1);
  D->fillTriangle((float)rx, 9, (float)rx, 24, (float)(rx + 6), 16, 0);
  D->drawText(rx + 9, 13, label, 0, 1);
  int pawX = rx + tw + 16;
  D->fillEllipse((float)pawX, 18, 3, 4, 0);
  D->fillCircle(pawX - 4, 12, 1, 0);
  D->fillCircle(pawX, 11, 1, 0);
  D->fillCircle(pawX + 4, 12, 1, 0);
  if (state == BunnyState::Dead && !deathFrozen) {
    memcpy(deathFb, D->fb, 7200);
    deathFrozen = true;
    if (fallDeath && nowMs - deadT < 150) D->clear(1);
    else D->invert();
  }
}

void applyCircle(float da) {
#ifdef BUNNY_ENABLE_INTRO
  if (state == BunnyState::Intro) {
    skipIntro();
    return;
  }
#endif
  if (state == BunnyState::Falling) return;
  if (state == BunnyState::Title) {
    titleAccum += fabsf(da);
    if (titleAccum > 0.3f) state = BunnyState::Play;
    return;
  }
  if (state == BunnyState::Dead) {
    if (nowMs - deadT > 500) {
      retryAccum += fabsf(da);
      if (retryAccum > 1.1f) resetRun();
    }
    return;
  }
  float dh = da * 0.68f;
  if (dh > 0.35f) dh = 0.35f;
  if (dh < -0.35f) dh = -0.35f;
  h = fmax(0.0, h + dh);
}

void handleInput() {
  if (g_skip) {
#ifdef BUNNY_ENABLE_INTRO
    if (state == BunnyState::Intro) skipIntro();
    else if (state == BunnyState::Title) state = BunnyState::Play;
#else
    if (state == BunnyState::Title) state = BunnyState::Play;
#endif
    else if (state == BunnyState::Dead && nowMs - deadT > 700) resetRun();
  }
  if (g_centre) {
#ifdef BUNNY_ENABLE_INTRO
    if (state == BunnyState::Intro) skipIntro();
    else if (state == BunnyState::Title) replayIntro();
    else if (state == BunnyState::Dead && nowMs - deadT > 500) goToTitle();
#else
    if (state == BunnyState::Dead && nowMs - deadT > 500) goToTitle();
#endif
  }
  if (g_hold) {
#ifdef BUNNY_ENABLE_INTRO
    if (state == BunnyState::Intro) skipIntro();
    else if (state == BunnyState::Title) state = BunnyState::Play;
#else
    if (state == BunnyState::Title) state = BunnyState::Play;
#endif
    else if (state == BunnyState::Dead && nowMs - deadT > 500) resetRun();
  }
  if (fabsf(g_crank) > 0 && fabsf(g_crank) < 1.2f) applyCircle(g_crank);
}

void gameStep() {
  double dt = 1.0 / 30.0;
#ifdef BUNNY_ENABLE_INTRO
  if (state == BunnyState::Intro) {
    render();
    return;
  }
#endif
  if (state == BunnyState::Dead) {
    render();
    return;
  }
  if (state == BunnyState::Falling) {
    fallT += dt;
    for (int i = 0; i < trapCount; i++)
      for (int si = 0; si < runTraps[i].crumbleGroup; si++)
        if (runTraps[i].crumbleSteps[si].collapsed) runTraps[i].crumbleSteps[si].age += dt;
    heroFallY = fallT < 0.07 ? fallT * 30 : 2 + 190 * pow(fallT - 0.07, 2);
    if (frand() < 0.7f)
      addParticle(heroFootX() + (frand() - 0.5f) * 30, FEET_Y + heroFallY - 40, (frand() - 0.5f) * 8,
                  -30 - frand() * 30, 0.4f);
    for (int i = particleCount - 1; i >= 0; i--) {
      Particle &q = particles[i];
      q.life -= dt;
      q.x += q.vx * dt;
      q.y += q.vy * dt;
      if (q.life <= 0) particles[i] = particles[--particleCount];
    }
    if (fallT >= 0.88) {
      state = BunnyState::Dead;
      deadT = nowMs;
      retryAccum = 0;
      deathFrozen = false;
    }
    render();
    return;
  }
  int dir = g_hold;
  double hFrom = prevH;
  double bestFrom = best;
  if (state == BunnyState::Play && dir != 0) h = fmax(0.0, h + dir * 2.3 * dt);
  double dhFrame = h - prevH;
  prevH = h;
  lastDh = (float)dhFrame;
  velSm += (dhFrame * 30 - velSm) * (dhFrame == 0 ? 0.45 : 0.22);
  double wTarget = (state == BunnyState::Play && fabs(velSm) > 0.14) ? 1 : 0;
  walkW += fmax(-dt * 4.5, fmin(dt * 4.5, wTarget - walkW));
  height = h * 0.6;
  if (height > best) best = height;
  if (state == BunnyState::Play) {
    int stepI = (int)floor(h);
    if (stepI != lastStepI) {
      lastStepI = stepI;
      if (walkW > 0.4)
        for (int pi = 0; pi < 5; pi++) addParticle((float)heroFootX(), FEET_Y + 1, (frand() - 0.3f) * 14, -frand() * 10 - 2, 0.45f);
    }
    int fl2 = (int)floor(h / 17);
    if (fl2 > lastFloor) {
      lastFloor = fl2;
      floorBannerT = nowMs;
    }
  }
  for (int qi = particleCount - 1; qi >= 0; qi--) {
    Particle &q = particles[qi];
    q.life -= dt;
    q.x += q.vx * dt;
    q.y += q.vy * dt;
    q.vy += 26 * dt;
    if (q.life <= 0) particles[qi] = particles[--particleCount];
  }
  if (state == BunnyState::Play) {
    spawnT -= dt;
    bool blocked = false;
    for (int i = 0; i < barrelCount; i++)
      if (barrels[i].pos - h > 4.8) blocked = true;
    if (spawnT <= 0 && barrelCount < 3 && !blocked && !barrelSpawnBlocked()) {
      float rollT = frand();
      const char *type = "normal";
      if (height > 14 && rollT < 0.25f) type = "fast";
      else if (height > 22 && rollT > 0.80f) type = "heavy";
      barrels[barrelCount++] = {h + 7.6, frand() * 2 * 3.141592653589793, 7.6, type, 0, 0, 0, 0, false, false};
      if (height > 30 && barrelCount < 3 && !anyTrapEngaged() && frand() < 0.30f)
        barrels[barrelCount++] = {h + 11.2, frand() * 2 * 3.141592653589793, 11.2, frand() < 0.3f ? "fast" : "normal",
                                  0, 0, 0, 0, false, false};
      spawnT = (float)(fmax(2.0, 4.4 - height * 0.035) + frand() * 0.9);
    } else if (spawnT <= 0)
      spawnT = 0.4f;
    double baseSpeed = 1.12 + fmin(0.75, height * 0.009);
    bool danger = false;
    float duckTarget = 0;
    double hTo = h;
    double maxRel = 0;
    for (int i = 0; i < barrelCount; i++) {
      Barrel &b = barrels[i];
      double speed = baseSpeed * (!strcmp(b.type, "fast") ? 1.38 : !strcmp(b.type, "heavy") ? 0.78 : 1);
      b.speed = speed;
      b.posFrom = b.pos;
      b.rollFrom = b.roll;
      b.posTo = b.pos - speed * dt;
      b.prevR = b.posFrom - hFrom;
      maxRel = fmax(maxRel, fabs((b.posTo - hTo) - (b.posFrom - hFrom)));
    }
    int subSteps = (int)fmax(1.0, fmin(900.0, ceil(maxRel / 0.02)));
    Barrel *hitBarrel = nullptr;
    for (int si = 0; si <= subSteps && !hitBarrel; si++) {
      double f = (double)si / subSteps;
      h = hFrom + (hTo - hFrom) * f;
      for (int bi = 0; bi < barrelCount; bi++) {
        Barrel &bb = barrels[bi];
        bb.pos = bb.posFrom + (bb.posTo - bb.posFrom) * f;
        bb.roll = bb.rollFrom + bb.speed * dt * f * (R * STEP_A) / 16;
        BarrelGeom bg2 = barrelGeom(bb);
        if (barrelTouchesHero(bg2)) {
          if (bb.rearPass) {
          } else if (frontLethal(bg2.r)) {
            hitBarrel = &bb;
            break;
          } else {
            bb.rearPass = true;
            bb.rearBump = true;
          }
        }
      }
    }
    if (hitBarrel) {
      height = h * 0.6;
      best = fmax(bestFrom, height);
      prevH = h;
      die(!strcmp(hitBarrel->type, "fast") ? "A FAST BARREL"
                                           : !strcmp(hitBarrel->type, "heavy") ? "A HEAVY BARREL" : "A ROLLING BARREL");
    } else {
      h = hTo;
      prevH = h;
      for (int i = barrelCount - 1; i >= 0; i--) {
        Barrel &b = barrels[i];
        BarrelGeom g = barrelGeom(b);
        if (g.r < -3.2 || g.r > 9.5) {
          barrels[i] = barrels[barrelCount - 1];
          barrelCount--;
          continue;
        }
        if (b.rearBump) {
          b.rearBump = false;
          nearMissT = nowMs;
          earBendT = nowMs;
        }
        if (b.rearPass && !barrelTouchesHero(g) && fabs(g.r) > 1.1) b.rearPass = false;
        if (g.r > 0.35 && g.r < 4.6) danger = true;
        if (barrelGrazesEars(g)) {
          earBendT = nowMs;
          nearMissT = nowMs;
        }
        float dk = (float)fmin(1.0, fmax(0.0, 1.15 - fabs(g.r)) * fmin(1.0, g.heightPx / 62));
        if (dk > duckTarget) duckTarget = dk;
        if (b.prevR > 0 && g.r <= 0) {
          double fc = b.prevR / (b.prevR - g.r);
          BarrelGeom gc = barrelGeom(b, b.posFrom + (b.posTo - b.posFrom) * fc, hFrom + (hTo - hFrom) * fc);
          double clearance = (FEET_Y - 43 + 6 * duckSm) - gc.botY;
          warned = false;
          if (clearance < 8) nearMissT = nowMs;
        }
      }
    }
    if (state == BunnyState::Play) updateTraps(dt, hFrom);
    if (state == BunnyState::Play) duckSm += (duckTarget - duckSm) * fmin(1.0, dt * (duckTarget > duckSm ? 9 : 3.5));
    if (state == BunnyState::Play) {
      if (danger && !warned) warned = true;
      if (!danger && warned) warned = false;
    }
  } else if (state == BunnyState::Title) {
    duckSm = fmax(0.0, duckSm - dt * 3);
  }
  render();
}

void bunnyBegin(BunnyGame &g, uint32_t seed) {
  D = &g.disp;
#ifdef BUNNY_ENABLE_INTRO
  state = BunnyState::Intro;
#else
  state = BunnyState::Title;
#endif
  introStart = -1;
  titleStart = -1;
  nowMs = 0;
  h = 0;
  prevH = 0;
  height = 0;
  spawnT = 3.2f;
  barrelCount = 0;
  particleCount = 0;
  deathFrozen = false;
  fallDeath = false;
  heroFallY = 0;
  walkW = velSm = duckSm = 0;
  lastFloor = lastStepI = 0;
  titleAccum = retryAccum = 0;
  rngBarrel = seed ? seed : 1;
  initHeroSprites();
  resetTraps((int)seed);
  render();
  g.state = state;
  g.nowMs = nowMs;
}

void bunnySetBest(BunnyGame &g, float metres) {
  best = metres;
  g.best = metres;
}

void bunnyStep(BunnyGame &g, float now, float crankRadians, int holdDir, bool centreClick, bool skipOrStart) {
  nowMs = now;
  g_now = now;
  g_crank = crankRadians;
  g_hold = holdDir;
  g_centre = centreClick;
  g_skip = skipOrStart;
  handleInput();
  static double last = -1, accum = 0;
  if (last < 0) last = now;
  accum += fmin(250.0, (double)now - last);
  last = now;
  int steps = 0;
  while (accum >= 1000.0 / 30.0 && steps < 4) {
    gameStep();
    accum -= 1000.0 / 30.0;
    steps++;
  }
  if (steps == 4) accum = 0;
  if (steps == 0) render();
  g.state = state;
  g.best = best;
  g.nowMs = now;
}
