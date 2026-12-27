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
