#!/usr/bin/env python3
"""Playfield composition shared by previews and layout_play."""
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from process import OUT

COUNTER_TOP = 196
BEER_CHECK = "checker"  # firmware: beer = 2x2 checker (black on even x+y), foam = solid white


def L(name):
    return Image.open(os.path.join(OUT, name)).convert("RGBA")


def paste(canvas, img, xy):
    # clip-safe paste
    x, y = int(xy[0]), int(xy[1])
    canvas.alpha_composite(img, (x, y)) if x >= 0 and y >= 0 else _paste_clip(canvas, img, x, y)


def _paste_clip(canvas, img, x, y):
    layer = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    layer.paste(img, (x, y))
    canvas.alpha_composite(layer)


def checker(h, w):
    yy, xx = np.mgrid[0:h, 0:w]
    return ((xx + yy) % 2) == 0


def compose_play(glass="pint", beer_frac=0.5, goal_frac=0.70, overflow=False, hud=True, bear="bear_neutral.png"):
    masks = json.load(open(os.path.join(OUT, "glass_masks.json")))
    m = masks[glass]
    W, H = m["canvas"]
    canvas = Image.open(os.path.join(OUT, "play_bg.png")).convert("RGBA")
    anchors = {}

    bear_img = L(bear)
    anchor_path = os.path.join(OUT, "bear_anchor.json")
    if os.path.exists(anchor_path):
        spec = json.load(open(anchor_path))
        bx, by = int(spec["x"]), int(spec["y"])
    else:
        bx, by = -6, 207 - bear_img.height + 1
    anchors["bear"] = (bx, by)
    paste(canvas, bear_img, (bx, by))

    # glass centred around x=145, bottom row on counter top y=196
    gx = 145 - W // 2
    gy = COUNTER_TOP - H + 1
    anchors["glass"] = (gx, gy)

    fill = np.array(L(f"{glass}_fill.png"))[..., 3] > 0
    top, bot = m["interior_top"], m["interior_bottom"]
    surf = int(round(bot - beer_frac * (bot - top)))  # beer surface row (first beer row)
    lay = np.zeros((H, W, 4), np.uint8)
    lay[fill] = (255, 255, 255, 255)
    rows = np.arange(H)[:, None]
    foam_top = surf - 6
    beer = fill & (rows >= surf)
    foam = fill & (rows >= foam_top) & (rows < surf)
    chk = checker(H, W)
    lay[beer & chk] = (0, 0, 0, 255)
    lay[beer & ~chk] = (255, 255, 255, 255)
    lay[foam] = (255, 255, 255, 255)
    paste(canvas, Image.fromarray(lay, "RGBA"), (gx, gy))
    paste(canvas, L(f"{glass}_outline.png"), (gx, gy))
    if overflow:
        paste(canvas, L(f"{glass}_overflow.png"), (gx, gy))
    else:
        paste(canvas, L(f"{glass}_rim.png"), (gx, gy))

    goal_row = int(round(bot - goal_frac * (bot - top)))
    goal = L("goal_0.png")
    gpos = (gx + W // 2 - goal.width // 2, gy + goal_row - 2)
    anchors["goal"] = gpos
    anchors["goal_row_screen"] = gy + goal_row
    paste(canvas, goal, gpos)

    # arm: fingertip touches glass left side at goal row; base runs down toward counter
    arm = L("bear_arm.png")
    a = np.array(arm)
    op = a[..., 3] > 0
    ys, xs = np.where(op)
    fx = int(xs.max())
    fy = int(np.median(ys[xs == fx]))
    outline_op = np.array(L(f"{glass}_outline.png"))[..., 3] > 0
    glass_left = int(np.where(outline_op[goal_row])[0].min())
    ax = gx + glass_left - 1 - fx
    ay = gy + goal_row - fy
    anchors["arm"] = (ax, ay)
    anchors["arm_fingertip"] = (ax + fx, ay + fy)
    anchors["arm_bottom"] = ay + int(ys.max())
    paste(canvas, arm, (ax, ay))

    # tap: spout tip directly above glass centre
    tap = L("tap_00.png")
    tip = (49.5, 75)
    glass_cx = gx + W / 2
    tx = int(round(glass_cx - tip[0]))
    ty = 28
    anchors["tap"] = (tx, ty)
    spout = (tx + tip[0], ty + tip[1])
    anchors["tap_spout_tip_screen"] = spout

    stream = L("stream.png")
    sx = int(round(glass_cx - stream.width / 2))
    sy0 = int(spout[1]) + 1
    sy1 = gy + foam_top  # down to the foam surface
    # stream behind tap: draw stream first, then tap
    yy = sy0
    strip = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    while yy < sy1:
        strip.alpha_composite(stream, (sx, yy)) if sx >= 0 else None
        yy += stream.height
    # clip stream below sy1
    sa = np.array(strip)
    sa[sy1:, :, 3] = 0
    canvas.alpha_composite(Image.fromarray(sa, "RGBA"))
    anchors["stream"] = (sx, sy0)
    anchors["stream_end_y"] = sy1
    paste(canvas, tap, (tx, ty))

    if hud:
        draw_hud(canvas, "$12", "60")
    anchors["beer_surface_screen"] = gy + surf
    anchors["foam_top_screen"] = gy + foam_top
    return canvas, anchors


def glyph(strip, i):
    return strip.crop((i * 16, 0, i * 16 + 16, 24))


def draw_text(canvas, strip, text, x, y):
    idx = {str(d): d for d in range(10)}
    idx["$"] = 10
    for ch in text:
        canvas.alpha_composite(glyph(strip, idx[ch]), (x, y))
        x += 16
    return x


def draw_hud(canvas, tips="$12", time="60"):
    strip = L("digits.png")
    # TIPS left, TIME right. y centred in 0..27
    y = 2
    draw_text(canvas, strip, tips, 4, y)
    w = 16 * len(time)
    draw_text(canvas, strip, time, 240 - 4 - w, y)
