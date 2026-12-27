#!/usr/bin/env python3
"""Rebuild the 8 bear mood sprites from raw/bear_sheet_v2.png at the OLD bear size.

If raw/bear_nervous2_v3.png exists, bear_nervous2 comes from that single-bear
image instead. Its scale is normalised to the sheet by matching the ear-to-ear
span against neutral, so the stretched pose stays taller than neutral.

The shared scale matches the old neutral's outer ear-to-ear width (82 px,
including the 2 px outline). All 8 sprites share one canvas, sized to fit every
pose plus the 2 px outline and a 1 px margin, with the width rounded up to a
multiple of 8. The body bottom sits on the canvas bottom.

The screen anchor is written to art-src/bear_anchor.json. scene.py reads it.
The anchor puts the body bottom on screen y=207 and neutral's head centre at
the same screen x as the old neutral (screen x=38.5, old anchor x=-6).

Run: /workspace/rootbear-art/.venv/bin/python tools/bear_v2.py
"""
import os, sys, json, math
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from scipy import ndimage
from process import *

NAMES = ["neutral", "blink", "meh", "good", "perfect", "nervous", "nervous2", "rage"]
OUTLINE = 2
MARGIN = 1
OLD_ANCHOR_X = -6
SCREEN_BOTTOM = 207  # bottom row of the bear on screen
OLD_DIR = os.path.join(ROOT, "art-src-old-bears")


def white_mask(path):
    return ~threshold(load_gray(path))


def group_sheet(w, dilate=12):
    dil = ndimage.binary_dilation(w, S8, iterations=dilate)
    lab, n = ndimage.label(dil, S8)
    sizes = ndimage.sum(dil, lab, range(1, n + 1))
    groups = []
    for i, s in enumerate(sizes):
        if s < 500:
            continue
        ys, xs = np.where((lab == i + 1) & w)
        groups.append((int(ys.min()) // 400, int(xs.min()), i + 1))
    groups.sort()
    if len(groups) != 8:
        raise SystemExit(f"expected 8 bears, found {len(groups)}")
    return lab, {name: gid for name, (_, _, gid) in zip(NAMES, groups)}


def silhouette_and_features(w, region):
    """White drawing plus enclosed black features. Open gaps stay outside."""
    ww = w & region
    closed = ndimage.binary_closing(ww, S8, iterations=1)
    sil = ndimage.binary_fill_holes(closed)
    sil |= ww
    feats = sil & ~w
    return sil, feats


def ear_span(mask, frac=0.30):
    ys, xs = np.where(mask)
    y0, y1 = int(ys.min()), int(ys.max())
    band = mask[y0:y0 + max(8, int(frac * (y1 - y0 + 1)))]
    lab, n = ndimage.label(band, S8)
    keep = np.zeros_like(band)
    for i in range(1, n + 1):
        if (lab == i).sum() >= 20:
            keep |= lab == i
    xx = np.where(keep)[1]
    return int(xx.min()), int(xx.max()), int(xx.max() - xx.min() + 1)


def base_center(sil):
    ys, xs = np.where(sil)
    y1 = int(ys.max())
    band = sil[max(0, y1 - 20):y1 + 1]
    bx = np.where(band.any(0))[0]
    return (bx.min() + bx.max()) / 2.0, y1


def render(sil, feats, scale, src_anchor_x, dst_anchor_x, cw, ch):
    """Map source so src_anchor_x -> dst_anchor_x and silhouette bottom -> canvas bottom."""
    ys, xs = np.where(sil)
    y1 = int(ys.max())
    dx = dst_anchor_x - src_anchor_x * scale
    dy = ch - (y1 + 1) * scale
    box = (-dx / scale, -dy / scale, (cw - dx) / scale, (ch - dy) / scale)
    cov_sil = coverage(sil, box, (cw, ch))
    cov_blk = coverage(feats, box, (cw, ch))
    opaque = cov_sil >= 0.5
    blk = opaque & (cov_blk >= 0.40 * np.maximum(cov_sil, 1e-6)) & (cov_blk >= 0.22)
    opaque = remove_small(opaque, 3)
    blk = despeckle(blk, region=opaque, max_size=1) & opaque
    ring = outline_ring(opaque, OUTLINE, skip_bottom=True)
    return blk | ring, opaque | ring


def old_neutral_metrics():
    old = np.array(Image.open(os.path.join(OLD_DIR, "bear_neutral.png")))
    op = old[..., 3] > 0
    ys, xs = np.where(op)
    y0 = int(ys.min())
    h = int(ys.max()) - y0 + 1
    band = op[y0:y0 + int(0.30 * h)]
    xx = np.where(band.any(0))[0]
    ear = (int(xx.min()), int(xx.max()), int(xx.max() - xx.min() + 1))
    head_cx = (xx.min() + xx.max()) / 2.0
    body_w = int(xs.max() - xs.min() + 1)
    return dict(ear=ear, head_cx=float(head_cx), body_w=body_w,
                head_screen_cx=OLD_ANCHOR_X + float(head_cx), size=list(old.shape[::-1]))


def load_bears():
    sheet = white_mask(os.path.join(RAW, "bear_sheet_v2.png"))
    lab, gids = group_sheet(sheet)
    bears = {}
    for name in NAMES:
        sil, feats = silhouette_and_features(sheet, lab == gids[name])
        bears[name] = dict(sil=sil, feats=feats, src="sheet", unit=1.0)
    v3_path = os.path.join(RAW, "bear_nervous2_v3.png")
    if os.path.exists(v3_path):
        v3 = white_mask(v3_path)
        dil = ndimage.binary_dilation(v3, S8, iterations=16)
        l2, n2 = ndimage.label(dil, S8)
        sizes = ndimage.sum(dil, l2, range(1, n2 + 1))
        gid = int(np.argmax(sizes)) + 1
        sil, feats = silhouette_and_features(v3, l2 == gid)
        n_span = ear_span(bears["neutral"]["sil"])[2]
        v_span = ear_span(sil, frac=0.18)[2]
        ratio = n_span / v_span
        bears["nervous2"] = dict(sil=sil, feats=feats, src="v3", unit=ratio)
        v3_info = dict(used=True, neutral_ear_span=n_span, v3_ear_span=v_span,
                       v3_to_sheet=ratio)
    else:
        v3_info = dict(used=False)
    return bears, v3_info


def main():
    bears, v3_info = load_bears()
    old = old_neutral_metrics()

    # Match old neutral outer ear-to-ear width: silhouette span * scale + 2*outline.
    src_ear = ear_span(bears["neutral"]["sil"])[2]
    scale = (old["ear"][2] - 2 * OUTLINE) / src_ear

    # Extents relative to each pose's base centre, in destination pixels.
    ext = {}
    for name, b in bears.items():
        sil = b["sil"]
        eff = scale * b["unit"]
        ys, xs = np.where(sil)
        cx, y1 = base_center(sil)
        ext[name] = dict(
            left=(xs.min() - cx) * eff,
            right=(xs.max() + 1 - cx) * eff,
            height=(y1 - ys.min() + 1) * eff,
            cx=cx,
        )

    left_ext = min(e["left"] for e in ext.values()) - OUTLINE
    right_ext = max(e["right"] for e in ext.values()) + OUTLINE
    tallest = max(e["height"] for e in ext.values())

    content_w = right_ext - left_ext
    cw = int(math.ceil((content_w + 2 * MARGIN) / 8.0) * 8)
    ch = int(math.ceil(tallest + OUTLINE + MARGIN))

    # Centre the union horizontally, then distribute the rounding slack.
    slack = cw - (content_w + 2 * MARGIN)
    dst_base = MARGIN + slack / 2.0 - left_ext

    rendered = {}
    for name, b in bears.items():
        eff = scale * b["unit"]
        rendered[name] = render(b["sil"], b["feats"], eff, ext[name]["cx"], dst_base, cw, ch)

    # Neutral head centre in the new canvas, measured on the rendered sprite.
    nb, nop = rendered["neutral"]
    ys, xs = np.where(nop)
    y0 = int(ys.min())
    h = int(ys.max()) - y0 + 1
    band = nop[y0:y0 + int(0.30 * h)]
    xx = np.where(band.any(0))[0]
    new_head_cx = (xx.min() + xx.max()) / 2.0
    anchor_x = int(round(old["head_screen_cx"] - new_head_cx))
    anchor_y = SCREEN_BOTTOM - ch + 1

    os.makedirs(OUT, exist_ok=True)
    placements = {}
    for name, (blk, op) in rendered.items():
        save_sprite_1bit(blk, op, os.path.join(OUT, f"bear_{name}.png"))
        ys, xs = np.where(op)
        placements[name] = dict(
            src=bears[name]["src"],
            bbox=[int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())],
            screen_bbox=[int(xs.min()) + anchor_x, int(ys.min()) + anchor_y,
                         int(xs.max()) + anchor_x, int(ys.max()) + anchor_y],
        )

    anchor = dict(x=anchor_x, y=anchor_y, w=cw, h=ch,
                  neutral_head_cx_canvas=float(new_head_cx),
                  neutral_head_cx_screen=float(anchor_x + new_head_cx),
                  old_neutral_head_cx_screen=old["head_screen_cx"])
    with open(os.path.join(OUT, "bear_anchor.json"), "w") as f:
        json.dump(anchor, f, indent=2)

    report = dict(scale=scale, src_neutral_ear_span=src_ear, old=old,
                  canvas=[cw, ch], dst_base=dst_base, anchor=anchor,
                  v3=v3_info, placements=placements,
                  nervous2_source=bears["nervous2"]["src"])
    print(json.dumps(report, indent=2))
    return report


if __name__ == "__main__":
    main()
