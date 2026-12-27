#!/usr/bin/env python3
"""Batch 2: glasses (4 layers x 4), overflow, tap frames, stream, goal line."""
import os, sys, json
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import numpy as np
from PIL import Image
from scipy import ndimage
from process import *

os.makedirs(OUT, exist_ok=True)
os.makedirs(PREV, exist_ok=True)
S4 = ndimage.generate_binary_structure(2, 1)


def silhouette(black):
    """Pixels enclosed by the outer outline (outline included)."""
    return ~flood_from_border(~black, connectivity8=True)


def enclosed_white(black):
    """White components not connected to the image border."""
    w = ~black
    lab, n = ndimage.label(w, structure=S4)
    border = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]])).tolist()) - {0}
    return lab, n, border


def src_box_for(scale, dx, dy, size):
    """Source box (in source coords) that maps onto a dst canvas of `size`=(w,h)
    under dst = src*scale + (dx,dy)."""
    w, h = size
    return (-dx / scale, -dy / scale, (w - dx) / scale, (h - dy) / scale)


def bbox(mask):
    ys, xs = np.where(mask)
    return int(xs.min()), int(ys.min()), int(xs.max()), int(ys.max())


# ------------------------------------------------------------ glasses
GLASSES = {
    # name: canvas
    "pint": (64, 108),
    "highball": (52, 120),
    "shot": (56, 72),
    "pitcher": (72, 120),
}
OV_SHIFT = {  # overflow coords = glasses coords + (dx, dy)
    "pint": (-2, 6), "highball": (-2, 6), "shot": (2, 7), "pitcher": (-10, 4),
}


def glass_components(black):
    lab, n = ndimage.label(black, structure=S8)
    sizes = ndimage.sum(black, lab, range(1, n + 1))
    comps = []
    for i, o in enumerate(ndimage.find_objects(lab)):
        if sizes[i] > 5000:
            comps.append((o[1].start, o[0].start, o[1].stop, o[0].stop))
    comps.sort(key=lambda c: c[0])
    return comps


def glass_masks(G, comp):
    """Return dict of full-sheet masks for one glass."""
    x0, y0, x1, y1 = comp
    pad = 6
    sub = np.zeros_like(G)
    sub[y0 - pad:y1 + pad, x0 - pad:x1 + pad] = True
    outline = G & sub
    sil = silhouette(outline) & sub if True else None
    # silhouette(): flood from border; restrict to window
    win = outline[y0 - pad:y1 + pad, x0 - pad:x1 + pad]
    silw = ~flood_from_border(~win, connectivity8=True)
    sil = np.zeros_like(G)
    sil[y0 - pad:y1 + pad, x0 - pad:x1 + pad] = silw
    lab, n, border = enclosed_white(outline | ~sub)
    holes = []
    for i in range(1, n + 1):
        if i in border:
            continue
        m = lab == i
        if m.sum() < 200 or not (m & sil).any():
            continue  # skip the white page around the glass inside the window
        holes.append(m)
    holes.sort(key=lambda m: np.where(m)[0].min())
    rim_hole = holes[0]
    interior = sil & ~outline
    fill = sil & ~outline | rim_hole  # interior white incl rim opening
    fill = (sil & ~outline)
    # rim ring: every outline pixel from the top of the glass down to the bottom of
    # the front lip (the lip is the outline band just under the rim opening)
    lip_bottom = np.where(rim_hole)[0].max()
    band = outline & ndimage.binary_dilation(rim_hole, S8, iterations=45)
    below = band.copy()
    below[:lip_bottom + 1] = False
    if below.any():
        lip_bottom = np.where(below)[0].max()
    rows = np.arange(G.shape[0])[:, None]
    rim = outline & (rows <= lip_bottom)
    rx0, _, rx1, _ = bbox(rim_hole)
    cols = np.arange(G.shape[1])[None, :]
    rim &= (cols >= rx0 - 45) & (cols <= rx1 + 45)
    # solid fill: everything inside the outer outline (interior white, rim opening,
    # and the front-lip line between them), so the mask is solid with no gap
    outer = outline & ndimage.binary_dilation(~sil, S8)
    # solid fill: everything inside the OUTER outline (interior white, rim opening and
    # the front-lip line), minus the pitcher handle (its hole + the handle outline)
    fill = sil & ~outer
    handle = [m for m in holes if m is not rim_hole and m.sum() < 0.5 * max(h.sum() for h in holes)]
    for hh in handle:
        body = max(holes, key=lambda m: m.sum())
        d_handle = ndimage.distance_transform_edt(~hh)
        d_body = ndimage.distance_transform_edt(~body)
        handle_region = hh | (outline & (d_handle < d_body))
        fill &= ~handle_region
    return dict(outline=outline, sil=sil, fill=fill, rim=rim, rim_hole=rim_hole,
                lip_bottom=int(lip_bottom), holes=len(holes))


def overflow_foam(O, name, gm):
    """Foam (white blobs + black outlines) from overflow sheet, in glasses-sheet coords."""
    dx, dy = OV_SHIFT[name]
    lab, n, border = enclosed_white(O)
    best = None
    for i in range(1, n + 1):
        if i in border:
            continue
        m = lab == i
        s = m.sum()
        if s < 5000:
            continue
        cx = np.where(m)[1].mean() - dx
        gx0, _, gx1, _ = bbox(gm["sil"])
        if gx0 - 60 <= cx <= gx1 + 60 and (best is None or np.where(m)[0].min() < best[0]):
            best = (np.where(m)[0].min(), m)
    foam_w = best[1]
    # black outline around foam: black pixels within ~outline thickness of foam white,
    # restricted to the foam's vertical extent (above lowest foam pixel + outline)
    thick = 30
    near = ndimage.binary_dilation(foam_w, S8, iterations=thick) & O
    # remove black pixels that belong to glass outline far below foam? keep those adjacent
    foam = foam_w | near
    # black marks inside foam (enclosed by foam white)
    filled = ndimage.binary_fill_holes(foam_w)
    foam |= filled & O
    # shift into glasses coords: glasses(x,y) = overflow(x+dx, y+dy)
    out = np.zeros_like(O)
    H, W = O.shape
    ys, xs = np.where(foam)
    yy, xx = ys - dy, xs - dx
    ok = (yy >= 0) & (yy < H) & (xx >= 0) & (xx < W)
    out[yy[ok], xx[ok]] = True
    fw = np.zeros_like(O)
    ys, xs = np.where(foam_w)
    yy, xx = ys - dy, xs - dx
    ok = (yy >= 0) & (yy < H) & (xx >= 0) & (xx < W)
    fw[yy[ok], xx[ok]] = True
    return out, fw


def make_glasses(pint_w=62):
    G = threshold(load_gray(os.path.join(RAW, "glasses_sheet.png")))
    O = threshold(load_gray(os.path.join(RAW, "overflow_sheet.png")))
    comps = glass_components(G)
    assert len(comps) == 4, comps
    names = list(GLASSES)
    masks = {n: glass_masks(G, c) for n, c in zip(names, comps)}
    sizes = {n: (bbox(masks[n]["sil"])[2] - bbox(masks[n]["sil"])[0] + 1,
                 bbox(masks[n]["sil"])[3] - bbox(masks[n]["sil"])[1] + 1) for n in names}
    common = pint_w / sizes["pint"][0]
    scales = {}
    for n in names:
        cw, ch = GLASSES[n]
        w, h = sizes[n]
        scales[n] = min(common, cw / w, ch / h)
    results = {}
    info = {"components": dict(zip(names, comps)), "src_sizes": sizes, "common_scale": common,
            "scales": scales, "place": {}}
    for n in names:
        cw, ch = GLASSES[n]
        s = scales[n]
        gm = masks[n]
        bx0, by0, bx1, by1 = bbox(gm["sil"])
        dx = (cw - (bx1 - bx0 + 1) * s) / 2 - bx0 * s
        dy = ch - (by1 + 1) * s
        box = src_box_for(s, dx, dy, (cw, ch))
        info["place"][n] = dict(scale=s, dx=dx, dy=dy, src_bbox=(bx0, by0, bx1, by1))
        sil_c = coverage(gm["sil"], box, (cw, ch))
        out_c = coverage(gm["outline"], box, (cw, ch))
        fill_c = coverage(gm["fill"], box, (cw, ch))
        rim_c = coverage(gm["rim"], box, (cw, ch))
        sil = sil_c >= 0.5
        outline = (out_c >= 0.35) & sil
        outer_dst = outline & ndimage.binary_dilation(~sil, S8, border_value=1)  # canvas edge counts as outside
        fill = (fill_c >= 0.5) & ~outer_dst   # keep the front-lip line inside the mask
        # fill should be solid: close small gaps
        rim = (rim_c >= 0.35) & sil
        fill &= sil
        foam, foam_w = overflow_foam(O, n, gm)
        foam_c = coverage(foam, box, (cw, ch))
        foam_wc = coverage(foam_w, box, (cw, ch))
        foam_op = foam_c >= 0.45
        foam_blk = foam_op & (foam_wc < 0.5)
        # White ink strokes with a 1px black edge on both sides, same stroke footprint.
        outline_w = stroke_core(outline)
        rim_w = stroke_core(rim)
        foam_w_dst, foam_op_dst, foam_blk_dst = overflow_clean(O, n, gm, box, (cw, ch), s)
        results[n] = dict(outline=(~outline_w & outline, outline), fill=(np.zeros_like(fill), fill),
                          rim=(~rim_w & rim, rim), overflow=(foam_blk_dst, foam_op_dst), sil=sil)
        info.setdefault("foam", {})
        # clipping check: foam above canvas
        top_src = by0
        fy = np.where(foam)[0].min()
        top_dst = fy * s + dy
        info.setdefault("foam", {})[n] = dict(foam_top_dst=float(top_dst),
                                             clipped_rows=float(max(0, -top_dst)),
                                             glass_top_dst=float(by0 * s + dy))
    return results, info



S4 = np.array([[0, 1, 0], [1, 1, 1], [0, 1, 0]], bool)
FOAM_ID = {"pint": 4, "highball": 3, "shot": 9, "pitcher": 2}


def stroke_core(stroke):
    """White core of a stroke: stroke pixels whose 4-neighbours are all stroke.
    The remaining stroke pixels are the 1px black edge on both sides."""
    return ndimage.binary_erosion(stroke, structure=S4, border_value=0)


def overflow_clean(O, name, gm, box, size, scale):
    """Foam crown + drips from overflow_sheet, registered by the lower-glass alignment.
    Uses only the enclosed white foam shape, then draws a clean 1px black outline."""
    w = ~O
    lab, n = ndimage.label(w)
    m = lab == FOAM_ID[name]
    sx, sy = OV_SHIFT[name]
    mm = np.zeros_like(O)
    ys, xs = np.where(m)
    yy, xx = ys - sy, xs - sx
    ok = (yy >= 0) & (yy < O.shape[0]) & (xx >= 0) & (xx < O.shape[1])
    mm[yy[ok], xx[ok]] = True
    fw = coverage(mm, box, size) >= 0.5
    fw = remove_small(fw, 3)
    # fill tiny holes inside foam
    fw = ndimage.binary_fill_holes(fw)
    outl = ndimage.binary_dilation(fw, S8) & ~fw
    op = fw | outl
    return fw, op, outl

# ------------------------------------------------------------ tap
def make_taps(size=(84, 80), keep_feat=0.40, static_from=60):
    T = threshold(load_gray(os.path.join(RAW, "tap_sheet.png")))
    lab, n = ndimage.label(T, structure=S8)
    sizes = ndimage.sum(T, lab, range(1, n + 1))
    frames = []
    for i, o in enumerate(ndimage.find_objects(lab)):
        if sizes[i] > 5000:
            frames.append((o[1].start, o[0].start, o[1].stop, o[0].stop))
    frames.sort(key=lambda c: (c[1] // 450, c[0]))
    assert len(frames) == 8, frames
    # bracket reference per frame: right edge x1 and bracket top (top of the rightmost column)
    refs = []
    for (x0, y0, x1, y1) in frames:
        ys = np.where(T[y0:y1, x1 - 2])[0] + y0
        refs.append((x1, int(ys.min())))
    # union extent relative to bracket reference
    left = min(f[0] - r[0] for f, r in zip(frames, refs))
    top = min(f[1] - r[1] for f, r in zip(frames, refs))
    bot = max(f[3] - 1 - r[1] for f, r in zip(frames, refs))
    W, H = size
    s = min(W / (-left), (H - 2) / (bot - top + 1))
    # bracket right edge on canvas right edge; vertically centre the union
    uh = (bot - top + 1) * s
    y_top = (H - uh) / 2
    outs = []
    for (x0, y0, x1, y1), (rx, ry) in zip(frames, refs):
        # dst = (src - ref) * s + offset
        ox = W - 0 * s  # right edge x1 maps to W
        dx = W - rx * s
        dy = y_top - (top + ry) * s
        box = src_box_for(s, dx, dy, size)
        sil_src = np.zeros_like(T)
        pad = 4
        win = T[y0 - pad:y1 + pad, x0 - pad:x1 + pad]
        silw = ~flood_from_border(~win, connectivity8=True)
        sil_src[y0 - pad:y1 + pad, x0 - pad:x1 + pad] = silw
        feats = T & sil_src
        cov_sil = coverage(sil_src, box, size)
        cov_black = coverage(feats, box, size)
        opaque = cov_sil >= 0.5
        blk = opaque & (cov_black >= keep_feat * np.maximum(cov_sil, 1e-6)) & (cov_black >= 0.25)
        opaque = remove_small(opaque, 3)
        blk = despeckle(blk, region=opaque, max_size=1) & opaque
        # thin white gaps inside: fine
        outs.append((blk, opaque))
    # The source frames redraw the bracket/body with small differences; stamp the
    # static part (body right of the handle joint, collar, bracket) from frame 0.
    for i in range(1, len(outs)):
        for arr in (0, 1):
            outs[i][arr][:, static_from:] = outs[0][arr][:, static_from:]
    # spout tip: bottom of the spout on frame 0 (spout is the lowest part, left half)
    b0, o0 = outs[0]
    ys, xs = np.where(o0[:, :60])
    yb = ys.max()
    tip_xs = xs[ys >= yb - 1]
    tip = (float((tip_xs.min() + tip_xs.max()) / 2), int(yb))
    info = dict(frames=frames, refs=refs, scale=s, left=left, top=top, bot=bot, y_top=y_top,
                static_from=static_from, spout_tip=tip)
    return outs, info


# ------------------------------------------------------------ stream
def make_stream(size=(12, 64), keep=0.40, span=None):
    S = threshold(load_gray(os.path.join(RAW, "stream.png")))
    # white edge stripes connect to the page at the top/bottom ends, so fill each row
    # between its outermost black pixels instead of flood-filling
    sil_all = np.zeros_like(S)
    for y in range(S.shape[0]):
        xs = np.where(S[y])[0]
        if len(xs):
            sil_all[y, xs.min():xs.max() + 1] = True
    x0, y0, x1, y1 = bbox(sil_all)
    W, H = size
    sx = W / (x1 - x0 + 1)
    # vertical span [ya, yb): chosen so the row after the end continues into the
    # start row (checked on 12-col downsampled rows + edge positions)
    ya, yb = span if span is not None else (378, 1980)
    d = float(np.abs(S[ya, x0:x1 + 1].astype(int) - S[yb - 1, x0:x1 + 1].astype(int)).mean())
    box = (x0, ya, x1 + 1, yb)
    sil = coverage(sil_all, box, size) >= 0.5
    blk = sil & (coverage(S & sil_all, box, size) >= keep)
    blk = despeckle(blk, region=sil, max_size=1) & sil
    # seam: make last rows continue into first rows -> copy row 0 pattern to last row
    seam_before = int((blk[0] != blk[-1]).sum()), int((sil[0] != sil[-1]).sum())
    info = dict(src_bbox=(x0, y0, x1, y1), span=(ya, yb), seam_row_diff=float(d), scale_x=sx,
                seam_mismatch_before=seam_before)
    return blk, sil, info


# ------------------------------------------------------------ goal line
def make_goals(size=(64, 5)):
    W, H = size
    outs = []
    for shift in (0, 2):
        black = np.zeros((H, W), bool)
        opaque = np.zeros((H, W), bool)
        for x in range(-8, W + 8):
            if (x - shift) % 8 < 4:  # dash columns
                for xx in (x,):
                    if 0 <= xx < W:
                        black[1:4, xx] = True
        dashes = black.copy()
        border = ndimage.binary_dilation(dashes, S8) & ~dashes
        opaque = dashes | border
        outs.append((black, opaque))
    return outs


def to_rgba(black, opaque):
    h, w = black.shape
    rgba = np.zeros((h, w, 4), np.uint8)
    rgba[..., :3] = np.where(black, 0, 255)[..., None]
    rgba[..., 3] = np.where(opaque, 255, 0)
    rgba[~opaque, :3] = 255
    return Image.fromarray(rgba, "RGBA")


def glass_mask_json(results):
    out = {}
    for n, r in results.items():
        _, fill = r["fill"]
        _, rim = r["rim"]
        h, w = fill.shape
        rows = []
        for y in range(h):
            xs = np.where(fill[y])[0]
            rows.append(None if len(xs) == 0 else [int(xs.min()), int(xs.max())])
        ys = [y for y in range(h) if rows[y] is not None]
        rys = np.where(rim.any(1))[0]
        # rim centre: middle of the rim opening ~ between rim top and lip bottom;
        # use midpoint of rim layer extent
        out[n] = dict(canvas=[w, h], interior_top=int(ys[0]), interior_bottom=int(ys[-1]),
                      rim_top=int(rys.min()), rim_bottom=int(rys.max()),
                      rim_center_y=float((rys.min() + rys.max()) / 2),
                      rows=rows)
    return out


if __name__ == "__main__":
    res, ginfo = make_glasses()
    for n, r in res.items():
        for L in ("outline", "fill", "rim", "overflow"):
            b, o = r[L]
            save_sprite_1bit(b, o, os.path.join(OUT, f"{n}_{L}.png"))
    mj = glass_mask_json(res)
    with open(os.path.join(OUT, "glass_masks.json"), "w") as f:
        json.dump(mj, f, indent=1)
    print("glasses", json.dumps({k: v for k, v in ginfo.items()}, default=str))
    taps, tinfo = make_taps()
    for i, (b, o) in enumerate(taps):
        save_sprite_1bit(b, o, os.path.join(OUT, f"tap_{i:02d}.png"))
    print("taps", tinfo)
    b, o, sinfo = make_stream()
    b[-1] = b[0]
    o[-1] = o[0]
    save_sprite_1bit(b, o, os.path.join(OUT, "stream.png"))
    print("stream", sinfo)
    for i, (b, o) in enumerate(make_goals()):
        save_sprite_1bit(b, o, os.path.join(OUT, f"goal_{i}.png"))
    print("masks", json.dumps({k: {kk: vv for kk, vv in v.items() if kk != "rows"} for k, v in mj.items()}))
