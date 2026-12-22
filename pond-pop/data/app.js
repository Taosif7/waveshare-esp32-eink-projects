(() => {
  const GAME_NAME = "Pond Pop";
  const W = 256;
  const H = 240;

  const canvas = document.getElementById("game");
  const ctx = canvas.getContext("2d", { alpha: false });
  ctx.imageSmoothingEnabled = false;

  const frameEl = document.getElementById("frame");
  const uiEl = document.getElementById("ui");
  const startEl = document.getElementById("start");
  const startBtn = document.getElementById("start-btn");
  const startKicker = document.getElementById("start-kicker");
  const fsBtn = document.getElementById("fs-btn");
  const hudScore = document.getElementById("hud-score");
  const hudRound = document.getElementById("hud-round");
  const hudShots = document.getElementById("hud-shots");
  const hudHits = document.getElementById("hud-hits");
  const bannerEl = document.getElementById("banner");
  const popupEl = document.getElementById("popup");
  const titleCard = document.getElementById("title-card");
  const titleName = document.getElementById("title-name");
  const titleMode = document.getElementById("title-mode");
  const titleHi = document.getElementById("title-hi");
  const debugEl = document.getElementById("debug");

  if (startKicker) startKicker.textContent = GAME_NAME;
  if (titleName) titleName.textContent = GAME_NAME;
  document.title = GAME_NAME;

  const BAYER4 = [0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5];
  const bayerThreshold = (x, y) => (BAYER4[((y & 3) << 2) | (x & 3)] + 0.5) / 16;

  const hex = (h) => {
    const s = h.replace("#", "");
    return [parseInt(s.slice(0, 2), 16), parseInt(s.slice(2, 4), 16), parseInt(s.slice(4, 6), 16)];
  };
  const mix = (a, b, t) => [
    Math.round(a[0] + (b[0] - a[0]) * t),
    Math.round(a[1] + (b[1] - a[1]) * t),
    Math.round(a[2] + (b[2] - a[2]) * t),
  ];
  const clamp255 = (v) => Math.max(0, Math.min(255, Math.round(v)));

  function shiftHue(c, deg, satMul) {
    const r = c[0] / 255, g = c[1] / 255, b = c[2] / 255;
    const max = Math.max(r, g, b), min = Math.min(r, g, b);
    let h = 0;
    const l = (max + min) / 2;
    const d = max - min;
    let s = d === 0 ? 0 : d / (1 - Math.abs(2 * l - 1));
    if (d !== 0) {
      if (max === r) h = ((g - b) / d) % 6;
      else if (max === g) h = (b - r) / d + 2;
      else h = (r - g) / d + 4;
      h *= 60;
    }
    h = (h + deg + 360) % 360;
    s = Math.min(1, s * (satMul || 1));
    const ch = (1 - Math.abs(2 * l - 1)) * s;
    const x = ch * (1 - Math.abs(((h / 60) % 2) - 1));
    const m = l - ch / 2;
    let rr = 0, gg = 0, bb = 0;
    if (h < 60) [rr, gg, bb] = [ch, x, 0];
    else if (h < 120) [rr, gg, bb] = [x, ch, 0];
    else if (h < 180) [rr, gg, bb] = [0, ch, x];
    else if (h < 240) [rr, gg, bb] = [0, x, ch];
    else if (h < 300) [rr, gg, bb] = [x, 0, ch];
    else [rr, gg, bb] = [ch, 0, x];
    return [clamp255((rr + m) * 255), clamp255((gg + m) * 255), clamp255((bb + m) * 255)];
  }

  function makeRamp(base, steps) {
    const b = typeof base === "string" ? hex(base) : base;
    const shadowTint = shiftHue(b, -28, 1.15);
    const lightTint = shiftHue(b, 18);
    const darkest = mix(mix(shadowTint, [8, 8, 22], 0.45), [0, 0, 0], 0.35);
    const dark = mix(shadowTint, [0, 0, 0], 0.25);
    const light = mix(lightTint, [255, 255, 255], 0.45);
    const lightest = mix(lightTint, [255, 255, 255], 0.8);
    return steps === 4 ? [darkest, dark, b, light] : [darkest, dark, b, light, lightest];
  }

  const INK = [8, 6, 16];
  const RAMP = {
    sky: [
      [18, 12, 42],
      [58, 32, 92],
      [138, 58, 104],
      [214, 118, 78],
      [244, 196, 112],
    ],
    sun: makeRamp("#ffd27a"),
    hillFar: makeRamp("#3a2860"),
    hillNear: makeRamp("#2a2048"),
    tree: makeRamp("#1c3040"),
    water: makeRamp("#1a5a62"),
    foam: makeRamp("#7ec8b0", 4),
    reed: makeRamp("#2a4a34"),
    bank: makeRamp("#1c3028"),
    duck: makeRamp("#2ec4b0"),
    wing: makeRamp("#1a8a84"),
    belly: makeRamp("#f0d8a8"),
    crest: makeRamp("#e85d4c"),
    beak: makeRamp("#f0a030"),
    frog: makeRamp("#6bcb4a"),
    frogBelly: makeRamp("#d4e89a"),
    plate: makeRamp("#2a2040"),
    lily: makeRamp("#3a7a48"),
    cloud: makeRamp("#c8a0b8", 4),
    burst: makeRamp("#ffe08a"),
  };

  class PixBuf {
    constructor(w, h) {
      this.w = w;
      this.h = h;
      this.img = ctx.createImageData(w, h);
      this.data = this.img.data;
    }
    set(x, y, c) {
      const ix = x | 0, iy = y | 0;
      if (ix < 0 || ix >= this.w || iy < 0 || iy >= this.h) return;
      const i = (iy * this.w + ix) * 4;
      this.data[i] = c[0];
      this.data[i + 1] = c[1];
      this.data[i + 2] = c[2];
      this.data[i + 3] = 255;
    }
    get(x, y) {
      const i = ((y | 0) * this.w + (x | 0)) * 4;
      return [this.data[i], this.data[i + 1], this.data[i + 2]];
    }
    bayerHit(x, y, prob) {
      if (prob <= 0) return false;
      if (prob >= 1) return true;
      return prob > bayerThreshold(x, y);
    }
    pickRamp(x, y, ramp, t) {
      const ct = Math.max(0, Math.min(0.9999, t));
      const maxI = ramp.length - 1;
      const pos = ct * maxI;
      const lo = Math.floor(pos);
      const frac = pos - lo;
      return frac > bayerThreshold(x, y) ? ramp[Math.min(maxI, lo + 1)] : ramp[lo];
    }
    rect(x, y, w, h, c) {
      const x0 = Math.max(0, Math.round(x)), y0 = Math.max(0, Math.round(y));
      const x1 = Math.min(this.w, Math.round(x + w)), y1 = Math.min(this.h, Math.round(y + h));
      for (let py = y0; py < y1; py++) for (let px = x0; px < x1; px++) this.set(px, py, c);
    }
    ditherRect(x, y, w, h, ramp, t0, t1) {
      const x0 = Math.max(0, Math.round(x)), y0 = Math.max(0, Math.round(y));
      const x1 = Math.min(this.w, Math.round(x + w)), y1 = Math.min(this.h, Math.round(y + h));
      for (let py = y0; py < y1; py++) {
        const u = (py - y0) / Math.max(1, h - 1);
        const t = t0 + (t1 - t0) * u;
        for (let px = x0; px < x1; px++) this.set(px, py, this.pickRamp(px, py, ramp, t));
      }
    }
    ditherGlow(cx, cy, r, c, strength) {
      for (let py = Math.max(0, Math.floor(cy - r)); py <= Math.min(this.h - 1, Math.ceil(cy + r)); py++) {
        for (let px = Math.max(0, Math.floor(cx - r)); px <= Math.min(this.w - 1, Math.ceil(cx + r)); px++) {
          const dist = Math.hypot(px - cx, py - cy);
          if (dist <= r && this.bayerHit(px, py, (1 - dist / r) ** 1.6 * strength)) this.set(px, py, c);
        }
      }
    }
    ellipse(cx, cy, rx, ry, c) {
      for (let py = Math.max(0, Math.floor(cy - ry)); py <= Math.min(this.h - 1, Math.ceil(cy + ry)); py++) {
        for (let px = Math.max(0, Math.floor(cx - rx)); px <= Math.min(this.w - 1, Math.ceil(cx + rx)); px++) {
          const dx = (px - cx) / rx, dy = (py - cy) / ry;
          if (dx * dx + dy * dy <= 1) this.set(px, py, c);
        }
      }
    }
    shadedEllipse(cx, cy, rx, ry, ramp, outline) {
      const rOutX = rx + 1, rOutY = ry + 1;
      for (let py = Math.max(0, Math.floor(cy - rOutY)); py <= Math.min(this.h - 1, Math.ceil(cy + rOutY)); py++) {
        for (let px = Math.max(0, Math.floor(cx - rOutX)); px <= Math.min(this.w - 1, Math.ceil(cx + rOutX)); px++) {
          const nx = (px - cx) / rx, ny = (py - cy) / ry;
          const d = nx * nx + ny * ny;
          const ox = (px - cx) / rOutX, oy = (py - cy) / rOutY;
          if (ox * ox + oy * oy > 1) continue;
          if (d > 1) {
            this.set(px, py, outline || INK);
            continue;
          }
          const nz = Math.sqrt(Math.max(0, 1 - d));
          const ndl = Math.max(0, nx * -0.48 + ny * -0.56 + nz * 0.68);
          const rim = (1 - nz) * 0.14;
          this.set(px, py, this.pickRamp(px, py, ramp, Math.min(0.99, 0.16 + ndl * 0.82 + rim)));
        }
      }
      const sx = Math.round(cx - rx * 0.34), sy = Math.round(cy - ry * 0.34);
      this.set(sx, sy, ramp[ramp.length - 1]);
      if (rx >= 8) this.set(sx + 1, sy, ramp[ramp.length - 1]);
    }
    contactShadow(cx, cy, rx, ry, strength) {
      for (let py = Math.floor(cy - ry); py <= Math.ceil(cy + ry); py++) {
        for (let px = Math.floor(cx - rx); px <= Math.ceil(cx + rx); px++) {
          const d = ((px - cx) / rx) ** 2 + ((py - cy) / ry) ** 2;
          if (d <= 1 && this.bayerHit(px, py, (1 - d) * strength)) this.set(px, py, INK);
        }
      }
    }
    ditherSweep(t, c) {
      const band = 28;
      for (let y = 0; y < this.h; y++) {
        for (let x = 0; x < this.w; x++) {
          const u = x / this.w;
          const edge = t * (1 + band / this.w);
          const p = Math.max(0, Math.min(1, (edge - u) * (this.w / band)));
          if (this.bayerHit(x, y, p)) this.set(x, y, c);
        }
      }
    }
    blit() {
      ctx.putImageData(this.img, 0, 0);
    }
  }

  const buf = new PixBuf(W, H);

  const clamp01 = (v) => Math.max(0, Math.min(1, v));
  const easeOutCubic = (t) => 1 - (1 - clamp01(t)) ** 3;
  const jitter = (t, seed, amp) => Math.sin(t * 7.2 + seed * 2.1) * amp;
  const idleBob = (t, seed, amp) => Math.cos(t * 2.4 + seed * 1.3) * amp;

  let scale = 1;
  let started = false;
  let audioCtx = null;
  let master = null;
  let noiseBuf = null;
  let ws = null;
  let gunLive = false;
  let lastGunMs = 0;
  let aimMode = "mouse";
  let sens = 3;
  let debug = false;
  let msgCount = 0;
  let msgRate = 0;
  let lastRateMs = 0;

  const mouse = { x: 128, y: 120 };
  const aim = { x: 128, y: 120 };
  let flash = 0;
  let muzzle = 0;
  let shake = 0;
  let hitPop = null;
  let wipe = 0;
  let wipeDir = 1;

  const STATE = {
    TITLE: "title",
    ROUND: "round",
    FLY: "fly",
    SIDEKICK: "sidekick",
    TALLY: "tally",
    OVER: "over",
  };

  let state = STATE.TITLE;
  let stateT = 0;
  let round = 1;
  let score = 0;
  let hi = Number(localStorage.getItem("pondpop_hi") || "0") || 0;
  let birdsLeft = 0;
  let birdsHit = 0;
  let shots = 3;
  let quota = 6;
  let waveHits = 0;
  let birds = [];
  let feathers = [];
  let sidekickT = 0;
  let sidekickHit = false;
  let flyTime = 0;
  let worldT = 0;
  let popup = null;

  const DUCK_W = 40;
  const DUCK_H = 28;

  function fitCanvas() {
    const sx = Math.max(1, Math.floor(window.innerWidth / W));
    const sy = Math.max(1, Math.floor(window.innerHeight / H));
    scale = Math.max(1, Math.min(sx, sy));
    const cssW = W * scale;
    const cssH = H * scale;
    canvas.style.width = cssW + "px";
    canvas.style.height = cssH + "px";
    if (frameEl) {
      frameEl.style.width = cssW + "px";
      frameEl.style.height = cssH + "px";
    }
  }

  function canvasPos(ev) {
    const r = canvas.getBoundingClientRect();
    return {
      x: Math.max(0, Math.min(W - 1, ((ev.clientX - r.left) / r.width) * W)),
      y: Math.max(0, Math.min(H - 1, ((ev.clientY - r.top) / r.height) * H)),
    };
  }

  function ensureAudio() {
    if (!audioCtx) {
      const AC = window.AudioContext || window.webkitAudioContext;
      audioCtx = new AC();
      master = audioCtx.createGain();
      master.gain.value = 0.22;
      master.connect(audioCtx.destination);
      const rate = audioCtx.sampleRate;
      const len = Math.floor(rate * 0.4);
      noiseBuf = audioCtx.createBuffer(1, len, rate);
      const data = noiseBuf.getChannelData(0);
      for (let i = 0; i < len; i++) data[i] = Math.random() * 2 - 1;
    }
    if (audioCtx.state === "suspended") audioCtx.resume();
  }

  function tone(freq, dur, type, vol, slide) {
    if (!audioCtx) return;
    const t0 = audioCtx.currentTime;
    const osc = audioCtx.createOscillator();
    const g = audioCtx.createGain();
    osc.type = type || "square";
    osc.frequency.setValueAtTime(freq, t0);
    if (slide) osc.frequency.exponentialRampToValueAtTime(Math.max(40, slide), t0 + dur);
    g.gain.setValueAtTime(0.0001, t0);
    g.gain.exponentialRampToValueAtTime(vol || 0.2, t0 + 0.01);
    g.gain.exponentialRampToValueAtTime(0.0001, t0 + dur);
    osc.connect(g);
    g.connect(master);
    osc.start(t0);
    osc.stop(t0 + dur + 0.02);
  }

  function noiseBurst(dur, hp, vol) {
    if (!audioCtx || !noiseBuf) return;
    const t0 = audioCtx.currentTime;
    const src = audioCtx.createBufferSource();
    src.buffer = noiseBuf;
    const f = audioCtx.createBiquadFilter();
    f.type = "bandpass";
    f.frequency.value = hp;
    const g = audioCtx.createGain();
    g.gain.setValueAtTime(vol, t0);
    g.gain.exponentialRampToValueAtTime(0.0001, t0 + dur);
    src.connect(f);
    f.connect(g);
    g.connect(master);
    src.start(t0);
    src.stop(t0 + dur + 0.02);
  }

  function sfxShot() {
    noiseBurst(0.12, 1800, 0.5);
    tone(180, 0.08, "square", 0.18, 60);
  }
  function sfxHit() {
    tone(520, 0.08, "square", 0.18);
    tone(780, 0.12, "square", 0.14);
  }
  function sfxMiss() {
    tone(220, 0.18, "triangle", 0.16, 90);
  }
  function sfxRound() {
    tone(392, 0.1, "square", 0.14);
    setTimeout(() => tone(523, 0.1, "square", 0.14), 90);
    setTimeout(() => tone(659, 0.16, "square", 0.16), 180);
  }
  function sfxSidekick() {
    tone(330, 0.08, "triangle", 0.14);
    setTimeout(() => tone(440, 0.12, "triangle", 0.14), 80);
  }
  function sfxOver() {
    tone(392, 0.14, "square", 0.14);
    setTimeout(() => tone(330, 0.14, "square", 0.14), 140);
    setTimeout(() => tone(262, 0.28, "square", 0.16), 280);
  }
  function sfxStart() {
    tone(523, 0.08, "square", 0.12);
    setTimeout(() => tone(784, 0.14, "square", 0.14), 80);
  }

  function connectWs() {
    if (location.protocol === "file:") return;
    const proto = location.protocol === "https:" ? "wss" : "ws";
    try {
      ws = new WebSocket(`${proto}://${location.host}/ws`);
    } catch (err) {
      ws = null;
      return;
    }
    ws.addEventListener("message", (ev) => {
      msgCount++;
      let msg;
      try {
        msg = JSON.parse(ev.data);
      } catch (err) {
        return;
      }
      if (!msg || !msg.t) return;
      if (msg.t === "hello") {
        gunLive = true;
        lastGunMs = performance.now();
        aimMode = msg.mode || "gun";
        if (msg.sens) sens = msg.sens;
      } else if (msg.t === "aim") {
        gunLive = true;
        lastGunMs = performance.now();
        aim.x = msg.x;
        aim.y = msg.y;
      } else if (msg.t === "shot") {
        gunLive = true;
        lastGunMs = performance.now();
        fireAt(msg.x, msg.y);
      } else if (msg.t === "recenter") {
        aim.x = 128;
        aim.y = 120;
      } else if (msg.t === "trigger" && msg.down) {
        if (state === STATE.TITLE || state === STATE.OVER) beginRun();
      }
    });
    ws.addEventListener("close", () => {
      gunLive = false;
      setTimeout(connectWs, 1500);
    });
  }

  function sendGun(obj) {
    if (ws && ws.readyState === 1) ws.send(JSON.stringify(obj));
  }

  function usingMouse() {
    if (!gunLive) return true;
    if (performance.now() - lastGunMs > 2000) return true;
    return false;
  }

  function startWipe() {
    wipe = 1;
    wipeDir = 1;
  }

  function spawnWave() {
    birds = [];
    feathers = [];
    shots = 3;
    waveHits = 0;
    flyTime = 0;
    const want = birdsLeft >= 2 ? 2 : 1;
    const n = Math.max(1, Math.min(want, birdsLeft));
    for (let i = 0; i < n; i++) {
      const fromLeft = i === 0 ? Math.random() < 0.5 : birds[0].vx < 0;
      birds.push({
        x: fromLeft ? -46 : W + 8,
        y: 48 + Math.random() * 46,
        vx: (fromLeft ? 1 : -1) * (30 + round * 4 + Math.random() * 10),
        vy: (Math.random() - 0.5) * 12,
        phase: Math.random() * Math.PI * 2,
        flap: i * 0.18,
        delay: i * 0.28,
        alive: true,
        falling: false,
        gone: false,
        hit: false,
        seed: 3 + i * 5,
        bank: 0,
      });
    }
  }

  function beginRun() {
    round = 1;
    score = 0;
    birdsHit = 0;
    startWipe();
    enterRound();
    sfxStart();
  }

  function enterRound() {
    state = STATE.ROUND;
    stateT = 0;
    birdsLeft = 10;
    birdsHit = 0;
    quota = Math.min(9, 6 + Math.floor((round - 1) / 2));
    startWipe();
    sfxRound();
  }

  function enterFly() {
    state = STATE.FLY;
    stateT = 0;
    spawnWave();
  }

  function enterSidekick(hit) {
    state = STATE.SIDEKICK;
    stateT = 0;
    sidekickT = 0;
    sidekickHit = hit;
    sfxSidekick();
  }

  function enterTally() {
    state = STATE.TALLY;
    stateT = 0;
    startWipe();
  }

  function enterOver() {
    state = STATE.OVER;
    stateT = 0;
    startWipe();
    if (score > hi) {
      hi = score;
      localStorage.setItem("pondpop_hi", String(hi));
    }
    sfxOver();
  }

  function fireAt(x, y) {
    if (!started) return;
    muzzle = 1;
    flash = 0.22;
    sfxShot();
    if (state === STATE.TITLE || state === STATE.OVER) {
      beginRun();
      return;
    }
    if (state !== STATE.FLY) return;
    if (shots <= 0) return;
    shots--;
    let best = null;
    let bestD = 1e9;
    for (const b of birds) {
      if (!b.alive || b.falling || b.gone || b.delay > 0) continue;
      const cx = b.x + DUCK_W * 0.5;
      const cy = b.y + DUCK_H * 0.5;
      const d = Math.hypot(x - cx, y - cy);
      if (d < 30 && d < bestD) {
        best = b;
        bestD = d;
      }
    }
    if (best) {
      best.alive = false;
      best.falling = true;
      best.hit = true;
      best.vy = 18;
      waveHits++;
      birdsHit++;
      const gained = 100 + shots * 20;
      score += gained;
      sfxHit();
      shake = 0.28;
      hitPop = { x: best.x + 20, y: best.y + 14, t: 0.72 };
      popup = { x: best.x + 20, y: best.y + 8, text: "+" + gained, t: 0.72 };
      for (let i = 0; i < 18; i++) {
        feathers.push({
          x: best.x + 20,
          y: best.y + 14,
          vx: (Math.random() - 0.5) * 90,
          vy: -30 - Math.random() * 50,
          life: 0.7 + Math.random() * 0.25,
          ramp: Math.random() < 0.5 ? RAMP.duck : RAMP.crest,
        });
      }
    }
  }

  function update(dt) {
    worldT += dt;
    if (flash > 0) flash -= dt;
    if (muzzle > 0) muzzle -= dt * 4;
    if (shake > 0) shake -= dt;
    if (wipe > 0) wipe = Math.max(0, wipe - dt * 2.6);
    if (hitPop) {
      hitPop.t -= dt;
      if (hitPop.t <= 0) hitPop = null;
    }
    if (popup) {
      popup.t -= dt;
      popup.y -= 18 * dt;
      if (popup.t <= 0) popup = null;
    }
    stateT += dt;

    if (usingMouse()) {
      aim.x = mouse.x;
      aim.y = mouse.y;
      aimMode = gunLive ? aimMode : "mouse";
    }

    const now = performance.now();
    if (now - lastRateMs > 1000) {
      msgRate = msgCount;
      msgCount = 0;
      lastRateMs = now;
    }

    if (state === STATE.ROUND && stateT > 1.6) enterFly();

    if (state === STATE.FLY) {
      flyTime += dt;
      for (const b of birds) {
        if (b.gone) continue;
        if (b.delay > 0) {
          b.delay -= dt;
          continue;
        }
        b.flap += dt * 9;
        if (b.falling) {
          b.vy += 90 * dt;
          b.y += b.vy * dt;
          b.x += b.vx * 0.15 * dt;
          b.bank += dt * 8;
          if (b.y > H - 40) {
            b.falling = false;
            b.gone = true;
          }
        } else if (b.alive) {
          b.phase += dt * 2.6;
          const ease = 0.85 + 0.15 * Math.sin(b.phase);
          b.x += b.vx * dt * ease + jitter(worldT, b.seed, 0.15);
          b.y += Math.sin(b.phase) * 16 * dt + b.vy * dt + idleBob(worldT, b.seed, 0.08);
          b.bank = Math.max(-0.35, Math.min(0.35, b.vy * 0.02 + Math.cos(b.phase) * 0.12));
          if (b.y < 28) b.y = 28;
          if (b.y > 108) b.y = 108;
          if (b.x < -50 || b.x > W + 50 || flyTime > 7.2) {
            b.alive = false;
            b.gone = true;
          }
        }
      }
      for (let i = feathers.length - 1; i >= 0; i--) {
        const f = feathers[i];
        f.life -= dt;
        f.vy += 46 * dt;
        f.x += f.vx * dt;
        f.y += f.vy * dt;
        if (f.life <= 0) feathers.splice(i, 1);
      }
      const still = birds.some((b) => (b.alive && !b.gone) || b.falling || b.delay > 0);
      const popping = hitPop && hitPop.t > 0;
      if (!still && !popping) {
        birdsLeft -= birds.length;
        const hit = waveHits > 0;
        if (!hit) sfxMiss();
        enterSidekick(hit);
      }
    }

    if (state === STATE.SIDEKICK) {
      sidekickT += dt;
      if (sidekickT > 1.9) {
        if (birdsLeft <= 0) enterTally();
        else enterFly();
      }
    }

    if (state === STATE.TALLY && stateT > 2.4) {
      if (birdsHit >= quota) {
        round++;
        if (round > 8) enterOver();
        else enterRound();
      } else {
        enterOver();
      }
    }
  }

  function drawSky() {
    for (let y = 0; y < 128; y++) {
      const t = y / 127;
      for (let x = 0; x < W; x++) buf.set(x, y, buf.pickRamp(x, y, RAMP.sky, t));
    }
    const sunX = 198 + Math.sin(worldT * 0.15) * 2;
    buf.ditherGlow(sunX, 92, 28, RAMP.sun[3], 0.7);
    buf.shadedEllipse(sunX, 92, 9, 9, RAMP.sun, INK);

    const cloudShift = (worldT * 6) % (W + 40);
    for (let i = 0; i < 3; i++) {
      const cx = ((i * 90 + 20 - cloudShift) % (W + 50)) - 10;
      const cy = 28 + i * 10;
      buf.shadedEllipse(cx, cy, 16, 5, RAMP.cloud, RAMP.cloud[0]);
      buf.shadedEllipse(cx + 10, cy + 1, 12, 4, RAMP.cloud, RAMP.cloud[0]);
    }

    for (let x = 0; x < W; x++) {
      const far = 108 + Math.sin(x * 0.04) * 5 + Math.sin(x * 0.11) * 2;
      const near = 116 + Math.sin(x * 0.05 + 1.2) * 4;
      for (let y = Math.floor(far); y < 128; y++) {
        buf.set(x, y, buf.pickRamp(x, y, RAMP.hillFar, 0.35 + (y - far) / 24));
      }
      for (let y = Math.floor(near); y < 128; y++) {
        buf.set(x, y, buf.pickRamp(x, y, RAMP.hillNear, 0.3 + (y - near) / 18));
      }
      if (x % 7 === 0) {
        const th = 8 + (x * 3) % 7;
        for (let y = 128 - th; y < 128; y++) buf.set(x, y, RAMP.tree[1 + ((x + y) & 1)]);
        buf.set(x, 128 - th, INK);
      }
    }
  }

  function drawPond() {
    for (let y = 128; y < 196; y++) {
      const depth = (y - 128) / 67;
      for (let x = 0; x < W; x++) {
        const shimmer = Math.sin(x * 0.18 + worldT * 3.2 + y * 0.08) * 0.08;
        buf.set(x, y, buf.pickRamp(x, y, RAMP.water, 0.28 + depth * 0.55 + shimmer));
      }
    }
    for (let i = 0; i < 5; i++) {
      const lx = 28 + i * 46 + Math.sin(worldT * 0.7 + i) * 2;
      const ly = 150 + (i % 2) * 16;
      buf.contactShadow(lx + 2, ly + 4, 11, 3, 0.45);
      buf.shadedEllipse(lx, ly, 10, 4, RAMP.lily, INK);
      buf.set(lx - 2, ly - 1, RAMP.lily[4]);
    }
    for (let y = 196; y < H; y++) {
      for (let x = 0; x < W; x++) buf.set(x, y, buf.pickRamp(x, y, RAMP.bank, 0.25 + (y - 196) / 50));
    }
    for (let i = 0; i < 16; i++) {
      const x = 4 + i * 16;
      const sway = Math.round(Math.sin(worldT * 1.4 + i) * 1.2);
      for (let y = 178; y < 214; y++) {
        const xx = x + sway + ((y >> 2) & 1);
        buf.set(xx, y, RAMP.reed[2]);
        buf.set(xx + 1, y, RAMP.reed[1]);
        if (y === 178) buf.set(xx, y, INK);
      }
    }
  }

  function drawMotes() {
    for (let i = 0; i < 14; i++) {
      const mx = ((i * 47 + 19 + Math.floor(Math.sin(worldT * 1.3 + i) * 6)) % W + W) % W;
      const my = (i * 29 + 20 - Math.floor(worldT * (8 + (i % 3) * 3))) % 120;
      const wy = my < 0 ? my + 120 : my;
      buf.set(mx, wy, i % 2 ? RAMP.sun[4] : RAMP.foam[3]);
    }
  }

  function drawDuck(b) {
    if (b.delay > 0 || b.gone) return;
    const flip = b.vx < 0;
    const frame = (b.flap | 0) & 3;
    const bob = b.falling ? 0 : idleBob(worldT, b.seed, 1.1);
    const x = b.x;
    const y = b.y + bob;
    const cx = x + 18;
    const cy = y + 16 + b.bank * 5;

    if (!b.falling && y < 126) {
      buf.contactShadow(cx, 132, 14, 3, 0.28);
    }

    const wingLift = [7, 2, -6, 1][frame];
    const wingY = cy + wingLift + b.bank * 7;
    const dir = flip ? -1 : 1;
    buf.shadedEllipse(cx - dir * 2, wingY, 12, 4 + (frame === 0 || frame === 2 ? 2 : 0), RAMP.wing, INK);
    buf.shadedEllipse(cx, cy + 2, 12, 8, RAMP.duck, INK);
    buf.shadedEllipse(cx - dir * 3, cy + 5, 7, 4, RAMP.belly, RAMP.belly[0]);
    buf.rect(cx - dir * 14, cy + 1, 5, 3, RAMP.duck[1]);
    buf.set(cx - dir * 15, cy + 2, INK);
    const hx = cx + dir * 11;
    const hy = cy - 7;
    buf.rect(cx + dir * 6, cy - 2, 4, 6, RAMP.duck[2]);
    buf.shadedEllipse(hx, hy, 6, 6, RAMP.duck, INK);
    buf.rect(hx - 1, hy - 9, 3, 5, RAMP.crest[3]);
    buf.set(hx, hy - 10, INK);
    buf.set(hx + dir, hy - 8, RAMP.crest[4]);
    buf.rect(hx + dir * 5, hy + 1, 6, 2, RAMP.beak[3]);
    buf.set(hx + dir * 11, hy + 1, INK);
    buf.set(hx + dir * 2, hy - 1, INK);
    buf.set(hx + dir * 1, hy - 2, RAMP.sun[4]);
    if (b.falling) {
      buf.rect(cx - 5, cy + 10, 3, 5, RAMP.beak[2]);
      buf.rect(cx + 3, cy + 10, 3, 5, RAMP.beak[2]);
    }
  }

  function drawFrog(y, hold, miss) {
    const bob = idleBob(worldT, 2, 1.4);
    const cy = y + bob;
    buf.contactShadow(128, cy + 18, 18, 4, 0.5);
    buf.ellipse(114, cy + 14, 5, 2, INK);
    buf.ellipse(142, cy + 14, 5, 2, INK);
    buf.shadedEllipse(114, cy + 13, 4, 2, RAMP.frog, INK);
    buf.shadedEllipse(142, cy + 13, 4, 2, RAMP.frog, INK);
    buf.shadedEllipse(128, cy + 6, 15, 11, RAMP.frog, INK);
    buf.shadedEllipse(128, cy + 10, 9, 6, RAMP.frogBelly, RAMP.frogBelly[0]);
    buf.shadedEllipse(119, cy - 5, 6, 6, RAMP.frog, INK);
    buf.shadedEllipse(137, cy - 5, 6, 6, RAMP.frog, INK);
    if (miss) {
      buf.rect(116, cy - 6, 6, 2, INK);
      buf.rect(134, cy - 6, 6, 2, INK);
    } else {
      buf.set(119, cy - 5, INK);
      buf.set(137, cy - 5, INK);
      buf.set(118, cy - 6, RAMP.sun[4]);
      buf.set(136, cy - 6, RAMP.sun[4]);
    }
    buf.rect(124, cy + 2, 8, 1, INK);
    if (hold) {
      buf.shadedEllipse(146, cy + 4, 8, 5, RAMP.duck, INK);
      buf.rect(152, cy + 3, 4, 2, RAMP.beak[3]);
    }
  }

  function drawHudPlate() {
    buf.ditherRect(4, 3, 248, 22, RAMP.plate, 0.25, 0.7);
    buf.rect(4, 3, 248, 1, INK);
    buf.rect(4, 24, 248, 1, INK);
    buf.rect(4, 3, 1, 22, INK);
    buf.rect(251, 3, 1, 22, INK);
    buf.rect(5, 4, 246, 1, RAMP.plate[4]);
  }

  function drawCrosshair() {
    const x = aim.x | 0;
    const y = aim.y | 0;
    const ink = INK;
    const hiC = [255, 248, 230];
    const hot = [255, 72, 64];
    buf.rect(x - 10, y - 2, 7, 5, ink);
    buf.rect(x + 4, y - 2, 7, 5, ink);
    buf.rect(x - 2, y - 10, 5, 7, ink);
    buf.rect(x - 2, y + 4, 5, 7, ink);
    buf.rect(x - 9, y - 1, 6, 3, hiC);
    buf.rect(x + 4, y - 1, 6, 3, hiC);
    buf.rect(x - 1, y - 9, 3, 6, hiC);
    buf.rect(x - 1, y + 4, 3, 6, hiC);
    buf.rect(x - 1, y - 1, 3, 3, hot);
    if (muzzle > 0) buf.ditherGlow(x, y, 8, RAMP.sun[4], 0.85);
  }

  function drawHitPop() {
    if (!hitPop) return;
    const p = 1 - hitPop.t / 0.72;
    const r = 18 + easeOutCubic(p) * 28;
    buf.ditherGlow(hitPop.x, hitPop.y, r, RAMP.burst[4], 0.95);
    buf.ditherGlow(hitPop.x, hitPop.y, r * 0.62, RAMP.crest[4], 0.8);
    buf.ditherGlow(hitPop.x, hitPop.y, r * 0.28, RAMP.sun[4], 1);
    for (const f of feathers) {
      buf.rect(f.x, f.y, 3, 2, f.ramp[3]);
      buf.set(f.x, f.y, INK);
    }
  }

  function drawFlash() {
    if (flash <= 0) return;
    const p = Math.min(0.55, flash * 2.2);
    for (let y = 0; y < H; y++) {
      for (let x = 0; x < W; x++) {
        if (buf.bayerHit(x, y, p)) buf.set(x, y, RAMP.sun[4]);
      }
    }
  }

  function modeLabel() {
    if (usingMouse()) return "Mouse mode";
    if (aimMode === "adxl") return "Tilt to aim";
    if (aimMode === "mpu") return "Gyro aim";
    if (aimMode === "joy") return "Stick aim";
    return "Gun aim";
  }

  function syncUi() {
    if (!uiEl) return;
    uiEl.hidden = !started;
    const playing = state !== STATE.TITLE;
    if (hudScore) hudScore.textContent = String(score).padStart(5, "0");
    if (hudRound) hudRound.textContent = "ROUND " + round;
    if (hudShots) {
      hudShots.innerHTML = "";
      for (let i = 0; i < 3; i++) {
        const pip = document.createElement("i");
        if (i >= shots) pip.className = "off";
        hudShots.appendChild(pip);
      }
    }
    if (hudHits) {
      hudHits.innerHTML = "";
      for (let i = 0; i < 10; i++) {
        const pip = document.createElement("i");
        if (i < birdsHit) pip.className = "on";
        hudHits.appendChild(pip);
      }
    }
    const hud = document.getElementById("hud");
    if (hud) hud.style.visibility = playing ? "visible" : "hidden";

    if (titleCard) titleCard.hidden = state !== STATE.TITLE;
    if (titleMode) titleMode.textContent = modeLabel();
    if (titleHi) titleHi.textContent = "HI " + String(hi).padStart(5, "0");

    if (bannerEl) {
      if (state === STATE.ROUND) {
        bannerEl.hidden = false;
        bannerEl.innerHTML = '<span class="big">ROUND ' + round + '</span><span class="small">POP ' + quota + " OF 10</span>";
      } else if (state === STATE.TALLY) {
        bannerEl.hidden = false;
        bannerEl.innerHTML =
          '<span class="big">' +
          (birdsHit >= quota ? "POND CLEARED" : "NOT ENOUGH") +
          '</span><span class="small">' +
          birdsHit +
          " HITS  NEED " +
          quota +
          "</span>";
      } else if (state === STATE.OVER) {
        bannerEl.hidden = false;
        bannerEl.innerHTML =
          '<span class="big">GAME OVER</span><span class="small">SCORE ' +
          String(score).padStart(5, "0") +
          "  ·  PULL TRIGGER TO RETRY</span>";
      } else if (state === STATE.SIDEKICK && sidekickT > 0.35) {
        bannerEl.hidden = false;
        bannerEl.innerHTML = '<span class="big">' + (sidekickHit ? "NICE POP" : "TOO SLOW") + "</span>";
      } else {
        bannerEl.hidden = true;
      }
    }

    if (popupEl) {
      if (popup) {
        popupEl.hidden = false;
        popupEl.textContent = popup.text;
        popupEl.style.left = (popup.x / W) * 100 + "%";
        popupEl.style.top = (popup.y / H) * 100 + "%";
      } else {
        popupEl.hidden = true;
      }
    }

    if (debugEl) {
      debugEl.hidden = !debug;
      debugEl.textContent = modeLabel() + "  ·  " + msgRate + "/s  ·  sens " + sens;
    }
  }

  function draw() {
    drawSky();
    drawPond();
    drawMotes();

    if (state === STATE.TITLE) {
      drawDuck({ x: 24, y: 58 + idleBob(worldT, 1, 3), vx: 1, flap: worldT * 9, delay: 0, gone: false, falling: false, seed: 1, bank: 0.05 });
      drawDuck({ x: 176, y: 74 + idleBob(worldT, 4, 3), vx: -1, flap: worldT * 9 + 1, delay: 0, gone: false, falling: false, seed: 4, bank: -0.04 });
      drawFrog(168, false, false);
    } else {
      for (const b of birds) drawDuck(b);
      drawHitPop();
      if (state === STATE.SIDEKICK) {
        const rise = easeOutCubic(Math.min(1, sidekickT / 0.35));
        drawFrog(214 - rise * 52, sidekickHit, !sidekickHit && sidekickT > 0.35);
      }
      drawHudPlate();
    }

    drawFlash();
    if (wipe > 0) buf.ditherSweep(wipe, INK);
    drawCrosshair();

    if (shake > 0) {
      const ox = Math.round(jitter(worldT * 20, 1, 2));
      const oy = Math.round(jitter(worldT * 20, 3, 2));
      ctx.fillStyle = "#140c18";
      ctx.fillRect(0, 0, W, H);
      ctx.putImageData(buf.img, ox, oy);
    } else {
      buf.blit();
    }
    syncUi();
  }

  let last = performance.now();
  function frame(now) {
    const dt = Math.min(0.033, (now - last) / 1000);
    last = now;
    if (started) update(dt);
    else worldT += dt;
    draw();
    requestAnimationFrame(frame);
  }

  async function beginShow() {
    if (started) return;
    started = true;
    ensureAudio();
    if (startEl) startEl.hidden = true;
    if (fsBtn) fsBtn.hidden = false;
    if (uiEl) uiEl.hidden = false;
    connectWs();
  }

  window.addEventListener("resize", fitCanvas);
  window.addEventListener("mousemove", (ev) => {
    const p = canvasPos(ev);
    mouse.x = p.x;
    mouse.y = p.y;
  });
  canvas.addEventListener("mousedown", (ev) => {
    ev.preventDefault();
    if (!started) return;
    const p = canvasPos(ev);
    mouse.x = p.x;
    mouse.y = p.y;
    if (usingMouse()) fireAt(p.x, p.y);
  });
  window.addEventListener("keydown", (ev) => {
    if (!started && (ev.key === "Enter" || ev.key === " ")) {
      ev.preventDefault();
      beginShow();
      return;
    }
    if (ev.key === "d" || ev.key === "D") debug = !debug;
    if (ev.key === "f" || ev.key === "F") {
      if (!document.fullscreenElement) document.documentElement.requestFullscreen?.();
      else document.exitFullscreen?.();
    }
    if (ev.key === "r" || ev.key === "R") sendGun({ t: "recenter" });
    if (ev.key >= "1" && ev.key <= "5") {
      sens = Number(ev.key);
      sendGun({ t: "sens", v: sens });
    }
    if ((ev.key === "Enter" || ev.key === " ") && started && (state === STATE.TITLE || state === STATE.OVER)) {
      beginRun();
    }
  });
  if (startBtn) startBtn.addEventListener("click", beginShow);
  if (fsBtn) {
    fsBtn.addEventListener("click", () => {
      if (!document.fullscreenElement) document.documentElement.requestFullscreen?.();
      else document.exitFullscreen?.();
    });
  }

  fitCanvas();
  requestAnimationFrame(frame);
})();
