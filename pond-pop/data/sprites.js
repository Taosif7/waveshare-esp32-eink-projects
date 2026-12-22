/* Hand-authored Pond Pop character maps. One letter per pixel. Original drawings. */
(function (root) {
  const DUCK_W = 32;
  const DUCK_H = 24;
  const FROG_W = 32;
  const FROG_H = 28;

  // Shared role letters:
  // . empty  o outline  h head  H head light  n neck ring
  // c chest  C chest light  b body  B body light  w wing  W wing light
  // k beak  e eye  E eye highlight  t tail  x hit eye
  const FLY_UP = [
    "................................",
    "................................",
    "..............oooo..............",
    ".............oWWWWo.............",
    "............oWWWWWWo............",
    "...........oWWwwwwWWo...........",
    "..........oWWwwwwwwWWo..........",
    ".........oWWwwwwwwwwWWo.........",
    "........oWWwwwwwwwwwwWo.........",
    ".......oowwwwwwwwwwwwoo.........",
    "......ohhhhooooooooo............",
    ".....ohHhhho....................",
    "....ohHhehho.kk.................",
    "....ohhhhhnno.kk................",
    "...ohhhhhnnncco.................",
    "...ohhhhhnccCCco................",
    "....ohhhnnccCCCbbo..............",
    ".....oonnccCCCbbbbo.............",
    ".......occcCbbbbbbbo............",
    "........obbbbbbbbbbo............",
    ".........obbbbbbbtto............",
    "..........oobbbbtto.............",
    "............oooooo..............",
    "................................",
  ];

  const FLY_MID = [
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "..............oooo..............",
    ".............oWWWWo.............",
    "............oWWwwWWo............",
    "...........oWWwwwwWWo...........",
    "..........oWWwwwwwwWWo..........",
    "......ooooWWwwwwwwwwWo..........",
    ".....ohhhhoWwwwwwwwwwo..........",
    "....ohHhhhhoowwwwwwwo...........",
    "....ohHhehho..oooooo............",
    "...ohhhhhhnno.kk................",
    "...ohhhhhnccco.kk...............",
    "....ohhhnnccCCco................",
    ".....oonnccCCCbbo...............",
    ".......occcCbbbbbo..............",
    "........obbbbbbbbbo.............",
    ".........obbbbbbbtto............",
    "..........oobbbbtto.............",
    "............oooooo..............",
    "................................",
  ];

  const FLY_DOWN = [
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "......oooo......................",
    ".....ohhhho.....................",
    "....ohHhhhho....................",
    "....ohHhehho.kk.................",
    "...ohhhhhhnno.kk................",
    "...ohhhhhnccco..................",
    "....ohhhnnccCCco................",
    ".....oonnccCCCbbbo..............",
    ".......occcCbbbbbbbo............",
    "........obbbbbbbbbbbo...........",
    "........oobbbbbbbbbtto..........",
    ".......oWWobbbbbbbtto...........",
    "......oWWWwobbbbtto.............",
    ".....oWWwwwwwooooo..............",
    "....oWWwwwwwwWo.................",
    ".....oWwwwwwWo..................",
    "......oowwwwoo..................",
    "........oooo....................",
  ];

  const HIT = [
    "................................",
    "..........oo........oo..........",
    ".........ohho......ohho.........",
    "........ohHhhoooooohHhho........",
    ".......ohHhhhhhhhhhhhHho........",
    ".......ohhhxhhhhhhhhxhho........",
    ".......ohhhhxhhhhhhxhhho........",
    "........ohhhhhkkkkhhhho.........",
    "........ohhhhkkkkkkhhho.........",
    ".........ohhhnnnnnnhho..........",
    "..........oonnnnnnnno...........",
    ".....oooo.occcccccco.oooo.......",
    "....oWWWWocccCCCcccoWWWWo.......",
    "...oWWwwWocCCCCCCCcoWwwWWo......",
    "..oWWwwwwoCCCCCCCCCCowwwWWo.....",
    "..oWwwwwwoCCCCCCCCCCowwwwWo.....",
    "...oWwwwo.oCCCCCCCo.owwwWo......",
    "....oooo..obbbbbbbo..oooo.......",
    "..........obbbbbbbo.............",
    "..........obbbbbbbo.............",
    "...........obbbbbo..............",
    "...........okko.okko............",
    "............oo...oo.............",
    "................................",
  ];

  const FALL = [
    "................................",
    "............oooo................",
    "...........otto.................",
    "..........otttto................",
    "..........obbbbo................",
    ".........obbbbbbo...............",
    ".........obbbbbbo...............",
    "........obbbbbbbbo..............",
    "........obBbbbbbbo..............",
    ".......obBBbbbbbbbo.............",
    ".......obbbbbbbbbbo.............",
    "......ocbbbbbbbbbcco............",
    "......ocCbbbbbbbbCco............",
    ".....occCCbbbbbbCCcco...........",
    ".....occcnnnnnnnnccco...........",
    "......oonnnnnnnnnnoo............",
    ".......ohhhhhhhhhho.............",
    ".......ohHhhhhhhHho.............",
    ".......ohhhxxxxhhho.............",
    "........ohhxhhxhho..............",
    "........ohhhkkhhho..............",
    ".........ohkkkkho...............",
    "..........ookkoo................",
    "............oo..................",
  ];

  // Frog letters:
  // . empty o outline g body G body light y belly Y belly light
  // w eye white p pupil E highlight m mouth a arm
  const FROG_IDLE = [
    "................................",
    "................................",
    "......oooo..........oooo........",
    ".....owwwwo........owwwwo.......",
    "....owwEwwwo......owwEwwwo......",
    "....owwpwwwo......owwpwwwo......",
    "....owwwwwwoooooooowwwwwwo......",
    ".....owwwwwggggggggwwwwwo.......",
    "......ooooGGggggggGGoooo........",
    ".....ogGGGGGGGGGGGGGGGGo........",
    "....ogGGggggggggggggGGGgo.......",
    "....ogGggYYYYYYYYYYYYgggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    "....ogggYYYYYYmmYYYYYYggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    ".....oggYYYYYYYYYYYYYggo........",
    ".....oogYYYYYYYYYYYYgoo.........",
    "....oaaoYYYYYYYYYYYYoao.........",
    "...oaGgaoYYYYYYYYYYoagGao.......",
    "...oaGga.oooooooooo.agGao.......",
    "....oaa..............aao........",
    ".....oo..............oo.........",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
  ];

  const FROG_BLINK = [
    "................................",
    "................................",
    "......oooo..........oooo........",
    ".....oggggo........oggggo.......",
    "....ogGGGgggo......ogGGGgggo....",
    "....oggoooggo......oggoooggo....",
    "....oggggggoooooooogggggggo.....",
    ".....oggggggggggggggggggo.......",
    "......ooooGGggggggGGoooo........",
    ".....ogGGGGGGGGGGGGGGGGo........",
    "....ogGGggggggggggggGGGgo.......",
    "....ogGggYYYYYYYYYYYYgggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    "....ogggYYYYYYmmYYYYYYggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    ".....oggYYYYYYYYYYYYYggo........",
    ".....oogYYYYYYYYYYYYgoo.........",
    "....oaaoYYYYYYYYYYYYoao.........",
    "...oaGgaoYYYYYYYYYYoagGao.......",
    "...oaGga.oooooooooo.agGao.......",
    "....oaa..............aao........",
    ".....oo..............oo.........",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
  ];

  const FROG_CHEER = [
    "................................",
    "...oo......................oo...",
    "..oaao....................oaao..",
    "..oaGao..................oaGao..",
    "...oaao..................oaao...",
    "....oo....................oo....",
    "......oooo..........oooo........",
    ".....owwwwo........owwwwo.......",
    "....owwEwwwo......owwEwwwo......",
    "....owwpwwwo......owwpwwwo......",
    "....owwwwwwoooooooowwwwwwo......",
    ".....owwwwwggggggggwwwwwo.......",
    "......ooooGGggggggGGoooo........",
    ".....ogGGGGGGGGGGGGGGGGo........",
    "....ogGGggggggggggggGGGgo.......",
    "....ogGggYYYYYYYYYYYYgggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    ".....oggYYYYYYYYYYYYYggo........",
    ".....oogYYYYYYYYYYYYgoo.........",
    "......oYYYYYYYYYYYYYYo..........",
    ".......oooooooooooooo...........",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
  ];

  const FROG_LAUGH = [
    "................................",
    "................................",
    "......oooo..........oooo........",
    ".....owwwwo........owwwwo.......",
    "....owwEwwwo......owwEwwwo......",
    "....owwpwwwo......owwpwwwo......",
    "....owwwwwwoooooooowwwwwwo......",
    ".....owwwwwggggggggwwwwwo.......",
    "......ooooGGggggggGGoooo........",
    ".....ogGGGGGGGGGGGGGGGGo........",
    "....ogGGggggggggggggGGGgo.......",
    "....ogGggYYYYYYYYYYYYgggo.......",
    "....ogggYYYYYYYYYYYYYYggo.......",
    "....ogggYYYYYmmmmYYYYggo........",
    "....ogggYYYYmYYmmYYYYggo........",
    ".....oggYYYYmmmmYYYYggo.........",
    ".....oogYYYYYYYYYYYYgoo.........",
    "....oaaoYYYYYYYYYYYYoao.........",
    "...oaGgaYYYYYYYYYYYYoaao........",
    "...oaGga.oooooooooo.oaGao.......",
    "....oaa..............agao.......",
    ".....oo...............oo........",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
    "................................",
  ];

  function pal(map) {
    return map;
  }

  const VARIANTS = [
    pal({
      o: [18, 42, 28],
      h: [28, 122, 62],
      H: [72, 176, 96],
      n: [244, 240, 228],
      c: [138, 74, 40],
      C: [184, 112, 62],
      b: [122, 130, 138],
      B: [176, 184, 192],
      w: [92, 100, 110],
      W: [156, 166, 176],
      k: [224, 160, 48],
      e: [24, 16, 28],
      E: [255, 248, 232],
      t: [86, 92, 100],
      x: [24, 16, 28],
    }),
    pal({
      o: [22, 32, 64],
      h: [42, 90, 170],
      H: [92, 148, 214],
      n: [232, 236, 244],
      c: [160, 72, 56],
      C: [206, 112, 84],
      b: [106, 132, 168],
      B: [164, 188, 214],
      w: [74, 104, 148],
      W: [132, 164, 198],
      k: [232, 176, 64],
      e: [20, 16, 32],
      E: [255, 248, 232],
      t: [70, 92, 124],
      x: [20, 16, 32],
    }),
    pal({
      o: [48, 24, 20],
      h: [160, 56, 40],
      H: [206, 104, 72],
      n: [244, 228, 196],
      c: [106, 48, 32],
      C: [154, 78, 48],
      b: [168, 112, 64],
      B: [214, 164, 104],
      w: [132, 80, 44],
      W: [188, 128, 76],
      k: [232, 168, 56],
      e: [28, 16, 16],
      E: [255, 248, 232],
      t: [112, 64, 36],
      x: [28, 16, 16],
    }),
  ];

  const FROG_PAL = {
    o: [22, 56, 28],
    g: [62, 148, 58],
    G: [118, 196, 86],
    y: [196, 214, 120],
    Y: [226, 232, 164],
    w: [244, 246, 232],
    p: [24, 28, 22],
    E: [255, 252, 240],
    m: [48, 72, 36],
    a: [52, 128, 50],
  };

  function assertMap(name, rows, w, h) {
    if (rows.length !== h) throw new Error(name + " height " + rows.length);
    for (let i = 0; i < rows.length; i++) {
      if (rows[i].length !== w) throw new Error(name + " row " + i + " width " + rows[i].length);
    }
  }

  assertMap("FLY_UP", FLY_UP, DUCK_W, DUCK_H);
  assertMap("FLY_MID", FLY_MID, DUCK_W, DUCK_H);
  assertMap("FLY_DOWN", FLY_DOWN, DUCK_W, DUCK_H);
  assertMap("HIT", HIT, DUCK_W, DUCK_H);
  assertMap("FALL", FALL, DUCK_W, DUCK_H);
  assertMap("FROG_IDLE", FROG_IDLE, FROG_W, FROG_H);
  assertMap("FROG_BLINK", FROG_BLINK, FROG_W, FROG_H);
  assertMap("FROG_CHEER", FROG_CHEER, FROG_W, FROG_H);
  assertMap("FROG_LAUGH", FROG_LAUGH, FROG_W, FROG_H);

  root.PondSprites = {
    DUCK_W,
    DUCK_H,
    FROG_W,
    FROG_H,
    fly: [FLY_UP, FLY_MID, FLY_DOWN, FLY_MID],
    hit: HIT,
    fall: FALL,
    frog: {
      idle: FROG_IDLE,
      blink: FROG_BLINK,
      cheer: FROG_CHEER,
      laugh: FROG_LAUGH,
    },
    variants: VARIANTS,
    frogPal: FROG_PAL,
  };
})(window);
