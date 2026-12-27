#!/usr/bin/env python3
"""Batch 1: play_bg, 8 bear moods, bear_arm."""
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from scipy import ndimage
from process import *

os.makedirs(OUT, exist_ok=True)
os.makedirs(PREV, exist_ok=True)

# ------------------------------------------------------------ background
def make_bg(keep=0.38, counter_top_dst=196):
    g = load_gray(os.path.join(RAW, "play_bg.png"))
    black = threshold(g)
    H, W = black.shape
    # detect counter top: first row in lower half where the middle is mostly white
    top = None
    for y in range(H // 2, H):
        if (~black[y, W // 4: 3 * W // 4]).mean() > 0.5:
            top = y
            break
    # last content row before the black bottom border
    rows_white = (~black).sum(1)
    bottom = max(y for y in range(H) if rows_white[y] > 0)
    s = 240.0 / W
    y_off = counter_top_dst - top * s          # source y=0 lands here (negative)
    # source box that maps onto the 240x240 canvas
    src_y0 = -y_off / s
    src_y1 = src_y0 + 240 / s
    dst = downscale_lineart(black, (0, src_y0, W, src_y1), (240, 240), keep=keep)
    # rows below the art's bottom -> extend counter texture by mirroring upwards
    art_bottom_dst = int(np.floor((bottom + 1) * s + y_off))   # first dst row below art
    if art_bottom_dst < 240:
        # continue the grain in the same direction: copy the band just above,
        # skipping 2 rows so the join doesn't duplicate a line
        n = 240 - art_bottom_dst
        dst[art_bottom_dst:] = dst[art_bottom_dst - n - 2: art_bottom_dst - 2]
    dst = despeckle(dst, max_size=1)
    info = dict(counter_top_src=top, art_bottom_src=bottom, scale=s, y_off=y_off,
                counter_top_dst=top * s + y_off, art_bottom_dst=art_bottom_dst)
    return dst, info

# ------------------------------------------------------------ bears
BEARS = ["bear_neutral", "bear_blink", "bear_meh", "bear_good",
         "bear_perfect", "bear_nervous", "bear_nervous2", "bear_rage"]

def detect_cells(black):
    lab, n = ndimage.label(black)
    sizes = ndimage.sum(black, lab, range(1, n + 1))
    cells = []
    for i, o in enumerate(ndimage.find_objects(lab)):
        if sizes[i] > 20000:
            cells.append((o[1].start, o[0].start, o[1].stop, o[0].stop))  # x0,y0,x1,y1
    cells.sort(key=lambda c: (c[1] // 500, c[0]))
    return cells

def bear_cell_masks(black, cell):
    """Return (white_fg, black_features) in cell-local coords."""
    x0, y0, x1, y1 = cell
    c = black[y0:y1, x0:x1]
    bg = flood_from_border(c, connectivity8=False)      # black connected to cell border
    fg = ~bg
    # drop specks / border artifacts that touch top, left or right edge
    lab, n = ndimage.label(fg, structure=S8)
    h, w = c.shape
    for k in range(1, n + 1):
        m = lab == k
        yy, xx = np.where(m)
        side = yy.min() == 0 or xx.min() == 0 or xx.max() == w - 1
        if side and m.sum() < 400:
            fg[m] = False
        elif m.sum() < 4:
            fg[m] = False
    white = fg & ~c
    feats = fg & c
    return white, feats

def make_bears(scale=None, keep_feat=0.40, outline_px=1, pad=2):
    g = load_gray(os.path.join(RAW, "bear_sheet.png"))
    black = threshold(g)
    cells = detect_cells(black)
    assert len(cells) == 8, cells
    masks = [bear_cell_masks(black, c) for c in cells]
    # union bbox of white fg across all frames (cell-local coords)
    ux0 = min(np.where(w)[1].min() for w, f in masks)
    ux1 = max(np.where(w)[1].max() for w, f in masks)
    uy0 = min(np.where(w)[0].min() for w, f in masks)
    # estimate outer outline thickness in source px: inner outline widths
    if scale is None:
        avail = 96 - 2 * pad - 2 * outline_px
        scale = avail / (ux1 - ux0 + 1)
    # placement: union left -> pad+outline ; union top -> pad+outline
    dx = pad + outline_px - ux0 * scale
    dy = pad + outline_px - uy0 * scale
    results = []
    for name, (white, feats) in zip(BEARS, masks):
        fg = white | feats
        # dst pixel centre -> cell coord: (xd + 0.5 - dx)/scale
        box = (-dx / scale, -dy / scale, (96 - dx) / scale, (112 - dy) / scale)
        cov_fg = coverage(fg, box, (96, 112))
        cov_black = coverage(feats, box, (96, 112))
        opaque = cov_fg >= 0.5
        blk = opaque & (cov_black >= keep_feat * np.maximum(cov_fg, 1e-6)) & (cov_black >= 0.25)
        opaque = remove_small(opaque, 3)
        blk = despeckle(blk, region=opaque, max_size=1) & opaque
        ring = outline_ring(opaque, outline_px, skip_bottom=True)
        out_op = opaque | ring
        out_blk = blk | ring
        results.append((name, out_blk, out_op))
    info = dict(cells=cells, union=(int(ux0), int(uy0), int(ux1)), scale=float(scale),
                dx=float(dx), dy=float(dy))
    return results, info

# ------------------------------------------------------------ arm
def make_arm(keep_feat=0.4, outline_px=1):
    g = load_gray(os.path.join(RAW, "bear_arm.png"))
    black = threshold(g)
    H, W = black.shape
    closed = black.copy()
    closed[-1, :] = True                      # close the open bottom so the interior separates
    outside = flood_from_border(~closed, connectivity8=True)
    interior = ~closed & ~outside
    sil = ndimage.binary_fill_holes(interior | black)
    # outline pixels = black pixels adjacent to interior (the strokes), keep them as black features
    feats = black & ndimage.binary_dilation(interior, S8, iterations=1)
    # include the black strokes fully: black pixels within silhouette
    feats = black & sil
    ys, xs = np.where(sil)
    bx0, bx1, by0, by1 = xs.min(), xs.max(), ys.min(), ys.max()
    # fit width 28 incl. regenerated outline, keep aspect, anchor to bottom
    margin = 1  # keep the outline off the left/right canvas edges
    scale = (28 - 2 * outline_px - 2 * margin) / (bx1 - bx0 + 1)
    h_dst = (by1 - by0 + 1) * scale
    dx = outline_px + margin - bx0 * scale
    dy = 72 - h_dst - by1 * scale + by1 * scale  # bottom of silhouette at y=72
    dy = 72 - (by1 + 1) * scale
    box = (-dx / scale, -dy / scale, (28 - dx) / scale, (72 - dy) / scale)
    cov_sil = coverage(sil, box, (28, 72))
    cov_black = coverage(feats, box, (28, 72))
    opaque = cov_sil >= 0.5
    blk = opaque & (cov_black >= keep_feat * np.maximum(cov_sil, 1e-6)) & (cov_black >= 0.25)
    opaque = remove_small(opaque, 3)
    blk = despeckle(blk, region=opaque, max_size=1) & opaque
    ring = outline_ring(opaque, outline_px, skip_bottom=True)
    info = dict(src_bbox=(int(bx0), int(by0), int(bx1), int(by1)), scale=float(scale),
                dx=float(dx), dy=float(dy), h_dst=float(h_dst))
    return blk | ring, opaque | ring, info

if __name__ == "__main__":
    bg, binfo = make_bg()
    save_opaque_1bit(bg, os.path.join(OUT, "play_bg.png"))
    print("bg", binfo)
    bears, info = make_bears(outline_px=2)
    print("bears", info)
    for name, blk, op in bears:
        save_sprite_1bit(blk, op, os.path.join(OUT, name + ".png"))
    arm_b, arm_o, ainfo = make_arm()
    save_sprite_1bit(arm_b, arm_o, os.path.join(OUT, "bear_arm.png"))
    print("arm", ainfo)
