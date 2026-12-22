(() => {
  const GAME_NAME = "Pond Pop";
  const W = 256;
  const H = 240;

  const canvas = document.getElementById("game");
  const ctx = canvas.getContext("2d", { alpha: false });
  ctx.imageSmoothingEnabled = false;

  const startEl = document.getElementById("start");
  const startBtn = document.getElementById("start-btn");
  const startKicker = document.getElementById("start-kicker");
  const fsBtn = document.getElementById("fs-btn");
  if (startKicker) startKicker.textContent = GAME_NAME;
  document.title = GAME_NAME;

  const PAL = {
    ink: "#140c18",
    night: "#1c1430",
    dusk: "#3a2458",
    rose: "#a84868",
    peach: "#e09058",
    gold: "#f0c070",
    cream: "#f4e4c4",
    pond: "#1a4a52",
    pond2: "#2a6a68",
    foam: "#7ec8b0",
    reed: "#243828",
    reed2: "#3a5840",
    teal: "#2ec4b0",
    tealD: "#1a7a70",
    belly: "#f0d8a8",
    coral: "#e85d4c",
    amber: "#f0a030",
    frog: "#6bcb4a",
    frogD: "#2d6a32",
    frogB: "#d4e89a",
    white: "#fff8ee",
    hud: "#f4e4c4",
    miss: "#e07070",
  };

  // 5x7 caps, digits, and a few marks. Original bitmap, not a traced face.
  const FONT = {
    " ": ["00000", "00000", "00000", "00000", "00000", "00000", "00000"],
    A: ["01110", "10001", "10001", "11111", "10001", "10001", "10001"],
    B: ["11110", "10001", "10001", "11110", "10001", "10001", "11110"],
    C: ["01110", "10001", "10000", "10000", "10000", "10001", "01110"],
    D: ["11110", "10001", "10001", "10001", "10001", "10001", "11110"],
    E: ["11111", "10000", "10000", "11110", "10000", "10000", "11111"],
    F: ["11111", "10000", "10000", "11110", "10000", "10000", "10000"],
    G: ["01110", "10001", "10000", "10111", "10001", "10001", "01110"],
    H: ["10001", "10001", "10001", "11111", "10001", "10001", "10001"],
    I: ["11111", "00100", "00100", "00100", "00100", "00100", "11111"],
    J: ["00111", "00010", "00010", "00010", "00010", "10010", "01100"],
    K: ["10001", "10010", "10100", "11000", "10100", "10010", "10001"],
    L: ["10000", "10000", "10000", "10000", "10000", "10000", "11111"],
    M: ["10001", "11011", "10101", "10101", "10001", "10001", "10001"],
    N: ["10001", "11001", "10101", "10011", "10001", "10001", "10001"],
    O: ["01110", "10001", "10001", "10001", "10001", "10001", "01110"],
    P: ["11110", "10001", "10001", "11110", "10000", "10000", "10000"],
    Q: ["01110", "10001", "10001", "10001", "10101", "10010", "01101"],
    R: ["11110", "10001", "10001", "11110", "10100", "10010", "10001"],
    S: ["01111", "10000", "10000", "01110", "00001", "00001", "11110"],
    T: ["11111", "00100", "00100", "00100", "00100", "00100", "00100"],
    U: ["10001", "10001", "10001", "10001", "10001", "10001", "01110"],
    V: ["10001", "10001", "10001", "10001", "10001", "01010", "00100"],
    W: ["10001", "10001", "10001", "10101", "10101", "10101", "01010"],
    X: ["10001", "10001", "01010", "00100", "01010", "10001", "10001"],
    Y: ["10001", "10001", "01010", "00100", "00100", "00100", "00100"],
    Z: ["11111", "00001", "00010", "00100", "01000", "10000", "11111"],
    0: ["01110", "10001", "10011", "10101", "11001", "10001", "01110"],
    1: ["00100", "01100", "00100", "00100", "00100", "00100", "01110"],
    2: ["01110", "10001", "00001", "00010", "00100", "01000", "11111"],
    3: ["11110", "00001", "00001", "01110", "00001", "00001", "11110"],
    4: ["00010", "00110", "01010", "10010", "11111", "00010", "00010"],
    5: ["11111", "10000", "11110", "00001", "00001", "10001", "01110"],
    6: ["01110", "10000", "10000", "11110", "10001", "10001", "01110"],
    7: ["11111", "00001", "00010", "00100", "01000", "01000", "01000"],
    8: ["01110", "10001", "10001", "01110", "10001", "10001", "01110"],
    9: ["01110", "10001", "10001", "01111", "00001", "00001", "01110"],
    "-": ["00000", "00000", "00000", "11111", "00000", "00000", "00000"],
    ".": ["00000", "00000", "00000", "00000", "00000", "01100", "01100"],
    "!": ["00100", "00100", "00100", "00100", "00100", "00000", "00100"],
    ":": ["00000", "01100", "01100", "00000", "01100", "01100", "00000"],
    "/": ["00001", "00010", "00010", "00100", "01000", "01000", "10000"],
  };

  const BIRD = {
    ".": null,
    k: PAL.ink,
    t: PAL.teal,
    d: PAL.tealD,
    b: PAL.belly,
    c: PAL.coral,
    a: PAL.amber,
    w: PAL.white,
    e: PAL.ink,
  };
  const FROG = {
    ".": null,
    k: PAL.ink,
    g: PAL.frog,
    d: PAL.frogD,
    b: PAL.frogB,
    w: PAL.white,
    p: PAL.ink,
  };

  const SPR_BIRD_A = [
    "....................",
    ".........cc.........",
    "........cttc........",
    ".......cttttc.......",
    "......cttttttk......",
    ".....cttttttttk.....",
    "....ctttwtttttaak...",
    "...cttttttttttaak...",
    "..cttttbbbbbbttk....",
    "...cttbbbbbbbbk.....",
    "....kkbbbbbbkk......",
    "......kk..kk........",
    "....................",
    "....................",
  ];
  const SPR_BIRD_B = [
    "....................",
    ".........cc.........",
    "........cttc........",
    "..dd...cttttc.......",
    ".dddd.cttttttk......",
    "..dddcttttttttk.....",
    "...dcttwtttttaak....",
    "...cttttttttttaak...",
    "..cttttbbbbbbttk....",
    "...cttbbbbbbbbk.....",
    "....kkbbbbbbkk......",
    "......kk..kk........",
    "....................",
    "....................",
  ];
  const SPR_BIRD_FALL = [
    "....................",
    ".....k......k.......",
    "....ktk....ktk......",
    "...ktttk..ktttk.....",
    "..ktttbbbbbbtttk....",
    ".kttbbwwwwbbbbttk...",
    "..ktttbbbbbbtttk....",
    "...kkttttttttkk.....",
    ".....kcaaaack.......",
    "......kk..kk........",
    "....................",
    "....................",
    "....................",
    "....................",
  ];
  const SPR_FROG = [
    "....................",
    "....ggg....ggg......",
    "...gwwwg..gwwwg.....",
    "..gwppwwggwwppwg....",
    "..gwwwwwwwwwwwwg....",
    "...ggddddddddgg.....",
    "..ggbbbbbbbbbbgg....",
    ".ggbbbbbbbbbbbbgg...",
    ".ggddddddddddddgg...",
    "..ggg........ggg....",
    ".ggg..........ggg...",
    "....................",
  ];
  const SPR_FROG_HOLD = [
    "....................",
    "....ggg....ggg......",
    "...gwwwg..gwwwg.....",
    "..gwppwwggwwppwg....",
    "..gwwwwwwwwwwwwg....",
    "...ggddddddddgg.....",
    "..ggbbbbbbbbbbgg.tt.",
    ".ggbbbbbbbbbbbbggttt",
    ".ggddddddddddddggta.",
    "..ggg........ggg....",
    ".ggg..........ggg...",
    "....................",
  ];
  const SPR_FROG_MISS = [
    "....................",
    "....ggg....ggg......",
    "...gdddg..gdddg.....",
    "..gddddggggddddg....",
    "..gwwwwwwwwwwwwg....",
    "...ggddddddddgg.....",
    "..ggbbbbbbbbbbgg....",
    ".ggbbbbbbbbbbbbgg...",
    ".ggddddddddddddgg...",
    "..ggg........ggg....",
    ".ggg..........ggg...",
    "....................",
  ];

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
  let latencyMs = 0;

  const mouse = { x: 128, y: 120, down: false };
  const aim = { x: 128, y: 120 };
  let flash = 0;
  let muzzle = 0;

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
  let waveMiss = false;
  let birds = [];
  let feathers = [];
  let sidekickT = 0;
  let sidekickHit = false;
  let flyTime = 0;
  let titleBob = 0;

  function textWidth(str, s) {
    return str.length * 6 * s - s;
  }

  function drawText(str, x, y, color, s) {
    const size = s || 1;
    ctx.fillStyle = color;
    const up = String(str).toUpperCase();
    for (let i = 0; i < up.length; i++) {
      const g = FONT[up[i]] || FONT["-"];
      for (let row = 0; row < 7; row++) {
        for (let col = 0; col < 5; col++) {
          if (g[row][col] === "1") {
            ctx.fillRect(x + (i * 6 + col) * size, y + row * size, size, size);
          }
        }
      }
    }
  }

  function drawTextCenter(str, y, color, s) {
    const size = s || 1;
    drawText(str, ((W - textWidth(String(str).toUpperCase(), size)) / 2) | 0, y, color, size);
  }

  function blit(rows, pal, x, y, flip, scale) {
    const h = rows.length;
    const w = rows[0].length;
    const s = scale || 1;
    for (let row = 0; row < h; row++) {
      for (let col = 0; col < w; col++) {
        const ch = rows[row][flip ? w - 1 - col : col];
        const c = pal[ch];
        if (!c) continue;
        ctx.fillStyle = c;
        ctx.fillRect((x + col * s) | 0, (y + row * s) | 0, s, s);
      }
    }
  }

  function fitCanvas() {
    const sx = Math.max(1, Math.floor(window.innerWidth / W));
    const sy = Math.max(1, Math.floor(window.innerHeight / H));
    scale = Math.max(1, Math.min(sx, sy));
    canvas.style.width = W * scale + "px";
    canvas.style.height = H * scale + "px";
  }

  function canvasPos(ev) {
    const r = canvas.getBoundingClientRect();
    const x = ((ev.clientX - r.left) / r.width) * W;
    const y = ((ev.clientY - r.top) / r.height) * H;
    return {
      x: Math.max(0, Math.min(W - 1, x)),
      y: Math.max(0, Math.min(H - 1, y)),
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
    f.Q.value = 0.8;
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
    ws.addEventListener("open", () => {
      gunLive = false;
    });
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
        latencyMs = 0;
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

  function spawnWave() {
    birds = [];
    feathers = [];
    shots = 3;
    waveHits = 0;
    waveMiss = false;
    flyTime = 0;
    const want = round >= 4 && Math.random() < 0.55 ? 2 : 1;
    const n = Math.max(1, Math.min(want, birdsLeft));
    for (let i = 0; i < n; i++) {
      const fromLeft = Math.random() < 0.5;
      birds.push({
        x: fromLeft ? -18 : W + 4,
        y: 70 + Math.random() * 70,
        vx: (fromLeft ? 1 : -1) * (38 + round * 6 + Math.random() * 16),
        vy: (Math.random() - 0.5) * 18,
        phase: Math.random() * Math.PI * 2,
        flap: 0,
        alive: true,
        falling: false,
        gone: false,
        hit: false,
        w: 20,
        h: 14,
      });
    }
  }

  function beginRun() {
    round = 1;
    score = 0;
    birdsHit = 0;
    enterRound();
    sfxStart();
  }

  function enterRound() {
    state = STATE.ROUND;
    stateT = 0;
    birdsLeft = 10;
    birdsHit = 0;
    quota = Math.min(9, 6 + Math.floor((round - 1) / 2));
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
  }

  function enterOver() {
    state = STATE.OVER;
    stateT = 0;
    if (score > hi) {
      hi = score;
      localStorage.setItem("pondpop_hi", String(hi));
    }
    sfxOver();
  }

  function fireAt(x, y) {
    if (!started) return;
    muzzle = 1;
    flash = 0.18;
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
      if (!b.alive || b.falling || b.gone) continue;
      const cx = b.x + 10;
      const cy = b.y + 7;
      const dx = x - cx;
      const dy = y - cy;
      const d = Math.hypot(dx, dy);
      if (d < 16 && d < bestD) {
        best = b;
        bestD = d;
      }
    }
    if (best) {
      best.alive = false;
      best.falling = true;
      best.hit = true;
      best.vy = 20;
      waveHits++;
      birdsHit++;
      score += 100 + shots * 20;
      sfxHit();
      for (let i = 0; i < 10; i++) {
        feathers.push({
          x: best.x + 10,
          y: best.y + 7,
          vx: (Math.random() - 0.5) * 60,
          vy: -20 - Math.random() * 40,
          life: 0.6 + Math.random() * 0.4,
          c: Math.random() < 0.5 ? PAL.teal : PAL.coral,
        });
      }
    }
    const live = birds.some((b) => b.alive && !b.gone);
    if (!live || shots <= 0) {
      // resolve after a short beat so the tumble can start
    }
  }

  function waveDone() {
    return birds.every((b) => b.gone || (!b.alive && !b.falling && b.y > H + 8) || b.gone);
  }

  function update(dt) {
    titleBob += dt;
    if (flash > 0) flash -= dt;
    if (muzzle > 0) muzzle -= dt * 4;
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
        b.flap += dt * 10;
        if (b.falling) {
          b.vy += 90 * dt;
          b.y += b.vy * dt;
          b.x += b.vx * 0.2 * dt;
          if (b.y > H - 36) {
            b.falling = false;
            b.gone = true;
          }
        } else if (b.alive) {
          b.phase += dt * 3;
          b.x += b.vx * dt;
          b.y += Math.sin(b.phase) * 22 * dt + b.vy * dt;
          if (b.y < 24) b.y = 24;
          if (b.y > 108) b.y = 108;
          if (b.x < -24 || b.x > W + 24 || flyTime > 6.5) {
            b.alive = false;
            b.gone = true;
            waveMiss = true;
          }
        }
      }
      for (let i = feathers.length - 1; i >= 0; i--) {
        const f = feathers[i];
        f.life -= dt;
        f.vy += 50 * dt;
        f.x += f.vx * dt;
        f.y += f.vy * dt;
        if (f.life <= 0) feathers.splice(i, 1);
      }
      const still = birds.some((b) => (b.alive && !b.gone) || b.falling);
      if (!still) {
        birdsLeft -= birds.length;
        const hit = waveHits > 0;
        if (!hit) sfxMiss();
        enterSidekick(hit);
      }
    }

    if (state === STATE.SIDEKICK) {
      sidekickT += dt;
      if (sidekickT > 1.8) {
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
    ctx.fillStyle = PAL.ink;
    ctx.fillRect(0, 0, W, H);
    const bands = [
      [0, 28, PAL.night],
      [28, 22, PAL.dusk],
      [50, 20, "#5a3068"],
      [70, 18, PAL.rose],
      [88, 16, PAL.peach],
      [104, 22, PAL.gold],
    ];
    for (const [y, h, c] of bands) {
      ctx.fillStyle = c;
      ctx.fillRect(0, y, W, h);
    }
    ctx.fillStyle = PAL.gold;
    ctx.fillRect(190, 86, 16, 16);
    ctx.fillRect(186, 90, 24, 8);
    ctx.fillRect(194, 82, 8, 24);
    ctx.fillStyle = PAL.peach;
    ctx.fillRect(188, 88, 20, 12);
    ctx.fillStyle = PAL.dusk;
    ctx.fillRect(0, 112, 256, 14);
    ctx.fillRect(18, 106, 36, 20);
    ctx.fillRect(70, 102, 48, 24);
    ctx.fillRect(140, 108, 40, 18);
    ctx.fillRect(200, 104, 56, 22);
  }

  function drawPond() {
    ctx.fillStyle = PAL.pond;
    ctx.fillRect(0, 126, W, 70);
    ctx.fillStyle = PAL.pond2;
    for (let y = 130; y < 190; y += 6) {
      for (let x = (y * 3) % 10; x < W; x += 14) {
        ctx.fillRect(x, y, 6, 1);
      }
    }
    ctx.fillStyle = PAL.foam;
    ctx.fillRect(30, 148, 10, 2);
    ctx.fillRect(170, 160, 14, 2);
    ctx.fillStyle = "#1e3a28";
    ctx.fillRect(0, 188, W, 52);
    ctx.fillStyle = PAL.reed;
    for (let i = 0; i < 18; i++) {
      const x = 6 + i * 14;
      ctx.fillRect(x, 176, 2, 28);
      ctx.fillRect(x + 3, 182, 2, 22);
    }
    ctx.fillStyle = PAL.reed2;
    ctx.fillRect(0, 210, W, 30);
  }

  function drawHud() {
    ctx.fillStyle = "rgba(20,12,24,0.72)";
    ctx.fillRect(0, 0, W, 18);
    drawText("SC " + String(score).padStart(5, "0"), 4, 5, PAL.hud, 1);
    drawText("R" + round, 118, 5, PAL.gold, 1);
    for (let i = 0; i < 3; i++) {
      ctx.fillStyle = i < shots ? PAL.coral : PAL.dusk;
      ctx.fillRect(168 + i * 8, 6, 5, 5);
    }
    for (let i = 0; i < 10; i++) {
      ctx.fillStyle = i < birdsHit ? PAL.teal : PAL.dusk;
      ctx.fillRect(200 + (i % 10) * 5, 12, 3, 3);
    }
  }

  function drawCrosshair() {
    const x = aim.x | 0;
    const y = aim.y | 0;
    ctx.fillStyle = PAL.ink;
    ctx.fillRect(x - 7, y - 1, 5, 3);
    ctx.fillRect(x + 3, y - 1, 5, 3);
    ctx.fillRect(x - 1, y - 7, 3, 5);
    ctx.fillRect(x - 1, y + 3, 3, 5);
    ctx.fillStyle = PAL.cream;
    ctx.fillRect(x - 6, y, 4, 1);
    ctx.fillRect(x + 3, y, 4, 1);
    ctx.fillRect(x, y - 6, 1, 4);
    ctx.fillRect(x, y + 3, 1, 4);
    ctx.fillStyle = PAL.coral;
    ctx.fillRect(x, y, 1, 1);
    if (muzzle > 0) {
      ctx.fillStyle = PAL.gold;
      ctx.fillRect(x - 2, y - 2, 5, 5);
    }
  }

  function drawBirds() {
    for (const b of birds) {
      if (b.gone) continue;
      const flip = b.vx < 0;
      if (b.falling) blit(SPR_BIRD_FALL, BIRD, b.x, b.y, flip);
      else blit(((b.flap | 0) & 1) ? SPR_BIRD_A : SPR_BIRD_B, BIRD, b.x, b.y, flip, 1);
    }
    for (const f of feathers) {
      ctx.fillStyle = f.c;
      ctx.fillRect(f.x | 0, f.y | 0, 2, 1);
    }
  }

  function drawSidekick() {
    const rise = Math.min(1, sidekickT / 0.35);
    const y = 214 - rise * 48;
    const spr = sidekickHit ? SPR_FROG_HOLD : sidekickT > 0.4 ? SPR_FROG_MISS : SPR_FROG;
    blit(spr, FROG, 106, y, false, 2);
    if (sidekickT > 0.4) {
      drawTextCenter(sidekickHit ? "NICE POP" : "TOO SLOW", 148, sidekickHit ? PAL.cream : PAL.miss, 1);
    }
  }

  function modeLabel() {
    if (usingMouse()) return "MOUSE MODE";
    if (aimMode === "adxl") return "TILT TO AIM";
    if (aimMode === "mpu") return "GYRO AIM";
    if (aimMode === "joy") return "STICK AIM";
    return "GUN AIM";
  }

  function drawTitle() {
    drawSky();
    drawPond();
    blit(SPR_BIRD_A, BIRD, 28, 62 + Math.sin(titleBob * 2) * 4, false, 2);
    blit(SPR_BIRD_B, BIRD, 188, 78 + Math.cos(titleBob * 2.2) * 4, true, 2);
    blit(SPR_FROG, FROG, 108, 154, false, 2);
    drawTextCenter(GAME_NAME.toUpperCase(), 28, PAL.cream, 2);
    drawTextCenter("A POND AT DUSK", 50, PAL.gold, 1);
    drawTextCenter("PULL TRIGGER TO START", 200, PAL.cream, 1);
    drawTextCenter(modeLabel(), 214, PAL.peach, 1);
    drawTextCenter("HI " + String(hi).padStart(5, "0"), 226, PAL.foam, 1);
  }

  function draw() {
    if (state === STATE.TITLE) {
      drawTitle();
    } else {
      drawSky();
      drawPond();
      drawBirds();
      if (state === STATE.SIDEKICK) drawSidekick();
      drawHud();
      if (state === STATE.ROUND) {
        ctx.fillStyle = "rgba(20,12,24,0.55)";
        ctx.fillRect(40, 90, 176, 48);
        drawTextCenter("ROUND " + round, 100, PAL.gold, 2);
        drawTextCenter("POP " + quota + " OF 10", 122, PAL.cream, 1);
      }
      if (state === STATE.TALLY) {
        ctx.fillStyle = "rgba(20,12,24,0.6)";
        ctx.fillRect(36, 86, 184, 56);
        drawTextCenter("ROUND " + round, 96, PAL.gold, 1);
        drawTextCenter(birdsHit + " HITS  NEED " + quota, 112, PAL.cream, 1);
        drawTextCenter(birdsHit >= quota ? "POND CLEARED" : "NOT ENOUGH", 128, birdsHit >= quota ? PAL.teal : PAL.miss, 1);
      }
      if (state === STATE.OVER) {
        ctx.fillStyle = "rgba(20,12,24,0.7)";
        ctx.fillRect(28, 78, 200, 80);
        drawTextCenter("GAME OVER", 90, PAL.coral, 2);
        drawTextCenter("SCORE " + String(score).padStart(5, "0"), 116, PAL.cream, 1);
        drawTextCenter("PULL TRIGGER TO RETRY", 136, PAL.gold, 1);
      }
    }

    if (flash > 0) {
      ctx.fillStyle = "rgba(255,240,200," + Math.min(0.35, flash) + ")";
      ctx.fillRect(0, 0, W, H);
    }
    drawCrosshair();

    if (debug) {
      ctx.fillStyle = "rgba(20,12,24,0.7)";
      ctx.fillRect(2, 20, 120, 36);
      drawText(modeLabel(), 4, 22, PAL.foam, 1);
      drawText("MSG " + msgRate + "/S", 4, 32, PAL.cream, 1);
      drawText("SENS " + sens, 4, 42, PAL.gold, 1);
    }
  }

  let last = performance.now();
  function frame(now) {
    const dt = Math.min(0.033, (now - last) / 1000);
    last = now;
    if (started) update(dt);
    else titleBob += dt;
    draw();
    requestAnimationFrame(frame);
  }

  async function beginShow() {
    if (started) return;
    started = true;
    ensureAudio();
    if (startEl) startEl.hidden = true;
    if (fsBtn) fsBtn.hidden = false;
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
