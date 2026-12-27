# Root Bear

A Playdate **Root Bear** port for the **ESP32-C3 Super Mini** and the **GMT130 240×240 ST7789** TFT.

The original 400×240 1-bit art is composited at Playdate coordinates, then scaled onto the 240×240 panel. The spare rows above and below the playfield hold a large tip counter, timer, and pour result. Classic mode is a 60-second tip chase: hold the key to open the tap, fill to the dotted line, and account for foam settling. Perfect, close, weak, and overflow pours use the original glasses, bear reactions, scoring, and intro/order deck.

## Controls

| Input | Action |
|-------|--------|
| Key on GPIO3 (to GND) | Menu: tap to start, hold for scores. In a round: hold to pour, release to close the tap and serve. After a round: tap to play again, hold for the menu. |
| BOOT (GPIO9) | Same as the GPIO3 key. Use this if the external key is missing. |

The GPIO3 key is active-low with the internal pull-up, matching the wiring from the first Root Bear port. A 3-pin active-high module is the opposite polarity and will not register.

## Wiring

Power every module from **3V3**. Leave GPIO18/GPIO19 for USB.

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

| Key | ESP32-C3 |
|---|---:|
| One contact | GPIO3 |
| Other contact | GND |

GPIO10 is TFT reset so GPIO3 can stay the key. Display init is SPI mode 3. See [rootbear-wiring.html](rootbear-wiring.html).

## Build and flash

```sh
pio run -e esp32-c3-mini
pio run -e esp32-c3-mini -t upload
```

Or **Flash: rootbear**.

## Artwork

`src/assets.h` is generated from `RootBear.pdx.zip`:

```sh
python3 tools/convert_assets.py /path/to/RootBear.pdx.zip src/assets.h
```

## Square 240×240 art pack

`art-src/` holds the finished 1-bit sprites for a native 240×240 layout. Placement, glass masks, and draw order are in [art-src/ANCHORS.md](art-src/ANCHORS.md). Conversion scripts live in `art-tools/`.

| Files | Size | Contents |
|-------|------|----------|
| `play_bg.png`, `menu.png`, `timesup.png`, `gameover.png`, `scores.png`, `newhigh.png`, `perfect.png` | 240×240 | Full-screen backgrounds and result cards |
| `layout_play.png`, `layout_menu.png` | 240×240 | Composite previews of the play and menu screens |
| `wipe_00.png` … `wipe_07.png` | 240×240 | Foam wipe frames |
| `bear_neutral.png`, `bear_blink.png`, `bear_good.png`, `bear_meh.png`, `bear_nervous.png`, `bear_nervous2.png`, `bear_perfect.png`, `bear_rage.png` | 96×112 | Bear reactions |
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
