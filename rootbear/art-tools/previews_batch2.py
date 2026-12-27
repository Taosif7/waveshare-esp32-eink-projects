#!/usr/bin/env python3
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image, ImageDraw
from process import OUT, PREV, nn, on_gray


def L(name):
    return Image.open(os.path.join(OUT, name)).convert("RGBA")


def contact():
    groups = []
    for g in ("pint", "highball", "shot", "pitcher"):
        groups.append([(f"{g}_{k}", f"{g}_{k}.png") for k in ("outline", "fill", "rim", "overflow")])
    items_taps = [(f"tap_{i:02d}", f"tap_{i:02d}.png") for i in range(8)]
    rows = groups + [items_taps, [("stream", "stream.png"), ("goal_0", "goal_0.png"), ("goal_1", "goal_1.png")]]
    k = 3
    pad = 10
    lab = 14
    widths = [sum(L(f).width * k + pad for _, f in r) + pad for r in rows]
    heights = [max(L(f).height for _, f in r) * k + lab + pad for r in rows]
    c = Image.new("RGB", (max(widths), sum(heights) + pad), (128, 128, 128))
    d = ImageDraw.Draw(c)
    y = pad
    for r, h in zip(rows, heights):
        x = pad
        base = y + lab + max(L(f).height for _, f in r) * k  # bottom-align
        for name, f in r:
            im = L(f)
            big = nn(on_gray(im), k)
            if name.startswith("goal"):
                big = nn(on_gray(im), k * 2)  # goals are tiny; show 6x
            c.paste(big, (x, base - big.height))
            d.text((x, y), name, fill=(0, 0, 0))
            x += im.width * k + pad
        y += h
    c.save(os.path.join(PREV, "batch2_contact.png"))


def scene():
    bg = Image.open(os.path.join(OUT, "play_bg.png")).convert("RGBA")
    canvas = bg.copy()
    anchors = {}
    bear = L("bear_neutral.png")
    anchors["bear"] = (4, 207 - bear.height + 1)
    canvas.alpha_composite(bear, anchors["bear"])

    pint_o = L("pint_outline.png")
    W, H = pint_o.size
    gx = 120 - W // 2
    gy = 196 - H + 1  # bottom row on counter top y=196
    anchors["glass"] = (gx, gy)
    masks = json.load(open(os.path.join(OUT, "glass_masks.json")))["pint"]
    fill = np.array(L("pint_fill.png"))[..., 3] > 0
    top, bot = masks["interior_top"], masks["interior_bottom"]
    # half full: liquid surface at 50% of interior height
    surf = int(round(bot - 0.5 * (bot - top)))
    foam_top = surf - 6
    lay = np.zeros((H, W, 4), np.uint8)
    lay[..., :3] = 255
    beer = fill.copy(); beer[:surf] = False
    foam = fill.copy(); foam[:foam_top] = False; foam[surf:] = False
    lay[fill] = (255, 255, 255, 255)  # empty glass interior is white
    lay[beer] = (0, 0, 0, 255)
    lay[foam] = (255, 255, 255, 255)
    canvas.alpha_composite(Image.fromarray(lay, "RGBA"), (gx, gy))
    canvas.alpha_composite(pint_o, (gx, gy))
    # goal at ~70% height (from bottom) of interior
    goal_y = int(round(bot - 0.70 * (bot - top)))
    goal = L("goal_0.png")
    anchors["goal"] = (gx + W // 2 - goal.width // 2, gy + goal_y - 2)
    canvas.alpha_composite(goal, anchors["goal"])
    # arm left of glass, finger pointing at goal line
    arm = L("bear_arm.png")
    a = np.array(arm)
    # finger row: topmost opaque rows -> fingertip is rightmost
    op = a[..., 3] > 0
    ys, xs = np.where(op)
    # fingertip: rightmost opaque pixel
    fx = xs.max(); fy = int(np.median(ys[xs == fx]))
    ax = gx - 4 - fx
    ay = gy + goal_y - fy
    anchors["arm"] = (int(ax), int(ay))
    anchors["arm_fingertip"] = (int(ax + fx), int(ay + fy))
    canvas.alpha_composite(arm, anchors["arm"])
    # tap upper right, spout over glass centre
    tap = L("tap_00.png")
    tip = (49.5, 75)
    tx = int(round(gx + W / 2 - tip[0]))
    ty = 30
    anchors["tap"] = (tx, ty)
    spout = (tx + tip[0], ty + tip[1])
    anchors["tap_spout_tip_screen"] = spout
    # stream from just below spout to the liquid surface
    stream = L("stream.png")
    sx = int(round(spout[0] - stream.width / 2))
    sy0 = int(spout[1]) + 1
    sy1 = gy + surf  # into the glass down to beer surface
    yy = sy0
    while yy < sy1:
        canvas.alpha_composite(stream, (sx, yy))
        yy += stream.height
    # crop stream overflow below sy1: redraw glass contents? stream drawn over; clip by re-compositing nothing
    anchors["stream"] = (sx, sy0)
    anchors["stream_end_y"] = sy1
    canvas.alpha_composite(tap, (tx, ty))
    nn(canvas.convert("RGB"), 2).save(os.path.join(PREV, "batch2_scene.png"))
    return anchors


if __name__ == "__main__":
    contact()
    print(json.dumps(scene(), default=str))
