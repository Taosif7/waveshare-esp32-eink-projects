#!/usr/bin/env python3
"""Pack Root Bear Playdate art into a C++ header."""
from __future__ import annotations

import argparse
import zipfile
from pathlib import Path

from playdate_assets import Cell, unpack_pdi, unpack_pdt

IMAGES = {
    "mainMenu": "images/main_menu.pdi",
    "menuBubble1": "images/main_menu_bubble1.pdi",
    "menuBubble2": "images/main_menu_bubble2.pdi",
    "highScoreButton": "images/highscorebutton.pdi",
    "background": "images/background.pdi",
    "counter": "images/counter.pdi",
    "counterItems": "images/counter_items.pdi",
    "label": "images/rootbeerlabel.pdi",
    "arm": "images/bear_arm.pdi",
    "bearNeutral": "images/bears/bear_neutral.pdi",
    "bearBlink": "images/bears/bear_blink.pdi",
    "bearMeh": "images/bears/bear_meh.pdi",
    "bearGood": "images/bears/bear_good.pdi",
    "bearPerfect": "images/bears/bear_perfect.pdi",
    "bearNervous": "images/bears/bear_nervous1.pdi",
    "bearNervous2": "images/bears/bear_nervous2.pdi",
    "bearRage": "images/bears/bear_rage.pdi",
    "pintWhite": "images/glasses/01_def_white.pdi",
    "pintOutline": "images/glasses/01_def_outline.pdi",
    "pintRim": "images/glasses/01_def_rim.pdi",
    "pintOverflow": "images/glasses/01_def_overflow.pdi",
    "highballWhite": "images/glasses/02_hb_white.pdi",
    "highballOutline": "images/glasses/02_hb_outline.pdi",
    "highballRim": "images/glasses/02_hb_rim.pdi",
    "highballOverflow": "images/glasses/02_hb_overflow.pdi",
    "shotWhite": "images/glasses/03_whiskey_white.pdi",
    "shotOutline": "images/glasses/03_whiskey_outline.pdi",
    "shotRim": "images/glasses/03_whiskey_rim.pdi",
    "shotOverflow": "images/glasses/03_whiskey_overflow.pdi",
    "pitcherWhite": "images/glasses/04_pitcher_white.pdi",
    "pitcherOutline": "images/glasses/04_pitcher_outline.pdi",
    "pitcherRim": "images/glasses/04_pitcher_rim.pdi",
    "pitcherOverflow": "images/glasses/04_pitcher_overflow.pdi",
    "perfectPour": "images/perfectpour_screen.pdi",
    "timeUp": "images/timesup_screen.pdi",
    "gameOver": "images/gameover_screen.pdi",
    "newHighScore": "images/new_high_score.pdi",
    "allHighScores": "images/allhighscores.pdi",
    "buttonDefault": "images/button_default.pdi",
    "buttonHighlight": "images/button_highlight.pdi",
}

TABLES = {
    "goal": "images/goal.pdt",
    "crank": "images/crank_frames/crank.pdt",
    "wipe": "images/screen_wipe/transition.pdt",
}


def emit_bytes(name: str, data: bytes) -> str:
    lines = []
    for start in range(0, len(data), 16):
        chunk = ", ".join(f"0x{b:02x}" for b in data[start : start + 16])
        lines.append(f"  {chunk},")
    body = "\n".join(lines) if lines else "  0x00,"
    return f"inline const uint8_t {name}[] PROGMEM = {{\n{body}\n}};\n"


def emit_bitmap(struct_name: str, cell: Cell, bits_name: str, mask_name: str | None) -> str:
    mask_ptr = mask_name if mask_name else "nullptr"
    return (
        f"inline constexpr Bitmap {struct_name} = "
        f"{{{cell.clip_w}, {cell.clip_h}, {cell.stride}, {cell.left}, {cell.top}, "
        f"{cell.canvas_w}, {cell.canvas_h}, {bits_name}, {mask_ptr}}};\n"
    )


def add_cell(out: list[str], name: str, cell: Cell) -> None:
    bits = f"{name}Bits"
    mask = f"{name}Mask" if cell.mask else None
    out.append(emit_bytes(bits, cell.pixels))
    if mask:
        out.append(emit_bytes(mask, cell.mask))
    out.append(emit_bitmap(name, cell, bits, mask))


def main() -> None:
    ap = argparse.ArgumentParser()
    ap.add_argument("archive", type=Path)
    ap.add_argument("output", type=Path)
    args = ap.parse_args()
    z = zipfile.ZipFile(args.archive)
    out = [
        "#pragma once",
        "#include <Arduino.h>",
        "#include <stdint.h>",
        "namespace rootbear_art {",
        "struct Bitmap {",
        "  uint16_t w, h, stride, left, top, canvasW, canvasH;",
        "  const uint8_t *bits;",
        "  const uint8_t *mask;",
        "};",
        "",
    ]
    for name, path in IMAGES.items():
        add_cell(out, name, unpack_pdi(z.read("RootBear.pdx/" + path)))
        out.append("")
    for name, path in TABLES.items():
        frames = unpack_pdt(z.read("RootBear.pdx/" + path))
        for i, cell in enumerate(frames):
            add_cell(out, f"{name}{i}", cell)
        out.append(
            f"inline constexpr Bitmap {name}Frames[] = {{"
            + ", ".join(f"{name}{i}" for i in range(len(frames)))
            + "};"
        )
        out.append(f"inline constexpr uint8_t {name}Count = {len(frames)};")
        out.append("")
    out.append("}  // namespace rootbear_art\n")
    args.output.write_text("\n".join(out))
    print(f"wrote {args.output} ({args.output.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
