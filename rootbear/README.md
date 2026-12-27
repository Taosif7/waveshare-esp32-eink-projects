# Root Bear

A Playdate **Root Bear** port for the **ESP32-C3 Super Mini** and the **GMT130 240×240 ST7789** TFT.

The game draws a native 240×240 1-bit scene: HUD digits on top, the pour in the middle, and a status line on the counter. Classic mode is a 60-second tip chase: pull the joystick to open the tap, fill to the dotted line, and account for foam settling. Perfect, close, weak, and overflow pours use the square glasses, bear reactions, scoring, and intro/order deck.

## Controls

| Input | Action |
|-------|--------|
| Joystick pull | In a round: pull the stick to open the tap and keep pouring. Release back to center to close the tap and serve. How far you pull is the tap opening (`openPercent`), same role as the original crank. Faster flow and more froth come from a harder pull. |
| Joystick click (SW) | Menu: click to start, hold for scores. After a round: click to play again, hold for the menu. |
| BOOT (GPIO9) | Same as joystick click. Use this if the stick click is missing. Leave the stick centered while the board boots so the axes can calibrate. |

Pull amount maps like the original game: `foamVolume += openPercent * kMaxBeerFlow * dt * kFoamToBeerRatio`, then foam decays into beer.

## Wiring

Power every module from **3V3**. Leave GPIO18/GPIO19 for USB. GPIO10 is TFT reset, so the stick click is on GPIO3.

| GMT130 ST7789 | ESP32-C3 |
|---|---:|
| GND | GND |
| VCC | 3V3 |
| SCK | GPIO6 |
| SDA / MOSI | GPIO7 |
| RES | GPIO10 |
| DC | GPIO4 |
| BLK | GPIO5 |
| CS | not present |

| Joystick | ESP32-C3 |
|---|---:|
| GND | GND |
| +5V | 3V3 |
| VRx | GPIO0 |
| VRy | GPIO1 |
| SW | GPIO3 |

Display init is SPI mode 3. Unplug the old GPIO3 key. Connect by the labels printed on the stick; the drawing assumes the common header order GND, +5V, VRx, VRy, SW. Reset after wiring, with the stick centered. See [rootbear-wiring.html](rootbear-wiring.html).

## Build and flash

```sh
pio run -e esp32-c3-mini
pio run -e esp32-c3-mini -t upload
```

Or **Flash: rootbear**.

## Artwork

`src/assets.h` is generated from the square art pack:

```sh
python3 tools/convert_square_assets.py
```

The older Playdate zip converter remains in `tools/convert_assets.py`.

## Square 240×240 art pack

`art-src/` holds the finished 1-bit sprites for a native 240×240 layout. Placement, glass masks, and draw order are in [art-src/ANCHORS.md](art-src/ANCHORS.md). Conversion scripts live in `art-tools/`.

| Files | Size | Contents |
|-------|------|----------|
| `play_bg.png`, `menu.png`, `timesup.png`, `gameover.png`, `scores.png`, `newhigh.png`, `perfect.png` | 240×240 | Full-screen backgrounds and result cards |
| `layout_play.png`, `layout_menu.png` | 240×240 | Composite previews of the play and menu screens |
| `wipe_00.png` … `wipe_07.png` | 240×240 | Foam wipe frames |
| `bear_neutral.png`, `bear_blink.png`, `bear_good.png`, `bear_meh.png`, `bear_nervous.png`, `bear_nervous2.png`, `bear_perfect.png`, `bear_rage.png` | 120×154 | Bear reactions |
| `bear_anchor.json` | — | Shared bear frame size and screen origin |
| `bear_arm.png` | 28×72 | Pouring arm |
| `pint_outline.png`, `pint_fill.png`, `pint_rim.png`, `pint_overflow.png` | 64×108 | Pint layers |
| `highball_outline.png`, `highball_fill.png`, `highball_rim.png`, `highball_overflow.png` | 52×120 | Highball layers |
| `shot_outline.png`, `shot_fill.png`, `shot_rim.png`, `shot_overflow.png` | 56×72 | Shot layers |
| `pitcher_outline.png`, `pitcher_fill.png`, `pitcher_rim.png`, `pitcher_overflow.png` | 72×120 | Pitcher layers |
| `tap_00.png` … `tap_07.png` | 84×80 | Tap animation |
| `stream.png` | 12×64 | Pour stream |
| `goal_0.png`, `goal_1.png` | 64×5 | Goal-line shimmer |
| `digits.png` | 176×24 | HUD glyphs `0`–`9` and `$` |
| `glass_masks.json` | — | Per-glass interior spans |
| `ANCHORS.md` | — | Sprite origins and compositing notes |

`digits.png` is 176×24: 11 glyphs at a 16 px stride. The spec's 160 px width was too narrow. Glyphs are about 17 px tall.
