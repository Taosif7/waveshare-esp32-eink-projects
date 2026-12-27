#!/usr/bin/env python3
"""Batch 3: screens, perfect overlay, wipe frames, digits, layouts."""
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from scipy import ndimage
from process import *

S4 = np.array([[0, 1, 0], [1, 1, 1], [0, 1, 0]], bool)


def screen(name, keep=0.5, shift_y=0, thicken_white=False):
    g = load_gray(os.path.join(RAW, name + ".png"))
    b = threshold(g)
    H, W = b.shape
    # dst = src*scale + shift; shift_y negative moves art up
    scale = 240 / W
    box = (0, -shift_y / scale, W, (240 - shift_y) / scale)
    cov = coverage(b, box, (240, 240))
    # outside the source counts as the black page, not white
    inside = coverage(np.ones_like(b), box, (240, 240)) >= 0.5
    cov = np.where(inside, cov, 1.0)
    d = cov >= keep
    if thicken_white:
        # grow white by one pixel where black is not a thin separator? skip by default
        pass
    d = despeckle(d, max_size=1)
    return d


def perfect_overlay(glass_rect):
    g = load_gray(os.path.join(RAW, "perfect.png"))
    b = threshold(g)
    H, W = b.shape
    # page white connected to border -> transparent; keep black ink and enclosed whites
    sealed = b.copy()
    Hs, Ws = b.shape
    def seal_line(line_black, setter):
        n = len(line_black)
        x = 0
        while x < n:
            if not line_black[x]:
                s0 = x
                while x < n and not line_black[x]:
                    x += 1
                e0 = x - 1
                if s0 > 0 and e0 < n - 1:
                    setter(s0, e0)
            else:
                x += 1
    seal_line(b[-1], lambda s0, e0: sealed.__setitem__((Hs - 1, slice(s0, e0 + 1)), True))
    seal_line(b[0], lambda s0, e0: sealed.__setitem__((0, slice(s0, e0 + 1)), True))
    seal_line(b[:, 0], lambda s0, e0: sealed.__setitem__((slice(s0, e0 + 1), 0), True))
    seal_line(b[:, -1], lambda s0, e0: sealed.__setitem__((slice(s0, e0 + 1), Ws - 1), True))
    page = flood_from_border(~sealed, connectivity8=True)
    opaque_src = ~page
    box = (0, 0, W, H)
    cov_op = coverage(opaque_src, box, (240, 240))
    cov_b = coverage(b, box, (240, 240))
    opaque = cov_op >= 0.5
    black = opaque & (cov_b >= 0.40)
    opaque = remove_small(opaque, 3)
    black &= opaque
    # erase anything overlapping the glass region
    x0, y0, x1, y1 = glass_rect
    erased = int(opaque[y0:y1 + 1, x0:x1 + 1].sum())
    opaque[y0:y1 + 1, x0:x1 + 1] = False
    black[y0:y1 + 1, x0:x1 + 1] = False
    return black, opaque, erased


def wipe_frames():
    g = load_gray(os.path.join(RAW, "wipe_band.png"))
    b = threshold(g)
    H, W = b.shape
    scale = 240 / W
    bh = int(round(H * scale))
    band = coverage(b, (0, 0, W, H), (240, bh)) >= 0.5
    # clean lower part: below the bubbles, force white. Find last row with black in lower half.
    rows_black = np.where(band[bh // 3:].any(1))[0] + bh // 3
    last_black = int(rows_black.max())
    band[last_black + 1:] = False
    # foam edge top: first row from top where a column turns white, min over columns
    edge_tops = []
    for x in range(240):
        ys = np.where(~band[: bh // 2 + 40, x])[0]
        edge_tops.append(int(ys.min()) if len(ys) else 0)
    edge_top = min(edge_tops)
    # content bottom of foam features
    feat_bottom = last_black
    # frame 0: highest foam bump just peeks at bottom -> band row edge_top lands at y=236
    # frame 7: fully white -> feat_bottom lands above y=0
    start = 236 - edge_top
    end = -feat_bottom - 2
    frames = []
    positions = []
    for i in range(8):
        t = i / 7
        e = t * t  # ease-in: slow start, faster later
        off = int(round(start + (end - start) * e))
        positions.append(off)
        fr = np.zeros((240, 240), bool)  # white
        # band row r maps to screen y = r + off
        for r in range(bh):
            y = r + off
            if 0 <= y < 240:
                fr[y] = band[r]
        # above the band (if band starts below top) is black
        if off > 0:
            fr[:off] = True
        if i == 7:
            fr[:] = False
        frames.append(fr)
    info = dict(band_h=bh, edge_top=edge_top, feat_bottom=feat_bottom, offsets=positions,
                last_black=last_black)
    return frames, info


def digits_strip():
    g = load_gray(os.path.join(RAW, "digits.png"))
    white = g >= 128
    black = ~white
    lab, n = ndimage.label(white)
    outers = []
    for i, o in enumerate(ndimage.find_objects(lab)):
        s = int((lab[o] == i + 1).sum())
        w = o[1].stop - o[1].start
        h = o[0].stop - o[0].start
        if s > 2000 and w > 120 and h > 180:
            outers.append((o[1].start, o[0].start, o[1].stop, o[0].stop))
    outers.sort()
    assert len(outers) == 11, outers
    glyphs = []
    for (x0, y0, x1, y1) in outers:
        pad = 4
        sub_black = black[y0 - pad:y1 + pad, x0 - pad:x1 + pad]
        # glyph = black outline + enclosed interior; outer white ring is outside the outline
        # black background surrounds the outer white ring, so fill_holes would swallow the ring.
        # The glyph outline is the black component not connected to the crop border.
        labb, nb = ndimage.label(sub_black, structure=np.ones((3, 3), bool))
        border_ids = set(np.unique(np.concatenate([labb[0], labb[-1], labb[:, 0], labb[:, -1]])).tolist())
        outline_src = sub_black & ~np.isin(labb, list(border_ids))
        sil = ndimage.binary_fill_holes(outline_src)
        glyphs.append(dict(black=sub_black, sil=sil, origin=(x0 - pad, y0 - pad)))
    # consistent scale: fit largest glyph+outline into 14x22
    sizes = []
    for gl in glyphs:
        ys, xs = np.where(gl["sil"])
        sizes.append((xs.max() - xs.min() + 1, ys.max() - ys.min() + 1, xs.min(), ys.min(), xs.max(), ys.max()))
    max_w = max(s[0] for s in sizes)
    max_h = max(s[1] for s in sizes)
    scale = min(14 / max_w, 22 / max_h)
    strip_b = np.zeros((24, 176), bool)
    strip_o = np.zeros((24, 176), bool)
    placed = []
    for i, (gl, sz) in enumerate(zip(glyphs, sizes)):
        gw, gh, bx0, by0, bx1, by1 = sz
        dw = gw * scale
        dh = gh * scale
        # centre in cell, 1px margin -> content area x 1..14, y 1..22
        cell_x = i * 16
        dx = cell_x + 1 + (14 - dw) / 2 - bx0 * scale
        dy = 1 + (22 - dh) / 2 - by0 * scale
        box = (-dx / scale, -dy / scale, (176 - dx) / scale, (24 - dy) / scale)
        sil = coverage(gl["sil"], box, (176, 24)) >= 0.5
        blk = coverage(gl["black"], box, (176, 24)) >= 0.40
        # restrict to this cell
        cell = np.zeros_like(sil)
        cell[:, cell_x:cell_x + 16] = True
        sil &= cell
        blk &= cell & sil
        # enforce 1px black outline around the white glyph: outline = sil pixels adjacent to outside
        outline = sil & ~ndimage.binary_erosion(sil, structure=S8, border_value=0)
        # keep source black details inside (digit holes), but drop thick outline remnants
        holes_black = blk & ndimage.binary_erosion(sil, structure=S8, border_value=0)
        black_out = outline | holes_black
        strip_o |= sil
        strip_b |= black_out
        placed.append(dict(src=sz[:2], dst=(round(dw, 2), round(dh, 2))))
    return strip_b, strip_o, dict(scale=scale, max_src=(max_w, max_h), placed=placed, outers=outers)


if __name__ == "__main__":
    info = {}
    for name, shift in [("menu", 0), ("timesup", 0), ("gameover", 0), ("scores", 0), ("newhigh", -3)]:
        d = screen(name, shift_y=shift)
        save_opaque_1bit(d, os.path.join(OUT, name + ".png"))
        rows = np.where(~d.any(1) == False)[0]
        white_rows = np.where((~d).any(1))[0]
        info[name] = dict(shift_y=shift, white_rows=[int(white_rows.min()), int(white_rows.max())])
    # glass rect from scene anchors, filled later if needed; use pint placement
    glass_rect = (113, 89, 113 + 64 - 1, 89 + 108 - 1)
    b, o, erased = perfect_overlay((999, 999, 999, 999))  # keep bear; glass is drawn over the overlay
    save_sprite_1bit(b, o, os.path.join(OUT, "perfect.png"))
    info["perfect"] = dict(glass_rect=glass_rect, erased_px=erased)
    frames, winfo = wipe_frames()
    for i, fr in enumerate(frames):
        save_opaque_1bit(fr, os.path.join(OUT, f"wipe_{i:02d}.png"))
    info["wipe"] = winfo
    db, do, dinfo = digits_strip()
    save_sprite_1bit(db, do, os.path.join(OUT, "digits.png"))
    info["digits"] = dinfo
    print(json.dumps(info, default=str, indent=1))
