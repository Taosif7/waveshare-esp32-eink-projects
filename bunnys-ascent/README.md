# Bunny's Ascent — ESP32-C3 firmware

The moon went dark. Carry its last ember home.

Exact firmware port of `reference/bunny-s-ascent-game.html` (the validated
240×240 1-bit JS game). The ESP32-C3 Super Mini drives a GMT130 ST7789 TFT.
Wiring, display init (SPI mode 3, 40 MHz, rotation 2) and the full-frame
present follow Root Bear in this repo: one `setAddrWindow(0,0,240,240)` per
frame (115,200 bytes, ~23 ms at 40 MHz).

The HTML Trap Lab is emulator-only practice UI and is omitted. The climb
itself — title, barrels, the five traps, death, and input — follows the
HTML. The intro cinematic remains in `src/game_intro.inc` and is compiled
out for now; the firmware boots on the title screen. Define
`BUNNY_ENABLE_INTRO` to put the cinematic back in the build.

## Display test pattern

Hold **BOOT** while powering on / resetting: border, diagonals, circle,
full A–Z / 0–9 font sample and dither bars. Release BOOT to start the game.
Use it to verify rotation, inversion, font and panel edges before play.

## Controls

| Input | Action |
|---|---|
| Circle joystick clockwise | Climb (endless crank via `atan2`, ~4.3 steps/revolution, speed-proportional) |
| Circle anticlockwise | Descend / reverse to dodge |
| Stick Y, mostly vertical | Hold to ascend or descend |
| Centre click (SW) / BOOT | On game over return to title |
| Circle on game over | Retry |

Leave the stick centred at boot so the axes calibrate.

## Wiring (all modules 3V3)

| GMT130 ST7789 | ESP32-C3 | | Joystick | ESP32-C3 |
|---|---:|---|---|---:|
| GND | GND | | GND | GND |
| VCC | 3V3 | | +5V | 3V3 |
| SCK | GPIO6 | | VRx | GPIO0 |
| SDA / MOSI | GPIO7 | | VRy | GPIO1 |
| RES | GPIO10 | | SW | GPIO3 |
| DC | GPIO4 | | | |
| BLK | GPIO5 | | | |
| CS | not present | | | |

## Build and flash

```sh
pio run -e esp32-c3-mini
pio run -e esp32-c3-mini -t upload
pio device monitor
```

Assets in `src/assets.h` are PROGMEM 1-bit bitmaps extracted from the HTML
by `tools/extract_assets.py`: the 5×7 font, four hero frames, and the title
layers.

## Game

Animated title, endless randomised tower:
barrels hop in arcs (dodge under, ear graze safe, front-only lethality),
spear, spikes, falling wall bricks, crumbling groups of 2–3, and the Grim
Reaper. Death freezes the contact frame inverted white, then the YOU DIED
tablet. Best height persists in NVS; the HTML keeps it in memory only.

Host framebuffer dumps of title, idle, walk, duck, each trap, each barrel
type, fall, and death match the HTML Display240 output. The intro dumps
match when `BUNNY_ENABLE_INTRO` is defined.
