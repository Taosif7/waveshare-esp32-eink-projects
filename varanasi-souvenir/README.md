# Welcome to Varanasi

A one-shot souvenir for the **Waveshare ESP32-C6-ePaper-1.54** (200×200 black and white). No extra wiring. The panel shows a pixel-art ghat: steps down to the Ganga, temple shikharas, chhatris, chatra umbrellas, boats, a crescent, and diyas, with **Welcome to Varanasi** and a small **Kashi** line.

It is a picture, not a clock. There is no date and no day counter.

The phrase is set on two lines, with **Varanasi** under **Welcome to**, so the letters stay readable on the 27.6 mm panel (about 7.25 px/mm).

## Power-off

The glass keeps the last image with no power. The sketch paints once, with a full refresh, then:

1. Puts the panel controller into deep sleep. It does not clear the screen and it does not refresh again.
2. Turns the panel rail off (TCA9554 EXIO0 low) and releases the battery latch (EXIO5 low).
3. Deep-sleeps the ESP32 with no wake source.

The battery latch (EXIO5) is raised before anything else, including the USB serial wait. On battery, let go of **PWR** once that latch is up; the board stays on until the picture is finished, then goes dark and the ghat stays. On USB the chip may stay powered; it still will not redraw. A USB wake that falls back into `setup()` sees a flag in RTC memory and leaves the panel alone.

## Picture

`tools/gen_varanasi.py` draws the art and writes `src/varanasi_bitmap.h` (1-bit, MSB first, 1 = white). The header is committed, so a flash does not need Python. To change the drawing:

```bash
python3 tools/gen_varanasi.py
python3 tools/gen_varanasi.py --preview /tmp/varanasi
```

That writes `varanasi-200.png` and a 4× nearest-neighbour `varanasi-800.png`.

## Build & flash

One environment, no extra libraries, no filesystem upload.

```bash
export PATH="$HOME/.platformio/penv/bin:$PATH"
cd ~/Desktop/waveshare-esp32-eink-projects/varanasi-souvenir
pio run -t upload
pio device monitor
```

If serial permission fails: `sg dialout -c 'pio run -t upload'`.

If the upload cannot connect: unplug, hold **BOOT**, plug in, hold about two seconds, release BOOT.

**BOOT** is GPIO9 and **PWR** is GPIO2. Leave GPIO12 and GPIO13 free (USB).

See the repo [technical specification](../ESP32-C6-ePaper-1.54-Technical-Specification.md) for pinout and USB caveats.
