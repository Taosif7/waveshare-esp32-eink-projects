#!/usr/bin/env python3
"""Draw the Welcome to Varanasi souvenir and emit the panel bitmap.

The picture is original 1-bit pixel art at the panel's native 200x200.
Bit 1 is white and bit 0 is black, MSB first, 25 bytes per row — the
layout EPD_BlitFullscreen expects. No dithering: every pixel is ink or paper.

Regenerate after a tweak:

    python3 tools/gen_varanasi.py
    python3 tools/gen_varanasi.py --preview /tmp/varanasi

The firmware does not need Pillow. Previews are plain PNGs written with zlib.
"""

from __future__ import annotations

import argparse
import struct
import zlib
from pathlib import Path

WIDTH = 200
HEIGHT = 200

ROOT = Path(__file__).resolve().parents[1]
HEADER = ROOT / "src" / "varanasi_bitmap.h"

# 5x7 glyphs, column bytes, bit 0 = top row. Same encoding as eink_warn.cpp.
FONT = [
    (0x00, 0x00, 0x00, 0x00, 0x00),  # space
    (0x00, 0x00, 0x5F, 0x00, 0x00),  # !
    (0x00, 0x07, 0x00, 0x07, 0x00),  # "
    (0x14, 0x7F, 0x14, 0x7F, 0x14),  # #
    (0x24, 0x2A, 0x7F, 0x2A, 0x12),  # $
    (0x23, 0x13, 0x08, 0x64, 0x62),  # %
    (0x36, 0x49, 0x55, 0x22, 0x50),  # &
    (0x00, 0x05, 0x03, 0x00, 0x00),  # '
    (0x00, 0x1C, 0x22, 0x41, 0x00),  # (
    (0x00, 0x41, 0x22, 0x1C, 0x00),  # )
    (0x14, 0x08, 0x3E, 0x08, 0x14),  # *
    (0x08, 0x08, 0x3E, 0x08, 0x08),  # +
    (0x00, 0x50, 0x30, 0x00, 0x00),  # ,
    (0x08, 0x08, 0x08, 0x08, 0x08),  # -
    (0x00, 0x60, 0x60, 0x00, 0x00),  # .
    (0x20, 0x10, 0x08, 0x04, 0x02),  # /
    (0x3E, 0x51, 0x49, 0x45, 0x3E),  # 0
    (0x00, 0x42, 0x7F, 0x40, 0x00),  # 1
    (0x42, 0x61, 0x51, 0x49, 0x46),  # 2
    (0x21, 0x41, 0x45, 0x4B, 0x31),  # 3
    (0x18, 0x14, 0x12, 0x7F, 0x10),  # 4
    (0x27, 0x45, 0x45, 0x45, 0x39),  # 5
    (0x3C, 0x4A, 0x49, 0x49, 0x30),  # 6
    (0x01, 0x71, 0x09, 0x05, 0x03),  # 7
    (0x36, 0x49, 0x49, 0x49, 0x36),  # 8
    (0x06, 0x49, 0x49, 0x29, 0x1E),  # 9
    (0x00, 0x36, 0x36, 0x00, 0x00),  # :
    (0x00, 0x56, 0x36, 0x00, 0x00),  # ;
    (0x08, 0x14, 0x22, 0x41, 0x00),  # <
    (0x14, 0x14, 0x14, 0x14, 0x14),  # =
    (0x00, 0x41, 0x22, 0x14, 0x08),  # >
    (0x02, 0x01, 0x51, 0x09, 0x06),  # ?
    (0x32, 0x49, 0x79, 0x41, 0x3E),  # @
    (0x7E, 0x11, 0x11, 0x11, 0x7E),  # A
    (0x7F, 0x49, 0x49, 0x49, 0x36),  # B
    (0x3E, 0x41, 0x41, 0x41, 0x22),  # C
    (0x7F, 0x41, 0x41, 0x22, 0x1C),  # D
    (0x7F, 0x49, 0x49, 0x49, 0x41),  # E
    (0x7F, 0x09, 0x09, 0x09, 0x01),  # F
    (0x3E, 0x41, 0x49, 0x49, 0x7A),  # G
    (0x7F, 0x08, 0x08, 0x08, 0x7F),  # H
    (0x00, 0x41, 0x7F, 0x41, 0x00),  # I
    (0x20, 0x40, 0x41, 0x3F, 0x01),  # J
    (0x7F, 0x08, 0x14, 0x22, 0x41),  # K
    (0x7F, 0x40, 0x40, 0x40, 0x40),  # L
    (0x7F, 0x02, 0x0C, 0x02, 0x7F),  # M
    (0x7F, 0x04, 0x08, 0x10, 0x7F),  # N
    (0x3E, 0x41, 0x41, 0x41, 0x3E),  # O
    (0x7F, 0x09, 0x09, 0x09, 0x06),  # P
    (0x3E, 0x41, 0x51, 0x21, 0x5E),  # Q
    (0x7F, 0x09, 0x19, 0x29, 0x46),  # R
    (0x46, 0x49, 0x49, 0x49, 0x31),  # S
    (0x01, 0x01, 0x7F, 0x01, 0x01),  # T
    (0x3F, 0x40, 0x40, 0x40, 0x3F),  # U
    (0x1F, 0x20, 0x40, 0x20, 0x1F),  # V
    (0x3F, 0x40, 0x38, 0x40, 0x3F),  # W
    (0x63, 0x14, 0x08, 0x14, 0x63),  # X
    (0x07, 0x08, 0x70, 0x08, 0x07),  # Y
    (0x61, 0x51, 0x49, 0x45, 0x43),  # Z
]

LOWER = [
    (0x20, 0x54, 0x54, 0x54, 0x78),  # a
    (0x7F, 0x48, 0x44, 0x44, 0x38),  # b
    (0x38, 0x44, 0x44, 0x44, 0x20),  # c
    (0x38, 0x44, 0x44, 0x48, 0x7F),  # d
    (0x38, 0x54, 0x54, 0x54, 0x18),  # e
    (0x08, 0x7E, 0x09, 0x01, 0x02),  # f
    (0x0C, 0x52, 0x52, 0x52, 0x3E),  # g
    (0x7F, 0x08, 0x04, 0x04, 0x78),  # h
    (0x00, 0x44, 0x7D, 0x40, 0x00),  # i
    (0x20, 0x40, 0x44, 0x3D, 0x00),  # j
    (0x7F, 0x10, 0x28, 0x44, 0x00),  # k
    (0x00, 0x41, 0x7F, 0x40, 0x00),  # l
    (0x7C, 0x04, 0x18, 0x04, 0x78),  # m
    (0x7C, 0x08, 0x04, 0x04, 0x78),  # n
    (0x38, 0x44, 0x44, 0x44, 0x38),  # o
    (0x7C, 0x14, 0x14, 0x14, 0x08),  # p
    (0x08, 0x14, 0x14, 0x18, 0x7C),  # q
    (0x7C, 0x08, 0x04, 0x04, 0x08),  # r
    (0x48, 0x54, 0x54, 0x54, 0x20),  # s
    (0x04, 0x3F, 0x44, 0x40, 0x20),  # t
    (0x3C, 0x40, 0x40, 0x20, 0x7C),  # u
    (0x1C, 0x20, 0x40, 0x20, 0x1C),  # v
    (0x3C, 0x40, 0x30, 0x40, 0x3C),  # w
    (0x44, 0x28, 0x10, 0x28, 0x44),  # x
    (0x0C, 0x50, 0x50, 0x50, 0x3C),  # y
    (0x44, 0x64, 0x54, 0x4C, 0x44),  # z
]

# Caption. Two lines so the city name can be large on a 27.6 mm panel.
PLACE = "Kashi"
WELCOME = "Welcome to"
CITY = "Varanasi"


class Canvas:
    def __init__(self) -> None:
        self.ink = [[0] * WIDTH for _ in range(HEIGHT)]

    def set(self, x: int, y: int, value: int = 1) -> None:
        if 0 <= x < WIDTH and 0 <= y < HEIGHT:
            self.ink[y][x] = 1 if value else 0

    def get(self, x: int, y: int) -> int:
        if 0 <= x < WIDTH and 0 <= y < HEIGHT:
            return self.ink[y][x]
        return 0

    def hline(self, x: int, y: int, w: int, value: int = 1) -> None:
        for i in range(w):
            self.set(x + i, y, value)

    def vline(self, x: int, y: int, h: int, value: int = 1) -> None:
        for i in range(h):
            self.set(x, y + i, value)

    def fill(self, x: int, y: int, w: int, h: int, value: int = 1) -> None:
        for yy in range(h):
            self.hline(x, y + yy, w, value)

    def rect(self, x: int, y: int, w: int, h: int, value: int = 1) -> None:
        if w <= 0 or h <= 0:
            return
        self.hline(x, y, w, value)
        self.hline(x, y + h - 1, w, value)
        self.vline(x, y, h, value)
        self.vline(x + w - 1, y, h, value)

    def disc(self, cx: int, cy: int, r: int, value: int = 1) -> None:
        r2 = r * r
        for y in range(cy - r, cy + r + 1):
            for x in range(cx - r, cx + r + 1):
                if (x - cx) * (x - cx) + (y - cy) * (y - cy) <= r2:
                    self.set(x, y, value)

    def line(self, x0: int, y0: int, x1: int, y1: int, value: int = 1) -> None:
        dx = abs(x1 - x0)
        dy = -abs(y1 - y0)
        sx = 1 if x0 < x1 else -1
        sy = 1 if y0 < y1 else -1
        err = dx + dy
        while True:
            self.set(x0, y0, value)
            if x0 == x1 and y0 == y1:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                x0 += sx
            if e2 <= dx:
                err += dx
                y0 += sy


def glyph(ch: str) -> tuple[int, ...]:
    if "a" <= ch <= "z":
        return LOWER[ord(ch) - ord("a")]
    if " " <= ch <= "Z":
        return FONT[ord(ch) - ord(" ")]
    return FONT[0]


def text_width(text: str, scale: int) -> int:
    if not text:
        return 0
    return len(text) * 6 * scale - scale


def draw_text(canvas: Canvas, x: int, y: int, text: str, scale: int) -> None:
    cursor = x
    for ch in text:
        bits = glyph(ch)
        for col in range(5):
            column = bits[col]
            for row in range(7):
                if column & (1 << row):
                    canvas.fill(cursor + col * scale, y + row * scale, scale, scale, 1)
        cursor += 6 * scale


def draw_text_centered(canvas: Canvas, y: int, text: str, scale: int) -> None:
    x = (WIDTH - text_width(text, scale)) // 2
    draw_text(canvas, x, y, text, scale)


def shikhara(canvas: Canvas, cx: int, base: int, half: int, height: int) -> None:
    """Filled rekha tower with white courses, a door, and a kalasha."""
    top = base - height
    for y in range(top, base + 1):
        t = (y - top) / height
        hw = max(1, int(round(half * (t ** 0.62))))
        canvas.hline(cx - hw, y, hw * 2 + 1, 1)
    for y in range(top + 7, base - 12, 6):
        t = (y - top) / height
        hw = max(2, int(round(half * (t ** 0.62))) - 2)
        canvas.hline(cx - hw, y, hw * 2 + 1, 0)
    door_h = 11
    door_w = 5 if half >= 12 else 3
    canvas.fill(cx - door_w // 2, base - door_h, door_w, door_h, 0)
    # Kalasha: stacked rings and a tip, sitting on the apex.
    canvas.hline(cx - 2, top - 2, 5, 1)
    canvas.hline(cx - 1, top - 4, 3, 1)
    canvas.vline(cx, top - 8, 4, 1)
    canvas.set(cx, top - 9, 1)


def flag(canvas: Canvas, x: int, y: int) -> None:
    canvas.hline(x, y, 7, 1)
    canvas.line(x + 6, y, x, y + 4, 1)
    canvas.hline(x, y + 4, 4, 1)


def haveli(canvas: Canvas, x: int, y: int, w: int, h: int, arches: int) -> None:
    canvas.rect(x, y, w, h, 1)
    canvas.hline(x - 1, y, w + 2, 1)
    canvas.hline(x - 2, y - 1, w + 4, 1)
    # Windows on the upper floor.
    win_y = y + 4
    gap = 4
    win = 3
    count = max(1, (w - 6) // (win + gap))
    span = count * win + (count - 1) * gap
    wx = x + (w - span) // 2
    for _ in range(count):
        canvas.fill(wx, win_y, win, win, 1)
        wx += win + gap
    if arches <= 0:
        return
    aw = 5
    ah = 8
    span = arches * aw + (arches - 1) * 2
    ax = x + (w - span) // 2
    ay = y + h - ah - 2
    for _ in range(arches):
        canvas.vline(ax, ay + 2, ah - 2, 1)
        canvas.vline(ax + aw - 1, ay + 2, ah - 2, 1)
        canvas.hline(ax + 1, ay + 1, aw - 2, 1)
        canvas.set(ax + aw // 2, ay, 1)
        ax += aw + 2


def chhatri(canvas: Canvas, cx: int, base: int, half: int = 8) -> None:
    """Domed pavilion: filled dome, two pillars, a plinth."""
    dome_top = base - 16
    for i, hw in enumerate((2, 4, 6, half)):
        canvas.hline(cx - hw, dome_top + i, hw * 2 + 1, 1)
    canvas.hline(cx - half, dome_top + 4, half * 2 + 1, 1)
    canvas.vline(cx, dome_top - 4, 4, 1)
    canvas.set(cx, dome_top - 5, 1)
    pillar_top = dome_top + 5
    canvas.vline(cx - half + 2, pillar_top, base - pillar_top, 1)
    canvas.vline(cx + half - 2, pillar_top, base - pillar_top, 1)
    canvas.hline(cx - half, base, half * 2 + 1, 1)


def umbrella(canvas: Canvas, cx: int, top: int) -> None:
    """Chatra silhouette. Caller clears the steps so the canopy stays one shape."""
    canvas.vline(cx, top, 2, 1)
    widths = (7, 11, 15, 19, 19)
    for i, w in enumerate(widths):
        canvas.hline(cx - w // 2, top + 2 + i, w, 1)
    canvas.fill(cx - 1, top + 2 + len(widths), 3, 6, 1)


def person(canvas: Canvas, x: int, feet: int) -> None:
    canvas.fill(x, feet - 10, 2, 2, 1)
    canvas.fill(x, feet - 8, 2, 4, 1)
    canvas.set(x - 1, feet - 7, 1)
    canvas.set(x + 2, feet - 7, 1)
    canvas.vline(x, feet - 4, 4, 1)
    canvas.vline(x + 1, feet - 4, 4, 1)


def cow(canvas: Canvas, x: int, feet: int) -> None:
    canvas.fill(x + 3, feet - 7, 10, 5, 1)
    canvas.fill(x + 12, feet - 9, 5, 4, 1)
    canvas.set(x + 16, feet - 10, 1)
    canvas.set(x + 14, feet - 8, 0)
    canvas.hline(x, feet - 6, 3, 1)
    canvas.set(x, feet - 5, 1)
    for leg in (4, 7, 10, 13):
        canvas.vline(x + leg, feet - 2, 3, 1)


def boat(canvas: Canvas, x: int, y: int, length: int, canopy: bool) -> None:
    for i in range(length):
        t = i / (length - 1)
        sag = int(round(3 * (1 - (2 * t - 1) ** 2)))
        prow = 0
        if i >= length - 5:
            prow = (i - (length - 6))
        top = y - prow
        bot = y + sag
        canvas.vline(x + i, top, bot - top + 1, 1)
    if canopy:
        cx = x + length // 2 - 6
        canvas.fill(cx, y - 6, 12, 5, 1)
        canvas.fill(cx + 2, y - 5, 3, 3, 0)
        canvas.fill(cx + 7, y - 5, 3, 3, 0)
    else:
        canvas.vline(x + length // 3, y - 4, 3, 1)
        canvas.set(x + length // 3, y - 5, 1)
        canvas.set(x + length // 3 - 1, y - 3, 1)


def diya(canvas: Canvas, x: int, y: int) -> None:
    """Lamp: flame, wide bowl, a short reflection kept off the bowl so it is not a star."""
    canvas.set(x, y - 5, 1)
    canvas.fill(x - 1, y - 4, 3, 2, 1)
    canvas.hline(x - 4, y - 1, 9, 1)
    canvas.hline(x - 3, y, 7, 1)
    canvas.hline(x - 2, y + 1, 5, 1)
    canvas.set(x - 1, y + 2, 1)
    canvas.set(x + 1, y + 2, 1)
    canvas.vline(x, y + 4, 2, 1)


def star(canvas: Canvas, x: int, y: int) -> None:
    canvas.set(x, y, 1)
    canvas.set(x - 1, y, 1)
    canvas.set(x + 1, y, 1)
    canvas.set(x, y - 1, 1)
    canvas.set(x, y + 1, 1)


def bird(canvas: Canvas, x: int, y: int) -> None:
    canvas.set(x, y, 1)
    canvas.set(x + 1, y - 1, 1)
    canvas.set(x + 2, y, 1)
    canvas.set(x + 3, y - 1, 1)
    canvas.set(x + 4, y, 1)


def ghat_steps(canvas: Canvas, top: int, rows: int, step_h: int) -> None:
    """Terraces stepping out toward the river. Joints stay sparse so the treads stay white."""
    for r in range(rows):
        inset = (rows - 1 - r) * 6
        x0 = 6 + inset
        x1 = WIDTH - 7 - inset
        y = top + r * step_h
        canvas.hline(x0, y, x1 - x0 + 1, 1)
        if r < rows - 1:
            canvas.vline(x0, y, step_h + 1, 1)
            canvas.vline(x1, y, step_h + 1, 1)
        block = 28
        x = x0 + block
        while x < x1 - 4:
            canvas.vline(x, y, step_h, 1)
            x += block


def water_dashes(canvas: Canvas, y: int, phase: int) -> None:
    x = 8 + phase
    while x < WIDTH - 10:
        canvas.hline(x, y, 6, 1)
        x += 10


def crescent(canvas: Canvas, cx: int, cy: int) -> None:
    canvas.disc(cx, cy, 11, 1)
    canvas.disc(cx + 5, cy - 4, 9, 0)


def clear_pad(canvas: Canvas, x: int, y: int, w: int, h: int) -> None:
    canvas.fill(x, y, w, h, 0)


def draw(canvas: Canvas) -> None:
    canvas.rect(0, 0, WIDTH, HEIGHT, 1)

    # Evening aarti: crescent, not a sun. Diyas on the river match it.
    crescent(canvas, 26, 16)
    for sx, sy in ((56, 12), (86, 20), (112, 11), (168, 14)):
        star(canvas, sx, sy)
    bird(canvas, 128, 18)

    base = 78
    haveli(canvas, 8, base - 26, 24, 26, arches=2)
    shikhara(canvas, 48, base, 12, 46)
    flag(canvas, 50, base - 54)
    chhatri(canvas, 72, base, 7)
    haveli(canvas, 86, base - 30, 36, 30, arches=3)
    shikhara(canvas, 140, base, 14, 50)
    flag(canvas, 142, base - 58)
    chhatri(canvas, 166, base, 6)
    shikhara(canvas, 184, base, 8, 36)

    canvas.hline(6, base, WIDTH - 12, 1)

    step_top = base + 3
    step_h = 7
    rows = 4
    ghat_steps(canvas, step_top, rows, step_h)

    # Figures sit on the treads, with the grid cleared behind them so they stay shapes.
    clear_pad(canvas, 14, step_top + 1, 24, step_h - 1)
    cow(canvas, 16, step_top + step_h - 1)
    clear_pad(canvas, 100, step_top + step_h + 1, 8, step_h - 1)
    person(canvas, 102, step_top + 2 * step_h - 1)

    # Canopy and pole sit in a knocked-out patch so the tread lines do not cut them.
    clear_pad(canvas, 58, step_top + 1, 24, 16)
    umbrella(canvas, 70, step_top + 1)
    clear_pad(canvas, 164, step_top + 1, 24, 16)
    umbrella(canvas, 176, step_top + 1)

    shore = step_top + rows * step_h + 2
    canvas.hline(6, shore, WIDTH - 12, 1)
    boat(canvas, 10, shore + 6, 34, canopy=False)
    boat(canvas, 112, shore + 5, 40, canopy=True)
    # Ripples below the hulls. Lamps sit in the gaps, not on the dashes.
    water_dashes(canvas, shore + 20, 2)
    for dx in (56, 78, 98, 166):
        diya(canvas, dx, shore + 14)

    rule = 138
    canvas.hline(10, rule, WIDTH - 20, 1)
    canvas.hline(10, rule + 2, WIDTH - 20, 1)
    draw_text_centered(canvas, 144, PLACE, 2)
    draw_text_centered(canvas, 160, WELCOME, 2)
    draw_text_centered(canvas, 176, CITY, 3)


def pack(canvas: Canvas) -> bytes:
    out = bytearray()
    for y in range(HEIGHT):
        for x in range(0, WIDTH, 8):
            byte = 0
            for bit in range(8):
                if canvas.ink[y][x + bit] == 0:
                    byte |= 0x80 >> bit
            out.append(byte)
    return bytes(out)


def unpack(data: bytes) -> list[list[int]]:
    ink = [[0] * WIDTH for _ in range(HEIGHT)]
    i = 0
    for y in range(HEIGHT):
        for x in range(0, WIDTH, 8):
            byte = data[i]
            i += 1
            for bit in range(8):
                if (byte & (0x80 >> bit)) == 0:
                    ink[y][x + bit] = 1
    return ink


def write_header(data: bytes, path: Path) -> None:
    lines = []
    for i in range(0, len(data), 16):
        chunk = ", ".join(f"0x{b:02X}" for b in data[i : i + 16])
        lines.append(f"    {chunk},")
    body = "\n".join(lines)
    text = f"""#pragma once

#include <stdint.h>

// 200x200, row-major, MSB first. Bit 1 = white, bit 0 = black.
// EPD_BlitFullscreen copies this straight into the panel framebuffer.
// Regenerate with: python3 tools/gen_varanasi.py

static const uint16_t kVaranasiWidth = 200;
static const uint16_t kVaranasiHeight = 200;
static const uint8_t kVaranasiBitmap[{len(data)}] = {{
{body}
}};
"""
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


def write_png(path: Path, ink: list[list[int]], scale: int) -> None:
    w = WIDTH * scale
    h = HEIGHT * scale
    raw = bytearray()
    for y in range(h):
        raw.append(0)
        sy = y // scale
        for x in range(w):
            sx = x // scale
            raw.append(0 if ink[sy][sx] else 255)
    def chunk(tag: bytes, payload: bytes) -> bytes:
        return struct.pack(">I", len(payload)) + tag + payload + struct.pack(">I", zlib.crc32(tag + payload) & 0xFFFFFFFF)

    ihdr = struct.pack(">IIBBBBB", w, h, 8, 0, 0, 0, 0)
    png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) + chunk(b"IDAT", zlib.compress(bytes(raw), 9)) + chunk(b"IEND", b"")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def main() -> None:
    parser = argparse.ArgumentParser(description="Generate the Varanasi souvenir bitmap.")
    parser.add_argument("--preview", type=Path, help="Directory for 200px and 4x PNGs")
    args = parser.parse_args()

    canvas = Canvas()
    draw(canvas)
    data = pack(canvas)
    if len(data) != WIDTH * HEIGHT // 8:
        raise SystemExit(f"bitmap is {len(data)} bytes, expected {WIDTH * HEIGHT // 8}")
    if unpack(data) != canvas.ink:
        raise SystemExit("packed bitmap does not round-trip")
    # The caption has to be fully on the panel, clear of the frame.
    for label, scale, y in ((PLACE, 2, 144), (WELCOME, 2, 160), (CITY, 3, 176)):
        if y < 0 or y + 7 * scale >= HEIGHT - 1:
            raise SystemExit(f"{label} falls off the panel")
    # One white row between the letters and the frame.
    if any(canvas.ink[HEIGHT - 2][1:-1]):
        raise SystemExit("caption touches the frame")
    write_header(data, HEADER)
    ink_count = sum(sum(row) for row in canvas.ink)
    print(f"wrote {HEADER} ({len(data)} bytes, {ink_count} ink pixels)")
    if args.preview:
        write_png(args.preview / "varanasi-200.png", canvas.ink, 1)
        write_png(args.preview / "varanasi-800.png", canvas.ink, 4)
        print(f"wrote previews in {args.preview}")


if __name__ == "__main__":
    main()
