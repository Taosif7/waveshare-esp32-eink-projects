#!/usr/bin/env python3
"""Render Root Bear assets and a playfield composite for visual checks."""
from __future__ import annotations

import argparse
import zipfile
from pathlib import Path

from PIL import Image

from playdate_assets import unpack_pdi, unpack_pdt, unpack_pft


def cell_image(cell) -> Image.Image:
    img = Image.new("L", (cell.canvas_w, cell.canvas_h), 255)
    px = img.load()
    for y in range(cell.clip_h):
        for x in range(cell.clip_w):
            byte = cell.pixels[y * cell.stride + (x >> 3)]
            white = (byte & (0x80 >> (x & 7))) != 0
            if cell.mask:
                m = cell.mask[y * cell.stride + (x >> 3)]
                if (m & (0x80 >> (x & 7))) == 0:
                    continue
            px[cell.left + x, cell.top + y] = 255 if white else 0
    return img


def blit(dst: Image.Image, src: Image.Image, cx: int, cy: int, cell) -> None:
    x = cx - cell.canvas_w // 2
    y = cy - cell.canvas_h // 2
    dst.paste(src, (x, y), src.point(lambda v: 0 if v == 255 else 255) if False else None)
    # paste with white as opaque paper; use mask from non-white or full copy
    mask = Image.new("L", src.size, 255)
    if True:
        sp = src.load()
        mp = mask.load()
        # For preview, treat near-white as transparent only if the source cell is masked.
        if cell.masked:
            for yy in range(src.size[1]):
                for xx in range(src.size[0]):
                    mp[xx, yy] = 0 if sp[xx, yy] == 255 and not _in_clip(cell, xx, yy) else 255
                    if cell.masked and not _opaque(cell, xx, yy):
                        mp[xx, yy] = 0
                    else:
                        mp[xx, yy] = 255
        dst.paste(src, (x, y), mask if cell.masked else None)


def _in_clip(cell, x, y) -> bool:
    return cell.left <= x < cell.left + cell.clip_w and cell.top <= y < cell.top + cell.clip_h


def _opaque(cell, x, y) -> bool:
    if not _in_clip(cell, x, y):
        return False
    sx, sy = x - cell.left, y - cell.top
    if not cell.mask:
        return True
    m = cell.mask[sy * cell.stride + (sx >> 3)]
    return (m & (0x80 >> (sx & 7))) != 0


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("archive", type=Path)
    ap.add_argument("outdir", type=Path)
    args = ap.parse_args()
    args.outdir.mkdir(parents=True, exist_ok=True)
    z = zipfile.ZipFile(args.archive)

    def pdi(path: str):
        return unpack_pdi(z.read("RootBear.pdx/" + path))

    names = [
        "images/main_menu.pdi",
        "images/background.pdi",
        "images/bears/bear_neutral.pdi",
        "images/glasses/01_def_white.pdi",
        "images/glasses/01_def_outline.pdi",
        "images/glasses/02_hb_white.pdi",
        "images/glasses/03_whiskey_white.pdi",
        "images/glasses/04_pitcher_white.pdi",
        "images/perfectpour_screen.pdi",
        "images/gameover_screen.pdi",
        "images/timesup_screen.pdi",
    ]
    for name in names:
        cell = pdi(name)
        cell_image(cell).save(args.outdir / (Path(name).stem + ".png"))
        print(
            f"{name}: clip {cell.clip_w}x{cell.clip_h} left/top {cell.left},{cell.top} "
            f"canvas {cell.canvas_w}x{cell.canvas_h} masked={cell.masked}"
        )

    crank = unpack_pdt(z.read("RootBear.pdx/images/crank_frames/crank.pdt"))
    print("crank frames", len(crank), crank[0].canvas_w, crank[0].canvas_h)
    cell_image(crank[0]).save(args.outdir / "crank0.png")
    cell_image(crank[len(crank) // 2]).save(args.outdir / "crankmid.png")
    goal = unpack_pdt(z.read("RootBear.pdx/images/goal.pdt"))
    print("goal frames", len(goal), goal[0].clip_w, goal[0].clip_h, goal[0].canvas_w, goal[0].canvas_h)
    cell_image(goal[0]).resize((goal[0].canvas_w * 4, max(8, goal[0].canvas_h * 8)), Image.NEAREST).save(
        args.outdir / "goal0.png"
    )
    font = unpack_pft(z.read("RootBear.pdx/fonts/font-pedallica-fun-14.pft"))
    print("font glyphs", len(font.glyphs), "size", font.width, font.height, "tracking", font.tracking)
    atlas = Image.new("L", (16 * 12, 8 * 16), 255)
    for i, code in enumerate(sorted(font.glyphs)[:128]):
        g = font.glyphs[code]
        atlas.paste(cell_image(g.cell), ((i % 16) * 12, (i // 16) * 16))
    atlas.save(args.outdir / "font.png")

    scene = cell_image(pdi("images/background.pdi")).convert("L")
    layers = [
        (pdi("images/counter.pdi"), 200, 120),
        (pdi("images/counter_items.pdi"), 200, 120),
        (pdi("images/rootbeerlabel.pdi"), 200, 120),
        (pdi("images/bear_arm.pdi"), 200, 180),
        (pdi("images/bears/bear_neutral.pdi"), 100, 120),
        (pdi("images/glasses/01_def_white.pdi"), 283, 151),
        (pdi("images/glasses/01_def_outline.pdi"), 283, 151),
        (pdi("images/glasses/01_def_rim.pdi"), 283, 151),
        (crank[0], 200, 120),
    ]
    for cell, cx, cy in layers:
        blit(scene, cell_image(cell), cx, cy, cell)
    scene.save(args.outdir / "playfield.png")
    scene.resize((240, 144), Image.BOX).save(args.outdir / "playfield_240.png")
    bg = cell_image(pdi("images/background.pdi"))
    hist = bg.histogram()
    print("background black/white", hist[0], hist[255])
    print("wrote", args.outdir)


if __name__ == "__main__":
    main()
