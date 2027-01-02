#!/usr/bin/env python3
"""Extract 1-bit sprites, title layers and the 5x7 font from the HTML reference."""

from __future__ import annotations

import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
JS = ROOT / "reference" / "game.js"
OUT = ROOT / "src" / "assets.h"


def hex_bytes(s: str) -> bytes:
    return bytes.fromhex(s)


def emit_array(name: str, data: bytes) -> str:
    body = ",".join(str(b) for b in data)
    return f"static const uint8_t {name}[] PROGMEM = {{{body}}};\n"


def parse_font(js: str) -> dict[str, list[int]]:
    block = re.search(r"var FONT_SRC=\{(.*?)\};", js, re.S)
    if not block:
        raise SystemExit("FONT_SRC not found")
    font: dict[str, list[int]] = {}
    for m in re.finditer(r"""(?:'((?:\\'|[^'])*)'|"((?:\\"|[^"])*)"):"([^"]+)\"""", block.group(1)):
        ch = m.group(1) if m.group(1) is not None else m.group(2)
        rows = [int(bits, 2) for bits in m.group(3).split()]
        if len(rows) != 7:
            raise SystemExit(f"bad glyph {ch!r}")
        font[ch] = rows
    return font


def parse_hero(js: str) -> list[tuple[int, int, bytes, bytes]]:
    block = re.search(r"var HERO_SPRITES=\[(.*?)\];", js, re.S)
    if not block:
        raise SystemExit("HERO_SPRITES not found")
    frames = []
    for m in re.finditer(
        r"\{w:(\d+),h:(\d+),bmp:hexBytes\('([0-9a-f]+)'\),mask:hexBytes\('([0-9a-f]+)'\)\}",
        block.group(1),
    ):
        w, h = int(m.group(1)), int(m.group(2))
        frames.append((w, h, hex_bytes(m.group(3)), hex_bytes(m.group(4))))
    if len(frames) != 4:
        raise SystemExit(f"expected 4 hero frames, got {len(frames)}")
    return frames


def parse_title(js: str) -> list[tuple[str, int, int, int, int, bytes]]:
    block = re.search(r"var TITLE_LAYERS=\{(.*?)\n\};", js, re.S)
    if not block:
        raise SystemExit("TITLE_LAYERS not found")
    layers = []
    for m in re.finditer(
        r"(\w+):\{x:(-?\d+),y:(-?\d+),w:(\d+),h:(\d+),bmp:hexBytes\('([0-9a-f]+)'\)\}",
        block.group(1),
    ):
        layers.append(
            (
                m.group(1),
                int(m.group(2)),
                int(m.group(3)),
                int(m.group(4)),
                int(m.group(5)),
                hex_bytes(m.group(6)),
            )
        )
    if len(layers) < 10:
        raise SystemExit(f"too few title layers: {len(layers)}")
    return layers


def main() -> None:
    js = JS.read_text()
    font = parse_font(js)
    heroes = parse_hero(js)
    layers = parse_title(js)

    lines = [
        "#pragma once",
        "#include <stdint.h>",
        "#ifdef ARDUINO",
        "#include <Arduino.h>",
        "#else",
        "#ifndef PROGMEM",
        "#define PROGMEM",
        "#endif",
        "#ifndef pgm_read_byte",
        "#define pgm_read_byte(addr) (*(const uint8_t *)(addr))",
        "#endif",
        "#endif",
        "",
        "namespace ba_art {",
        "struct Bitmap { int16_t x, y, w, h, stride; const uint8_t *bits; const uint8_t *mask; };",
        "",
        "static const uint8_t FONT[128][7] PROGMEM = {",
    ]
    for code in range(128):
        ch = chr(code)
        rows = font.get(ch, [0] * 7)
        lines.append("  {" + ",".join(str(v) for v in rows) + "},")
    lines.append("};")
    lines.append("")

    for i, (w, h, bmp, mask) in enumerate(heroes):
        stride = (w + 7) // 8
        if len(bmp) != stride * h or len(mask) != stride * h:
            raise SystemExit(f"hero{i} size mismatch")
        lines.append(emit_array(f"hero{i}Bits", bmp))
        lines.append(emit_array(f"hero{i}Mask", mask))
        lines.append(
            f"static const Bitmap hero{i} = {{0,0,{w},{h},{stride},hero{i}Bits,hero{i}Mask}};"
        )
    lines.append("static const Bitmap *heroFrames[4] = {&hero0,&hero1,&hero2,&hero3};")
    lines.append("")

    for name, x, y, w, h, bmp in layers:
        stride = (w + 7) // 8
        if len(bmp) != stride * h:
            raise SystemExit(f"{name} size mismatch {len(bmp)} != {stride * h}")
        lines.append(emit_array(f"{name}Bits", bmp))
        lines.append(
            f"static const Bitmap {name} = {{{x},{y},{w},{h},{stride},{name}Bits,nullptr}};"
        )
    lines.append("}  // namespace ba_art")
    lines.append("")
    OUT.write_text("\n".join(lines))
    print(f"wrote {OUT} ({OUT.stat().st_size} bytes, {len(layers)} title layers)")


if __name__ == "__main__":
    main()
