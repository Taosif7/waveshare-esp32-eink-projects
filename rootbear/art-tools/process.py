#!/usr/bin/env python3
"""Reusable helpers to turn ChatGPT art into strict 1-bit Root Bear assets.

Run with the venv that has scipy:
  /workspace/rootbear-art/.venv/bin/python tools/process.py
"""
import os
import numpy as np
from PIL import Image
from scipy import ndimage

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
RAW = os.path.join(ROOT, "raw")
OUT = os.path.join(ROOT, "art-src")
PREV = os.path.join(ROOT, "previews")
S8 = np.ones((3, 3), bool)


def load_gray(path):
    return np.array(Image.open(path).convert("L"))


def threshold(gray, t=128):
    """High-res threshold -> bool array, True = black."""
    return gray < t


def save_opaque_1bit(black, path):
    img = np.where(black, 0, 255).astype(np.uint8)
    Image.fromarray(img, "L").save(path, optimize=True)


def save_sprite_1bit(black, opaque, path):
    h, w = black.shape
    rgba = np.zeros((h, w, 4), np.uint8)
    rgba[..., :3] = np.where(black, 0, 255)[..., None]
    rgba[..., 3] = np.where(opaque, 255, 0)
    rgba[~opaque, :3] = 255
    Image.fromarray(rgba, "RGBA").save(path, optimize=True)


def coverage(mask, src_box, dst_size, ss=8):
    """Fraction of `mask` covered by each destination pixel.
    src_box=(x0,y0,x1,y1) source coords (floats ok, outside = 0); dst_size=(w,h).
    Supersampled point sampling so non-integer scales and offsets work."""
    x0, y0, x1, y1 = src_box
    dw, dh = dst_size
    H, W = mask.shape
    fx = (np.arange(dw * ss) + 0.5) / ss * (x1 - x0) / dw + x0
    fy = (np.arange(dh * ss) + 0.5) / ss * (y1 - y0) / dh + y0
    ix = np.floor(fx).astype(int)
    iy = np.floor(fy).astype(int)
    vx = (ix >= 0) & (ix < W)
    vy = (iy >= 0) & (iy < H)
    samp = mask[np.clip(iy, 0, H - 1)][:, np.clip(ix, 0, W - 1)].astype(np.float32)
    samp[~vy, :] = 0
    samp[:, ~vx] = 0
    return samp.reshape(dh, ss, dw, ss).mean(axis=(1, 3))


def remove_small(mask, min_size):
    lab, n = ndimage.label(mask, structure=S8)
    if n == 0:
        return mask
    sizes = ndimage.sum(mask, lab, range(1, n + 1))
    drop = np.isin(lab, [i + 1 for i, s in enumerate(sizes) if s < min_size])
    return mask & ~drop


def despeckle(black, region=None, max_size=1):
    """Flip isolated specks (<= max_size px, 8-connected) of either colour inside region."""
    out = black.copy()
    if region is None:
        region = np.ones_like(black)
    for val in (True, False):
        m = (black == val) & region
        lab, n = ndimage.label(m, structure=S8)
        for k in range(1, n + 1):
            comp = lab == k
            if comp.sum() <= max_size:
                if (ndimage.binary_dilation(comp, S8) & ~region).any():
                    continue
                out[comp] = not val
    return out


def flood_from_border(mask, connectivity8=False):
    lab, n = ndimage.label(mask, structure=S8 if connectivity8 else None)
    border = set(np.unique(np.concatenate([lab[0], lab[-1], lab[:, 0], lab[:, -1]]))) - {0}
    return np.isin(lab, list(border))


def outline_ring(opaque, px=1, skip_bottom=True):
    pad = np.pad(opaque, px, constant_values=False)
    if skip_bottom:
        pad[-px:, :] = pad[-px - 1, :][None, :]
    dil = ndimage.binary_dilation(pad, S8, iterations=px)
    dil = dil[px:-px, px:-px]
    return dil & ~opaque


def nn(img, k):
    return img.resize((img.width * k, img.height * k), Image.NEAREST)


def on_gray(img, gray=128):
    img = img.convert("RGBA")
    bg = Image.new("RGBA", img.size, (gray, gray, gray, 255))
    bg.alpha_composite(img)
    return bg.convert("RGB")


def downscale_lineart(black, src_box, dst_size, keep=0.38, ss=8):
    """Area-average then threshold, biased to keep thin black lines."""
    cov = coverage(black, src_box, dst_size, ss)
    return cov >= keep
