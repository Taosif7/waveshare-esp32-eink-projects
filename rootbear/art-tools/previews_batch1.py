#!/usr/bin/env python3
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from PIL import Image, ImageDraw
from process import OUT, PREV, nn, on_gray

names = ["play_bg", "bear_neutral", "bear_blink", "bear_meh", "bear_good", "bear_perfect",
         "bear_nervous", "bear_nervous2", "bear_rage", "bear_arm"]
K = 3
pad = 12
lh = 14
tiles = [(n, nn(on_gray(Image.open(os.path.join(OUT, n + ".png")), 128), K)) for n in names]
# rows: bg | bears 1-4 | bears 5-8 + arm
rows = [tiles[0:1], tiles[1:5], tiles[5:10]]
W = max(sum(t.width for _, t in r) + pad * (len(r) + 1) for r in rows)
H = sum(max(t.height for _, t in r) + lh + pad for r in rows) + pad
c = Image.new("RGB", (W, H), (128, 128, 128))
d = ImageDraw.Draw(c)
y = pad
for r in rows:
    x = pad
    rh = max(t.height for _, t in r)
    for n, t in r:
        d.text((x, y), f"{n} 3x", fill=(20, 20, 20))
        c.paste(t, (x, y + lh))
        x += t.width + pad
    y += rh + lh + pad
c.save(os.path.join(PREV, "batch1_contact.png"))

bg = Image.open(os.path.join(OUT, "play_bg.png")).convert("RGBA")
bear = Image.open(os.path.join(OUT, "bear_neutral.png")).convert("RGBA")
arm = Image.open(os.path.join(OUT, "bear_arm.png")).convert("RGBA")
bg.alpha_composite(bear, (4, 207 - 112 + 1))   # bear bottom row (111) lands on y=207
bg.alpha_composite(arm, (104, 196 - 72 + 1 + 14))  # arm bottom near the counter front
bg.convert("RGB").resize((480, 480), Image.NEAREST).save(os.path.join(PREV, "batch1_scene.png"))
print("previews written")
