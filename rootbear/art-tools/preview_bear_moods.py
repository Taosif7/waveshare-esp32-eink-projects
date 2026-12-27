#!/usr/bin/env python3
"""Composite the play scene for every bear mood using main.cpp draw order.

Order matches firmware, not layout_play.png:
  play_bg -> bear -> arm (over the bear) -> counter foreground (covers feet)
  -> glass contents -> tap -> HUD.

Run from the repo:
  python3 rootbear/art-tools/preview_bear_moods.py
"""
from __future__ import annotations

import json
from pathlib import Path

from PIL import Image, ImageDraw

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "art-src"
OUT = Path(__file__).resolve().parent / "previews"

PANEL = 240
COUNTER_TOP = 196
ITEMS_TOP = 153
GLASS_CENTER_X = 145
TAP_Y = 28
TAP_SPOUT_X = 49.5
BEAR_SHOULDER = (99, 120)
ARM_HAND_BOTTOM = 36
GOAL_FRAC = 0.70
BEER_FRAC = 0.45
FOAM_FRAC = 0.55

MOODS = (
    "neutral",
    "blink",
    "meh",
    "good",
    "perfect",
    "nervous",
    "nervous2",
    "rage",
)


def load_rgba(name: str) -> Image.Image:
    return Image.open(ART / name).convert("RGBA")


def opaque(im: Image.Image, x: int, y: int) -> bool:
    if x < 0 or y < 0 or x >= im.width or y >= im.height:
        return False
    return im.getpixel((x, y))[3] >= 128


def white_px(im: Image.Image, x: int, y: int) -> bool:
    r, g, b, a = im.getpixel((x, y))
    return a >= 128 and r >= 128


def blit(dst: Image.Image, src: Image.Image, ox: int, oy: int, y_max: int | None = None) -> None:
    px = dst.load()
    sp = src.load()
    for ly in range(src.height):
        py = oy + ly
        if y_max is not None and py >= y_max:
            break
        if py < 0 or py >= PANEL:
            continue
        for lx in range(src.width):
            px_s = sp[lx, ly]
            if px_s[3] < 128:
                continue
            px_x = ox + lx
            if px_x < 0 or px_x >= PANEL:
                continue
            px[px_x, py] = (255, 255, 255) if px_s[0] >= 128 else (0, 0, 0)


def play_bg_white(bg: Image.Image, x: int, y: int) -> bool:
    if x < 0 or y < 0 or x >= PANEL or y >= PANEL:
        return False
    pix = bg.getpixel((x, y))
    value = pix[0] if isinstance(pix, tuple) else pix
    return value >= 128


def play_bg_outline(bg: Image.Image, x: int, y: int) -> bool:
    if play_bg_white(bg, x, y):
        return False
    for oy in range(-1, 2):
        for ox in range(-1, 2):
            if ox == 0 and oy == 0:
                continue
            if play_bg_white(bg, x + ox, y + oy):
                return True
    return False


def item_region(x: int, y: int) -> bool:
    if ITEMS_TOP <= y < COUNTER_TOP and x <= 50:
        return True
    if 169 <= y < COUNTER_TOP and x >= 168:
        return True
    return False


def draw_line(dst: Image.Image, x0: int, y0: int, x1: int, y1: int, white: bool) -> None:
    px = dst.load()
    color = (255, 255, 255) if white else (0, 0, 0)
    dx = abs(x1 - x0)
    sx = 1 if x0 < x1 else -1
    dy = -abs(y1 - y0)
    sy = 1 if y0 < y1 else -1
    err = dx + dy
    while True:
        if 0 <= x0 < PANEL and 0 <= y0 < PANEL:
            px[x0, y0] = color
        if x0 == x1 and y0 == y1:
            break
        e2 = 2 * err
        if e2 >= dy:
            err += dy
            x0 += sx
        if e2 <= dx:
            err += dx
            y0 += sy


def draw_thick_limb(dst: Image.Image, x0: int, y0: int, x1: int, y1: int) -> None:
    for oy in range(-4, 5):
        for ox in range(-4, 5):
            if ox * ox + oy * oy <= 18:
                draw_line(dst, x0 + ox, y0 + oy, x1 + ox, y1 + oy, False)
    for oy in range(-2, 3):
        for ox in range(-2, 3):
            if ox * ox + oy * oy <= 6:
                draw_line(dst, x0 + ox, y0 + oy, x1 + ox, y1 + oy, True)


def measure_arm_tip(arm: Image.Image) -> tuple[int, int]:
    max_x = 0
    hits: list[int] = []
    for y in range(arm.height):
        for x in range(arm.width):
            if not opaque(arm, x, y):
                continue
            if x > max_x:
                max_x = x
                hits = []
            if x == max_x and len(hits) < 32:
                hits.append(y)
    tip_y = hits[len(hits) // 2] if hits else arm.height // 2
    return max_x, tip_y


def outline_left(outline: Image.Image, row: int, mask_left: int | None) -> int:
    if 0 <= row < outline.height:
        for x in range(outline.width):
            if opaque(outline, x, row):
                return x
    return mask_left if mask_left is not None and mask_left >= 0 else 0


def volume_y(mask: dict, volume: float, glass_volume: float = 1.0) -> int:
    top = mask["interior_top"]
    bot = mask["interior_bottom"]
    frac = max(0.0, min(1.25, volume / glass_volume))
    return bot - int(round(frac * (bot - top)))


def compose_mood(mood: str) -> Image.Image:
    bg = Image.open(ART / "play_bg.png").convert("L")
    canvas = Image.new("RGB", (PANEL, PANEL), (0, 0, 0))
    canvas.paste(Image.merge("RGB", (bg, bg, bg)), (0, 0))

    anchor = json.loads((ART / "bear_anchor.json").read_text())
    bear_x, bear_y = int(anchor["x"]), int(anchor["y"])
    blit(canvas, load_rgba(f"bear_{mood}.png"), bear_x, bear_y)

    masks = json.loads((ART / "glass_masks.json").read_text())
    pint = masks["pint"]
    glass_w, glass_h = pint["canvas"]
    gx = GLASS_CENTER_X - glass_w // 2
    gy = COUNTER_TOP - glass_h + 1
    goal_row = volume_y(pint, GOAL_FRAC)
    beer_row = volume_y(pint, BEER_FRAC)
    foam_row = volume_y(pint, FOAM_FRAC)

    arm = load_rgba("bear_arm.png")
    tip_x, tip_y = measure_arm_tip(arm)
    outline = load_rgba("pint_outline.png")
    left_span = pint["rows"][goal_row]
    glass_left = outline_left(outline, goal_row, None if left_span is None else left_span[0])
    ax = gx + glass_left - 1 - tip_x
    ay = gy + goal_row - tip_y
    shoulder = (bear_x + BEAR_SHOULDER[0], bear_y + BEAR_SHOULDER[1])
    draw_thick_limb(canvas, shoulder[0], shoulder[1], ax + 7, ay + 24)
    blit(canvas, arm, ax, ay, y_max=ay + ARM_HAND_BOTTOM)

    px = canvas.load()
    bg_px = bg.load()
    for y in range(ITEMS_TOP, PANEL):
        for x in range(PANEL):
            if y >= COUNTER_TOP:
                v = 255 if bg_px[x, y] >= 128 else 0
                px[x, y] = (v, v, v)
            elif item_region(x, y) and (
                play_bg_white(bg, x, y) or play_bg_outline(bg, x, y)
            ):
                v = 255 if bg_px[x, y] >= 128 else 0
                px[x, y] = (v, v, v)

    fill_mask = load_rgba("pint_fill.png")
    for ly in range(glass_h):
        span = pint["rows"][ly]
        if span is None:
            continue
        left, right = span
        for lx in range(left, right + 1):
            sx, sy = gx + lx, gy + ly
            if ly >= beer_row:
                white = ((sx + sy) & 3) == 0
            elif ly >= foam_row:
                white = ((sx + sy) & 3) != 0
            else:
                white = True
            if 0 <= sx < PANEL and 0 <= sy < PANEL:
                px[sx, sy] = (255, 255, 255) if white else (0, 0, 0)
    for ly in range(foam_row, foam_row + 2):
        if ly < 0 or ly >= glass_h:
            continue
        span = pint["rows"][ly]
        if span is None:
            continue
        for lx in range(span[0], span[1] + 1):
            sx, sy = gx + lx, gy + ly
            if 0 <= sx < PANEL and 0 <= sy < PANEL:
                px[sx, sy] = (0, 0, 0)

    blit(canvas, outline, gx, gy)
    blit(canvas, load_rgba("pint_rim.png"), gx, gy)
    goal = load_rgba("goal_0.png")
    blit(canvas, goal, gx + glass_w // 2 - goal.width // 2, gy + goal_row - 2)

    tap = load_rgba("tap_00.png")
    tap_x = int(round(GLASS_CENTER_X - TAP_SPOUT_X))
    blit(canvas, tap, tap_x, TAP_Y)

    digits = load_rgba("digits.png")
    def stamp(text: str, x: int, y: int) -> None:
        for ch in text:
            gi = 10 if ch == "$" else int(ch)
            glyph = digits.crop((gi * 16, 0, gi * 16 + 16, 24))
            blit(canvas, glyph, x, y)
            x += 16

    stamp("$12", 4, 2)
    stamp("60", 236 - 32, 2)
    return canvas


def main() -> None:
    OUT.mkdir(parents=True, exist_ok=True)
    tiles = [(mood, compose_mood(mood)) for mood in MOODS]
    scale = 2
    pad = 8
    label_h = 16
    cols = 4
    rows = 2
    tile_w = PANEL * scale
    tile_h = PANEL * scale
    sheet = Image.new(
        "RGB",
        (cols * tile_w + (cols + 1) * pad, rows * (tile_h + label_h) + (rows + 1) * pad),
        (32, 32, 32),
    )
    draw = ImageDraw.Draw(sheet)
    for i, (mood, scene) in enumerate(tiles):
        r, c = divmod(i, cols)
        x = pad + c * (tile_w + pad)
        y = pad + r * (tile_h + label_h + pad)
        draw.text((x, y), mood, fill=(230, 230, 230))
        sheet.paste(scene.resize((tile_w, tile_h), Image.NEAREST), (x, y + label_h))
    dest = OUT / "bear_moods_scene.png"
    sheet.save(dest)
    print(f"wrote {dest}")
    anchor = json.loads((ART / "bear_anchor.json").read_text())
    print(
        "bear origin",
        (anchor["x"], anchor["y"]),
        "frame",
        (anchor["w"], anchor["h"]),
        "bottom",
        anchor["y"] + anchor["h"] - 1,
        "shoulder screen",
        (anchor["x"] + BEAR_SHOULDER[0], anchor["y"] + BEAR_SHOULDER[1]),
        "enter top",
        236,
        "exit x",
        anchor["x"] - anchor["w"] - 14,
    )


if __name__ == "__main__":
    main()
