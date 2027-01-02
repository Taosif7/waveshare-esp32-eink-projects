// Bunny's Ascent — exact firmware port of reference/bunny-s-ascent-game.html
#include "game.h"
#include "assets.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

namespace {

constexpr double CX = 161, R = 106, STEP_A = 0.20, STEP_H = 15, HERO_A = 0.10, FEET_Y = 192;
constexpr float INTRO_DUR = 11.55f;
constexpr float TORCH_SETTLE = 0.30f;
constexpr int BARREL_PHASES = 48;
constexpr int MAX_BARRELS = 3;
constexpr int MAX_TRAPS = 24;
constexpr int MAX_PARTICLES = 48;
constexpr int MAX_CRUMBLE = 3;
constexpr int MAX_SCARS = 8;

int jsRound(double v) { return (int)floor(v + 0.5); }
int i32(float v) { return (int)v; }
float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
float clamp01(float v) { return clampf(v, 0, 1); }
float easeOut(float k) { return 1.f - powf(1.f - k, 3); }
float seg(float t, float a, float b) { return clamp01((t - a) / (b - a)); }
float smooth(float k) { return k * k * (3 - 2 * k); }
float lerp(float a, float b, float k) { return a + (b - a) * k; }
int imul(int a, int b) { return (int)((uint32_t)a * (uint32_t)b); }

uint32_t rngBarrel = 1;
float frand() {
  rngBarrel ^= rngBarrel << 13;
  rngBarrel ^= rngBarrel >> 17;
  rngBarrel ^= rngBarrel << 5;
  return (rngBarrel >> 8) * (1.f / 16777216.f);
}

int rngState = 1;
float runRand() {
  rngState |= 0;
  rngState = (int)((uint32_t)rngState + 0x6D2B79F5u);
  int t = imul(rngState ^ (int)((uint32_t)rngState >> 15), 1 | rngState);
  t = t + imul(t ^ (int)((uint32_t)t >> 7), 61 | t) ^ t;
  return (float)((uint32_t)(t ^ (int)((uint32_t)t >> 14))) / 4294967296.f;
}

struct Sprite {
  int w, h, stride;
  uint8_t bmp[512];
  uint8_t mask[512];
};

Sprite heroBase[4], heroAnim[4], heroFall[4], heroAnimFall[4];
Sprite barrelSpr;

void copySprite(Sprite &dst, const ba_art::Bitmap &src) {
  dst.w = src.w;
  dst.h = src.h;
  dst.stride = src.stride;
  int n = src.stride * src.h;
  for (int i = 0; i < n; i++) {
    dst.bmp[i] = pgm_read_byte(src.bits + i);
    dst.mask[i] = src.mask ? pgm_read_byte(src.mask + i) : 0xFF;
  }
}

void cutBits(Sprite &s, bool torchArm, bool flame, bool cape) {
  for (int y = 0; y < s.h; y++)
    for (int x = 0; x < s.w; x++) {
      bool cut = false;
      if (torchArm) {
        bool torch = x < 15 && y < 36;
        bool arm = y >= 26 && y <= 38 && x < 14 + (y - 26) * 1.15f;
        cut = torch || arm;
      }
      if (flame && x < 16 && y < 21) cut = true;
      if (cape && y >= 33 && x >= 44) cut = true;
      if (!cut) continue;
      int i = y * s.stride + (x >> 3), m = 0x80 >> (x & 7);
      s.mask[i] &= (uint8_t)~m;
      s.bmp[i] &= (uint8_t)~m;
    }
}

void makeBarrelSprite(float tilt, float roll) {
  const int W = 46, H = 32, stride = 6;
  barrelSpr.w = W;
  barrelSpr.h = H;
  barrelSpr.stride = stride;
  memset(barrelSpr.bmp, 0, sizeof(barrelSpr.bmp));
  memset(barrelSpr.mask, 0, sizeof(barrelSpr.mask));
  auto set = [&](int x, int y, int v) {
    if (x < 0 || x >= W || y < 0 || y >= H) return;
    int i = y * stride + (x >> 3), m = 0x80 >> (x & 7);
    barrelSpr.mask[i] |= (uint8_t)m;
    if (v) barrelSpr.bmp[i] |= (uint8_t)m;
    else barrelSpr.bmp[i] &= (uint8_t)~m;
  };
  int cy = 16, ex = jsRound(6 + tilt * 4), rx = jsRound(5 + tilt * 2.5f), ry = 12;
  auto halfH = [](int x) {
    float t = clampf((x - 6) / 38.f, 0, 1);
    return 11 + 4.2f * sinf(3.14159265f * t);
  };
  float seams[8];
  int nseam = 0;
  for (int sk = 0; sk < 8; sk++) {
    float sth = roll + sk * 3.14159265f / 4;
    if (cosf(sth) > 0.18f) seams[nseam++] = sth;
  }
  for (int y = 0; y < H; y++)
    for (int x = 0; x < W; x++) {
      bool inFace = powf((x - ex) / (float)rx, 2) + powf((y - cy) / (float)ry, 2) <= 1;
      bool inBody = x >= 6 && x <= 44 && fabsf((float)(y - cy)) <= halfH(x);
      if (!inFace && !inBody) continue;
      int v = 1, dy = y - cy;
      if (inBody) {
        float hh = halfH(x);
        if (fabsf((float)dy) > hh - 1.6f) v = 0;
        else if (dy > hh * 0.45f && ((x + y) & 1) == 0) v = 0;
        else if (dy > hh * 0.05f && ((x * 2 + y) & 3) == 0) v = 0;
        float sn = clampf(dy / (hh - 1), -1, 1);
        int stave = (int)floorf((asinf(sn) - roll) / (3.14159265f / 4));
        if (((stave % 8) + 8) % 8 == 0 && (x + 2 * y) % 5 == 0) v = 0;
        int hoopCurve = jsRound(powf(fabsf((float)dy) / 15.f, 2) * 2);
        if (abs(x - (19 + hoopCurve)) <= 1 || abs(x - (33 + hoopCurve)) <= 1) v = 0;
        if (x == 21 + hoopCurve || x == 35 + hoopCurve) v = 1;
        for (int si = 0; si < nseam; si++) {
          int sy = cy + jsRound(sinf(seams[si]) * (hh - 2.5f));
          if (y == sy && x > ex + rx - 1) v = 0;
        }
        if (x >= 43 - jsRound(fabsf((float)dy) / 5.f)) v = 0;
      }
      if (inFace && x <= ex + rx) {
        float fe = powf((x - ex) / (float)rx, 2) + powf(dy / (float)ry, 2);
        v = 1;
        if (fe > 0.70f) v = 0;
        else if (fe > 0.44f && fe <= 0.52f && ((x + y) & 1) == 0) v = 0;
        else if (dy > 4 && ((x + y) & 1) == 0) v = 0;
        if (fe <= 0.44f) {
          float pp = ((x - ex) / (float)rx) * cosf(roll) + (dy / (float)ry) * sinf(roll);
          if ((fabsf(pp) < 0.07f || fabsf(fabsf(pp) - 0.45f) < 0.07f) && ((x + y) & 1) == 0) v = 0;
        }
        if (fe <= 0.06f) v = 0;
      }
      set(x, y, v);
    }
  for (int k = 0; k < 4; k++) {
    float a = roll + k * 3.14159265f / 2 + 0.4f;
    int bx = jsRound(ex + cosf(a) * rx * 0.55f), by = jsRound(cy + sinf(a) * ry * 0.55f);
    set(bx, by, 0);
    set(bx + 1, by, 0);
    set(bx, by + 1, 0);
  }
  int hoops[2] = {19, 33};
  for (int hi = 0; hi < 2; hi++) {
    int hx = hoops[hi];
    for (int rk = 0; rk < 2; rk++) {
      float rth = roll + 1.1f + rk * 3.14159265f;
      if (cosf(rth) <= 0.15f) continue;
      int rdy = jsRound(sinf(rth) * 11);
      int rcx = hx + jsRound(powf(fabsf((float)rdy) / 15.f, 2) * 2);
      set(rcx, cy + rdy, 1);
      set(rcx, cy + rdy + 1, 1);
    }
  }
}

enum class TrapType : uint8_t { Spear, Spikes, Reaper, Crumble, Bricks };

const char *trapName(TrapType t) {
  switch (t) {
    case TrapType::Spear: return "spear";
    case TrapType::Spikes: return "spikes";
    case TrapType::Reaper: return "reaper";
    case TrapType::Crumble: return "crumble";
    default: return "bricks";
  }
}
const char *trapCause(TrapType t) {
  switch (t) {
    case TrapType::Spear: return "A PIERCING SPEAR";
    case TrapType::Spikes: return "STONE SPIKES";
    case TrapType::Reaper: return "THE GRIM REAPER";
    case TrapType::Crumble: return "A LETHAL FALL";
    default: return "A LOOSE BRICK";
  }
}
float trapUnlock(TrapType t) {
  switch (t) {
    case TrapType::Spikes: return 10;
    case TrapType::Bricks: return 15;
    case TrapType::Crumble: return 20;
    case TrapType::Reaper: return 40;
    default: return 0;
  }
}
float trapActivateR(TrapType t) {
  switch (t) {
    case TrapType::Spear: return 7.5f;
    case TrapType::Spikes: return 6.5f;
    case TrapType::Bricks: return 4.8f;
    case TrapType::Reaper: return 7.f;
    default: return 99.f;
  }
}

struct Phase {
  const char *name;
  float dur;
};
const Phase SPEAR_PH[] = {{"IDLE", 0.8f}, {"TELEGRAPH", 0.6f}, {"THRUST", 0.12f},
                          {"HOLD", 0.35f}, {"RETRACT", 0.35f}, {"COOLDOWN", 0.9f}};
const Phase SPIKE_PH[] = {{"IDLE", 0.7f}, {"TELEGRAPH", 0.5f}, {"RISE", 0.12f},
                          {"HOLD", 0.8f}, {"RETRACT", 0.3f}, {"COOLDOWN", 0.9f}};
const Phase REAP_PH[] = {{"FADE IN", 0.8f}, {"CHARGE", 1.5f}, {"TURN", 0.35f},
                         {"RUN AWAY", 1.8f}, {"FADE OUT", 0.6f}, {"HIDDEN", 0.9f}};
const Phase BRICK_PH[] = {{"IDLE", 0.5f}, {"TELEGRAPH", 1.1f}, {"DROP", 0.42f},
                          {"SHATTER", 0.55f}, {"COOLDOWN", 1.0f}};
const Phase CRUMB_PH[] = {{"CRACKED", 1}, {"CRACKING", 1}, {"COLLAPSED", 1}};

const Phase *trapPhases(TrapType t, int &n) {
  switch (t) {
    case TrapType::Spear: n = 6; return SPEAR_PH;
    case TrapType::Spikes: n = 6; return SPIKE_PH;
    case TrapType::Reaper: n = 6; return REAP_PH;
    case TrapType::Bricks: n = 5; return BRICK_PH;
    default: n = 3; return CRUMB_PH;
  }
}
float trapCycle(TrapType t) {
  int n;
  const Phase *p = trapPhases(t, n);
  float s = 0;
  for (int i = 0; i < n; i++) s += p[i].dur;
  return s;
}
struct PhaseAt {
  const char *name;
  float k;
  int index;
  float tt;
};
PhaseAt phaseAt(TrapType t, float time) {
  int n;
  const Phase *p = trapPhases(t, n);
  float cyc = trapCycle(t);
  float tt = fmodf(fmodf(time, cyc) + cyc, cyc);
  if (t == TrapType::Bricks && time >= cyc) tt = cyc - 0.001f;
  float acc = 0;
  for (int i = 0; i < n; i++) {
    if (tt < acc + p[i].dur) return {p[i].name, (tt - acc) / p[i].dur, i, tt};
    acc += p[i].dur;
  }
  return {p[0].name, 0, 0, 0};
}

struct CrumbleStep {
  int off;
  float t, age;
  bool stepped, collapsed;
};
struct TrapCtx {
  TrapType type;
  float t, tPrev, anchor;
  int step;
  bool activated, passed, rearPass, paired;
  int crumbleGroup;
  CrumbleStep crumbleSteps[MAX_CRUMBLE];
  int brickPatch;
  int brickScars[MAX_SCARS];
  int scarCount;
};
struct Barrel {
  double pos, roll, prevR;
  const char *type;
  double speed, posFrom, rollFrom, posTo;
  bool rearPass, rearBump;
};
struct Particle {
  float x, y, vx, vy, life;
};
struct Proj {
  double a, x, y, d, sc;
};
struct BarrelGeom {
  double r, span, s, bs, heightPx, surfY, botY, dw, dh, cx, landingR, frac;
  int x, y;
  bool contact;
  Proj p;
};

Display240 *D = nullptr;
#ifdef BUNNY_ENABLE_INTRO
BunnyState state = BunnyState::Intro;
#else
BunnyState state = BunnyState::Title;
#endif
double h = 0, prevH = 0;
double height = 0, best = 0;
float spawnT = 3.2f;
float introStart = -1, titleStart = -1, nowMs = 0;
float lastDh = 0, deadT = 0, retryAccum = 0, titleAccum = 0;
bool warned = false;
double walkW = 0, velSm = 0, duckSm = 0;
Particle particles[MAX_PARTICLES];
int particleCount = 0;
float nearMissT = -9999, earBendT = -9999, floorBannerT = -9999;
int lastFloor = 0, lastStepI = 0;
const char *deathCause = "A ROLLING BARREL";
uint8_t deathFb[7200];
bool deathFrozen = false;
Barrel barrels[MAX_BARRELS];
int barrelCount = 0;
TrapCtx runTraps[MAX_TRAPS];
int trapCount = 0;
int trapCursor = 10;
int trapCounts[5] = {};
TrapType trapLog[128];
int trapLogN = 0;
bool seenTrap[5] = {};
int nextTrapForce = -1;
TrapCtx *TC = nullptr;
double heroFallY = 0, fallT = 0;
bool fallDeath = false;
bool g_centre = false, g_skip = false;
float g_crank = 0;
int g_hold = 0;
float g_now = 0;

Proj proj(double j) {
  double a = HERO_A + j * STEP_A, d = cos(a);
  return {a, CX - R * sin(a), FEET_Y - j * STEP_H + 5.0 * (1.0 - d), d, 0.80 + 0.28 * (d * 0.5 + 0.5)};
}
int heroFootX() { return jsRound(proj(0).x) - 4; }

void addParticle(float x, float y, float vx, float vy, float life) {
  if (particleCount >= MAX_PARTICLES) return;
  particles[particleCount++] = {x, y, vx, vy, life};
}

void resetTraps(int seed);
void genTraps();
void render();
void die(const char *cause);
void startFallDeath(const char *cause);
void resetRun();
#ifdef BUNNY_ENABLE_INTRO
void skipIntro();
void replayIntro();
#endif
void goToTitle();
void handleInput();
void gameStep();
void applyCircle(float da);

const ba_art::Bitmap &titleBmp(const char *name) {
  if (!strcmp(name, "topCloud")) return ba_art::topCloud;
  if (!strcmp(name, "botCloud")) return ba_art::botCloud;
  if (!strcmp(name, "tower")) return ba_art::tower;
  if (!strcmp(name, "halo")) return ba_art::halo;
  if (!strcmp(name, "letters")) return ba_art::letters;
  if (!strcmp(name, "cape")) return ba_art::cape;
  if (!strcmp(name, "bunny")) return ba_art::bunny;
  if (!strcmp(name, "bridge")) return ba_art::bridge;
  if (!strcmp(name, "rule")) return ba_art::rule;
  if (!strcmp(name, "diamond")) return ba_art::diamond;
  if (!strcmp(name, "starTower")) return ba_art::starTower;
  if (!strcmp(name, "starBig")) return ba_art::starBig;
  if (!strcmp(name, "starSmall")) return ba_art::starSmall;
  return ba_art::starLeft;
}

void titleLayer(const char *name, int dx, int dy, float tone) {
  const ba_art::Bitmap &L = titleBmp(name);
  D->drawBitmap(L.x + dx, L.y + dy, L.bits, L.w, L.h, 1, nullptr, tone);
}
void titleLayerScaled(const char *name, float scale, float tone, int dy) {
  const ba_art::Bitmap &L = titleBmp(name);
  int dw = (int)fmaxf(1, (float)jsRound(L.w * scale)), dh = (int)fmaxf(1, (float)jsRound(L.h * scale));
  D->drawBitmapScaled(jsRound(L.x + L.w / 2.f - dw / 2.f), jsRound(L.y + L.h / 2.f - dh / 2.f) + dy, L.bits,
                      L.w, L.h, dw, dh, 1, nullptr, tone);
}

void polyFill(const float *xy, int n, int c, float tone = 1.f);
void polyEdge(const float *xy, int n, int c, float w, float tone = 1.f);
void drawIntroFlame(float bx, float by, float s, float t, int part, float tone);
void drawTorchStick(float gx, float gy, float s, float tone);
void drawTitleBunnyAt(float x, float y, float t, float tone, bool twitch, float scale);
void drawTitleScreen();
#ifdef BUNNY_ENABLE_INTRO
void drawIntroScreen();
#endif
void drawDeathOverlay(float deadAge);
void drawLogoDivider(int cx, int y, int halfW, int c, float s);

void tearPts(float cx, float baseY, float hh, float w, float curl, float *out) {
  float p[8][2] = {{cx - w / 2, baseY - 2},
                   {cx - w / 2 - 1, baseY - hh * 0.34f},
                   {cx - w * 0.32f + curl * 0.4f, baseY - hh * 0.72f},
                   {cx + curl, baseY - hh},
                   {cx + w * 0.30f + curl * 0.55f, baseY - hh * 0.68f},
                   {cx + w / 2, baseY - hh * 0.32f},
                   {cx + w / 2 - 1, baseY - 2},
                   {cx, baseY + 1}};
  for (int i = 0; i < 8; i++) {
    out[i * 2] = p[i][0];
    out[i * 2 + 1] = p[i][1];
  }
}

void polyFill(const float *xy, int n, int c, float tone) {
  for (int i = 1; i < n - 1; i++)
    D->fillTriangle(xy[0], xy[1], xy[i * 2], xy[i * 2 + 1], xy[(i + 1) * 2], xy[(i + 1) * 2 + 1], c, tone);
}
void polyEdge(const float *xy, int n, int c, float w, float tone) {
  for (int i = 0; i < n; i++) {
    int j = (i + 1) % n;
    D->drawTaperedLimb(xy[i * 2], xy[i * 2 + 1], xy[j * 2], xy[j * 2 + 1], w, w, c, tone);
  }
}

void drawIntroFlame(float bx, float by, float s, float t, int part, float tone) {
  if (s <= 0.03f) return;
  float tiny = clamp01((0.55f - s) / 0.25f);
  float H = 24 * s * (1 + 0.12f * tiny) * (1 + 0.07f * sinf(t * 11));
  float W = 15 * s * (1 + 0.35f * tiny);
  float curl = sinf(t * 6.3f) * (1.6f * s + 0.9f * tiny);
  float pts[16];
  if (part != 1) {
    tearPts(bx, by + 1, H + 2, W + 3, curl, pts);
    polyFill(pts, 8, 0, tone);
    tearPts(bx, by, H, W, curl, pts);
    polyFill(pts, 8, 1, tone);
  }
  if (part != 0) {
    tearPts(bx + curl * 0.16f, by - 1, H * lerp(0.62f, 0.40f, tiny), W * lerp(0.58f, 0.38f, tiny), curl * 0.55f,
            pts);
    polyFill(pts, 8, 0, tone);
    tearPts(bx, by - 1, H * lerp(0.37f, 0.26f, tiny), W * lerp(0.34f, 0.24f, tiny), curl * 0.3f, pts);
    polyFill(pts, 8, 1, tone);
    D->fillEllipse(jsRound(bx), jsRound(by - 2), fmaxf(1, (float)jsRound(W * 0.32f)),
                   fmaxf(1, (float)jsRound(3 * s)), 1, tone);
  }
}

void drawTorchStick(float gx, float gy, float s, float tone) {
  if (tone <= 0.03f) return;
  float cx = gx + 3.5f * s, cy = gy - 3.5f * s;
  D->drawTaperedLimb(gx - 0.8f * s, gy + 0.8f * s, cx, cy, 3.0f * s, 2.4f * s, 0, tone);
  D->drawTaperedLimb(gx - 0.8f * s, gy + 0.8f * s, cx, cy, 1.3f * s, 1.1f * s, 1, tone);
  D->fillEllipse(jsRound(cx), jsRound(cy), fmaxf(1, (float)jsRound(1.8f * s)), fmaxf(1, (float)jsRound(1.1f * s)),
                 0, tone);
  D->drawLine(jsRound(cx - 1.6f * s), jsRound(cy - 0.8f * s), jsRound(cx + 1.6f * s), jsRound(cy - 0.8f * s), 1,
              tone);
  D->fillEllipse(jsRound(gx), jsRound(gy), fmaxf(1, (float)jsRound(1.6f * s)), fmaxf(1, (float)jsRound(1.3f * s)),
                 1, tone);
  D->drawEllipseArc(jsRound(gx), jsRound(gy), (int)fmaxf(1, (float)jsRound(1.6f * s)),
                    (int)fmaxf(1, (float)jsRound(1.3f * s)), 0, 3.14159265f, 0, fmaxf(1, (float)jsRound(s)),
                    tone);
}

void blitTitle(float bx, float by, const ba_art::Bitmap &L, float scale, float tone) {
  D->drawBitmapScaled(i32(bx), i32(by), L.bits, L.w, L.h, (int)fmaxf(1, (float)jsRound(L.w * scale)),
                      (int)fmaxf(1, (float)jsRound(L.h * scale)), 1, nullptr, tone);
}

void drawTitleBunnyAt(float x, float y, float t, float tone, bool twitch, float scale) {
  if (scale <= 0) scale = 1;
  const ba_art::Bitmap &cape = ba_art::cape, &bun = ba_art::bunny;
  int capeX = jsRound(x + (cape.x - bun.x) * scale);
  int capeY = jsRound(y + (cape.y - bun.y) * scale);
  if (scale > 1.05f) {
    int ox[4] = {-1, 1, 0, 0}, oy[4] = {0, 0, -1, 1};
    for (int i = 0; i < 4; i++) {
      blitTitle((float)(capeX + ox[i]), (float)(capeY + oy[i]), cape, scale, tone);
      blitTitle(x + ox[i], y + oy[i], bun, scale, tone);
    }
  }
  blitTitle((float)capeX, (float)capeY, cape, scale, tone);
  if (scale <= 1.05f) {
    for (int srcY = 0; srcY < cape.h; srcY += 6) {
      int rows = cape.h - srcY < 6 ? cape.h - srcY : 6;
      int cdx = jsRound(sinf(t * 5.4f - srcY * 0.34f) * (0.5f + (float)srcY / cape.h)) - 1;
      D->drawBitmapRegion(capeX + cdx, capeY + srcY, cape.bits, cape.w, cape.h, srcY, rows, 1, nullptr, tone);
    }
  } else {
    int fdx = jsRound((sinf(t * 5.4f) - 1) * scale);
    blitTitle((float)(capeX + fdx), (float)(capeY + jsRound(sinf(t * 4.1f) * scale * 0.5f)), cape, scale, tone);
  }
  blitTitle(x, y, bun, scale, tone);
  if (twitch && scale <= 1.05f)
    D->drawBitmapRegion(i32(x) + 1, i32(y), bun.bits, bun.w, bun.h, 0, 14, 1, nullptr, tone);
  else if (twitch) {
    int stride = (bun.w + 7) >> 3, bs = (int)fmaxf(1, ceilf(scale));
    for (int sy = 0; sy < 14; sy++)
      for (int sx = 0; sx < bun.w; sx++) {
        if (!((pgm_read_byte(bun.bits + sy * stride + (sx >> 3)) >> (7 - (sx & 7))) & 1)) continue;
        D->fillRect(jsRound(x + scale + sx * scale), jsRound(y + sy * scale), bs, bs, 1, tone);
      }
  }
}

void drawTitleScreen() {
  if (titleStart < 0 && nowMs > 0) titleStart = nowMs;
  float t = titleStart < 0 ? 0 : (nowMs - titleStart) / 1000.f;
  D->clear(0);
  float fade = clamp01(t / 0.45f);
  for (int i = 0; i < 12; i++) {
    float rise = fmodf(t * (6 + (i % 5) * 1.7f) + i * 47, 196);
    int ex = 10 + ((i * 61) % 220) + jsRound(sinf(t * 0.9f + i * 2.1f) * 3);
    int ey = jsRound(206 - rise);
    float etone = fade * fminf(1, rise / 18) * fminf(1, (196 - rise) / 26);
    if (etone > 0.05f) D->fillRect(ex, ey, 1, 1, 1, 0.25f + 0.75f * etone);
  }
  titleLayer("topCloud", jsRound(-7 * (1 - easeOut(clamp01(t / 0.8f))) + 2 * sinf(t * 0.32f)), 0, fade);
  titleLayer("tower", 0, jsRound(4 * (1 - easeOut(clamp01(t / 0.7f)))), fade);
  int haloDy = jsRound(sinf(t * 1.7f) + 3 * (1 - easeOut(clamp01(t / 0.7f))));
  titleLayer("halo", 0, haloDy, fade * (0.82f + 0.18f * (0.5f + 0.5f * sinf(t * 2.6f))));
  for (int k = 0; k < 2; k++) {
    float a = t * 1.9f + k * 3.14159265f;
    int gx = jsRound(190 + 33 * cosf(a)), gy = jsRound(39 + 8 * sinf(a)) + haloDy;
    D->fillRect(gx - 1, gy - 1, 3, 2, 0);
    float sa = a + 0.55f;
    D->setPixel(jsRound(190 + 33 * cosf(sa)), jsRound(39 + 8 * sinf(sa)) + haloDy, 1);
  }
  titleLayer("botCloud", jsRound(7 * (1 - easeOut(clamp01((t - 0.1f) / 0.8f))) - 2 * sinf(t * 0.26f + 1.2f)), 0,
             fade);
  titleLayer("bridge", 0, jsRound(3 * (1 - easeOut(clamp01((t - 0.15f) / 0.7f)))), fade);
  int bunDy = jsRound(6 * (1 - easeOut(clamp01((t - 0.25f) / 0.75f)))) + jsRound(sinf(t * 2.3f) * 0.8f);
  drawTitleBunnyAt((float)ba_art::bunny.x, (float)(ba_art::bunny.y + bunDy), t, fade,
                   t > 1.4f && fmodf(t, 3.7f) > 3.42f, 1);
  int letDy = jsRound(8 * (1 - easeOut(clamp01(t / 0.95f))));
  titleLayer("letters", 0, letDy, clamp01(t / 0.32f));
  float cycle = fmodf(t, 5.2f);
  if (t > 1.4f && cycle > 3.4f) {
    float bandX = -30 + ((cycle - 3.4f) / 1.3f) * 340;
    const ba_art::Bitmap &L = ba_art::letters;
    int stride = (L.w + 7) >> 3;
    for (int j = 0; j < L.h; j++)
      for (int q = 0; q < L.w; q++) {
        if (!((pgm_read_byte(L.bits + j * stride + (q >> 3)) >> (7 - (q & 7))) & 1)) continue;
        if (fabsf((L.x + q) + 0.45f * (L.y + j + letDy) - bandX) < 6 && ((q + j) & 1))
          D->plot(L.x + q, L.y + j + letDy, 0);
      }
  }
  int cupX = ba_art::bunny.x + 44, cupY = ba_art::bunny.y + bunDy + 30;
  float torchS = TORCH_SETTLE * (0.94f + 0.06f * sinf(t * 9));
  drawIntroFlame((float)cupX, (float)cupY, torchS, t, 0, fade);
  drawTorchStick(cupX - 3.5f, cupY + 3.5f, 1, fade);
  drawIntroFlame((float)cupX, (float)cupY, torchS, t, 1, fade);
  struct Star {
    const char *n;
    float delay, period, phase;
  } stars[4] = {{"starTower", 0.35f, 2.2f, 0},
                {"starBig", 0.5f, 1.7f, 2.1f},
                {"starSmall", 0.65f, 1.4f, 4.0f},
                {"starLeft", 0.8f, 1.9f, 1.2f}};
  for (int i = 0; i < 4; i++) {
    float pop = 0.25f + 0.75f * easeOut(clamp01((t - stars[i].delay) / 0.45f));
    float tw = 1 + 0.15f * sinf(t * 2 * 3.14159265f / stars[i].period + stars[i].phase);
    titleLayerScaled(stars[i].n, pop * tw, fade, 0);
  }
  titleLayer("rule", 0, 0, fade);
  titleLayerScaled("diamond", 1 + 0.12f * sinf(t * 2.6f), fade, 0);
  if (best >= 1 && t > 0.9f) {
    char bl[24];
    snprintf(bl, sizeof(bl), "BEST %dM", (int)floor(best));
    D->drawText(236 - D->textWidth(bl, 1), 206, bl, 1, 1, 0.85f * fade);
  }
  if (t > 0.6f) {
    float pa = clamp01((t - 0.6f) / 0.35f);
    float pulse = pa * (0.78f + 0.22f * (0.5f + 0.5f * sinf(t * 3.4f)));
    D->drawCenteredText(120, 219, "Circle to start", 1, 2, pulse);
    int dxs[2] = {18, 222};
    for (int i = 0; i < 2; i++) {
      int dx = dxs[i];
      D->fillTriangle((float)dx, 221, (float)(dx + 4), 226, (float)dx, 231, 1, pulse);
      D->fillTriangle((float)dx, 221, (float)(dx - 4), 226, (float)dx, 231, 1, pulse);
    }
  }
}

void initHeroSprites() {
  for (int i = 0; i < 4; i++) {
    copySprite(heroBase[i], *ba_art::heroFrames[i]);
    heroAnim[i] = heroBase[i];
    cutBits(heroAnim[i], false, true, true);
    heroFall[i] = heroBase[i];
    cutBits(heroFall[i], true, false, false);
    heroAnimFall[i] = heroFall[i];
    cutBits(heroAnimFall[i], false, false, true);
  }
}

// Remaining game, intro, traps and render continue in this file.
#ifdef BUNNY_ENABLE_INTRO
#include "game_intro.inc"
#endif
#include "game_rest.inc"
#include "game_traps.inc"
#include "game_play.inc"

}  // namespace

void BunnyGame::begin(uint32_t seed) { bunnyBegin(*this, seed); }
void BunnyGame::setBest(float metres) { bunnySetBest(*this, metres); }
void BunnyGame::step(float now, float crankRadians, int holdDir, bool centreClick, bool skipOrStart) {
  bunnyStep(*this, now, crankRadians, holdDir, centreClick, skipOrStart);
}
