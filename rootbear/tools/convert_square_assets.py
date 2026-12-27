#!/usr/bin/env python3
"""Pack the 240x240 Root Bear art-src PNGs into src/assets.h."""
from __future__ import annotations

import argparse
import json
import re
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
ART = ROOT / "art-src"

OPAQUE_SCREENS = (
    ("playBg", "play_bg.png"),
    ("menu", "menu.png"),
    ("timesUp", "timesup.png"),
    ("gameOver", "gameover.png"),
    ("scores", "scores.png"),
    ("newHigh", "newhigh.png"),
)

SPRITES = (
    ("perfect", "perfect.png"),
    ("bearNeutral", "bear_neutral.png"),
    ("bearBlink", "bear_blink.png"),
    ("bearGood", "bear_good.png"),
    ("bearMeh", "bear_meh.png"),
    ("bearNervous", "bear_nervous.png"),
    ("bearNervous2", "bear_nervous2.png"),
    ("bearPerfect", "bear_perfect.png"),
    ("bearRage", "bear_rage.png"),
    ("bearArm", "bear_arm.png"),
    ("pintFill", "pint_fill.png"),
    ("pintOutline", "pint_outline.png"),
    ("pintRim", "pint_rim.png"),
    ("pintOverflow", "pint_overflow.png"),
    ("highballFill", "highball_fill.png"),
    ("highballOutline", "highball_outline.png"),
    ("highballRim", "highball_rim.png"),
    ("highballOverflow", "highball_overflow.png"),
    ("shotFill", "shot_fill.png"),
    ("shotOutline", "shot_outline.png"),
    ("shotRim", "shot_rim.png"),
    ("shotOverflow", "shot_overflow.png"),
    ("pitcherFill", "pitcher_fill.png"),
    ("pitcherOutline", "pitcher_outline.png"),
    ("pitcherRim", "pitcher_rim.png"),
    ("pitcherOverflow", "pitcher_overflow.png"),
    ("stream", "stream.png"),
    ("digits", "digits.png"),
)

GLASSES = ("pint", "highball", "shot", "pitcher")

BEAR_MOODS = (
    "bear_neutral.png",
    "bear_blink.png",
    "bear_good.png",
    "bear_meh.png",
    "bear_nervous.png",
    "bear_nervous2.png",
    "bear_perfect.png",
    "bear_rage.png",
)

# Playfield floor used when ANCHORS.md does not name a bottom row.
# Sprite bottom sits on this row: idle_y = bottom_y - height + 1.
BEAR_BOTTOM_Y = 207
BEAR_ANCHOR_RE = re.compile(
    r"\|\s*bear(?:_neutral| \(all 8 moods\))\s*\|\s*\(\s*(-?\d+)\s*,\s*(-?\d+)\s*\)"
    r"\s*\|.*?(\d+)\s*[x×]\s*(\d+)",
    re.IGNORECASE,
)
BEAR_BOTTOM_RE = re.compile(r"bottom row on y\s*=\s*(\d+)", re.IGNORECASE)


def pack_row_bits(values: list[int]) -> bytes:
    stride = (len(values) + 7) // 8
    out = bytearray(stride)
    for x, bit in enumerate(values):
        if bit:
            out[x >> 3] |= 0x80 >> (x & 7)
    return bytes(out)


def load_image(path: Path) -> tuple[int, int, bytes, bytes | None]:
    im = Image.open(path)
    w, h = im.size
    bits = bytearray()
    mask = bytearray()
    needs_mask = False
    if im.mode == "L":
        px = im.load()
        for y in range(h):
            row_bits = []
            row_mask = []
            for x in range(w):
                row_bits.append(1 if px[x, y] >= 128 else 0)
                row_mask.append(1)
            bits.extend(pack_row_bits(row_bits))
            mask.extend(pack_row_bits(row_mask))
    else:
        rgba = im.convert("RGBA")
        px = rgba.load()
        for y in range(h):
            row_bits = []
            row_mask = []
            for x in range(w):
                r, g, b, a = px[x, y]
                opaque = a >= 128
                if not opaque:
                    needs_mask = True
                row_mask.append(1 if opaque else 0)
                row_bits.append(1 if opaque and r >= 128 else 0)
            bits.extend(pack_row_bits(row_bits))
            mask.extend(pack_row_bits(row_mask))
    stride = (w + 7) // 8
    if len(bits) != stride * h:
        raise RuntimeError(f"{path.name} packed size mismatch")
    return w, h, bytes(bits), (bytes(mask) if needs_mask else None)


def emit_bytes(name: str, data: bytes) -> str:
    lines = [f"inline const uint8_t {name}[] PROGMEM = {{"]
    for i in range(0, len(data), 16):
        chunk = ", ".join(f"0x{b:02x}" for b in data[i : i + 16])
        lines.append(f"  {chunk},")
    lines.append("};")
    return "\n".join(lines)


def emit_bitmap(ident: str, path: Path) -> tuple[str, str]:
    w, h, bits, mask = load_image(path)
    stride = (w + 7) // 8
    chunks = [
        emit_bytes(f"{ident}Bits", bits),
    ]
    mask_name = "nullptr"
    if mask is not None:
        chunks.append(emit_bytes(f"{ident}Mask", mask))
        mask_name = f"{ident}Mask"
    decl = (
        f"inline constexpr Bitmap {ident} = "
        f"{{{w}, {h}, {stride}, {ident}Bits, {mask_name}}};"
    )
    return "\n\n".join(chunks) + "\n\n" + decl + "\n", ident


def emit_i8(name: str, values: list[int]) -> str:
    lines = [f"inline const int8_t {name}[] PROGMEM = {{"]
    for i in range(0, len(values), 16):
        chunk = ", ".join(str(v) for v in values[i : i + 16])
        lines.append(f"  {chunk},")
    lines.append("};")
    return "\n".join(lines)


def bear_frame_size(art: Path) -> tuple[int, int]:
    sizes: dict[str, tuple[int, int]] = {}
    for filename in BEAR_MOODS:
        with Image.open(art / filename) as im:
            sizes[filename] = im.size
    unique = set(sizes.values())
    if len(unique) != 1:
        detail = ", ".join(f"{name}={w}x{h}" for name, (w, h) in sizes.items())
        raise RuntimeError(f"bear mood frames must share one size: {detail}")
    return next(iter(unique))


def parse_bear_layout(art: Path) -> tuple[int, int, int, int, int]:
    """Return (w, h, idle_x, idle_y, bottom_y) from PNGs, bear_anchor.json, ANCHORS.md."""
    png_w, png_h = bear_frame_size(art)
    idle_x = -6
    idle_y = BEAR_BOTTOM_Y - png_h + 1
    bottom_y = BEAR_BOTTOM_Y
    json_path = art / "bear_anchor.json"
    if json_path.is_file():
        spec = json.loads(json_path.read_text())
        idle_x = int(spec["x"])
        idle_y = int(spec["y"])
        js_w = int(spec["w"])
        js_h = int(spec["h"])
        if (js_w, js_h) != (png_w, png_h):
            raise RuntimeError(
                f"bear_anchor.json size {js_w}x{js_h} != PNG size {png_w}x{png_h}"
            )
    anchors_path = art / "ANCHORS.md"
    if anchors_path.is_file():
        text = anchors_path.read_text()
        match = BEAR_ANCHOR_RE.search(text)
        if match:
            md_x = int(match.group(1))
            md_y = int(match.group(2))
            md_w = int(match.group(3))
            md_h = int(match.group(4))
            if (md_w, md_h) != (png_w, png_h):
                raise RuntimeError(
                    f"ANCHORS.md bear size {md_w}x{md_h} != PNG size {png_w}x{png_h}"
                )
            if json_path.is_file() and (md_x, md_y) != (idle_x, idle_y):
                raise RuntimeError(
                    f"ANCHORS.md bear origin ({md_x}, {md_y}) != "
                    f"bear_anchor.json ({idle_x}, {idle_y})"
                )
            if not json_path.is_file():
                idle_x, idle_y = md_x, md_y
        bottom_match = BEAR_BOTTOM_RE.search(text)
        if bottom_match:
            bottom_y = int(bottom_match.group(1))
    expected_y = bottom_y - png_h + 1
    if idle_y != expected_y:
        raise RuntimeError(
            f"bear idle y {idle_y} does not put a {png_h}px frame on bottom y={bottom_y} "
            f"(expected y={expected_y})"
        )
    return png_w, png_h, idle_x, idle_y, bottom_y


def emit_bear_layout(art: Path) -> str:
    w, h, idle_x, idle_y, bottom_y = parse_bear_layout(art)
    return "\n".join(
        [
            f"inline constexpr int kBearW = {w};",
            f"inline constexpr int kBearH = {h};",
            f"inline constexpr int kBearIdleX = {idle_x};",
            f"inline constexpr int kBearIdleY = {idle_y};",
            f"inline constexpr int kBearBottomY = {bottom_y};",
            "",
        ]
    )


def emit_glass_mask(name: str, spec: dict) -> str:
    w, h = spec["canvas"]
    if len(spec["rows"]) != h:
        raise RuntimeError(f"{name} mask rows {len(spec['rows'])} != height {h}")
    left = []
    right = []
    for row in spec["rows"]:
        if row is None:
            left.append(-1)
            right.append(-1)
        else:
            left.append(int(row[0]))
            right.append(int(row[1]))
    body = "\n\n".join(
        [
            emit_i8(f"{name}SpanL", left),
            emit_i8(f"{name}SpanR", right),
        ]
    )
    decl = (
        f"inline constexpr GlassMask {name}Mask = "
        f"{{{w}, {h}, {int(spec['interior_top'])}, {int(spec['interior_bottom'])}, "
        f"{name}SpanL, {name}SpanR}};"
    )
    return body + "\n\n" + decl + "\n"


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--art", type=Path, default=ART)
    parser.add_argument("--out", type=Path, default=ROOT / "src" / "assets.h")
    args = parser.parse_args()

    parts = [
        "#pragma once",
        "#include <Arduino.h>",
        "#include <stdint.h>",
        "namespace rootbear_art {",
        "struct Bitmap {",
        "  uint16_t w, h, stride;",
        "  const uint8_t *bits;",
        "  const uint8_t *mask;",
        "};",
        "struct GlassMask {",
        "  uint8_t w, h, interiorTop, interiorBottom;",
        "  const int8_t *left;",
        "  const int8_t *right;",
        "};",
        "",
        emit_bear_layout(args.art),
    ]

    names: list[str] = []
    for ident, filename in OPAQUE_SCREENS + SPRITES:
        text, name = emit_bitmap(ident, args.art / filename)
        parts.append(text)
        names.append(name)

    wipe_idents = []
    for i in range(8):
        ident = f"wipe{i}"
        text, name = emit_bitmap(ident, args.art / f"wipe_{i:02d}.png")
        parts.append(text)
        wipe_idents.append(name)
    parts.append(
        "inline constexpr Bitmap wipeFrames[] = {"
        + ", ".join(wipe_idents)
        + "};"
    )
    parts.append("inline constexpr uint8_t wipeCount = 8;")
    parts.append("")

    tap_idents = []
    for i in range(8):
        ident = f"tap{i}"
        text, name = emit_bitmap(ident, args.art / f"tap_{i:02d}.png")
        parts.append(text)
        tap_idents.append(name)
    parts.append(
        "inline constexpr Bitmap tapFrames[] = {" + ", ".join(tap_idents) + "};"
    )
    parts.append("inline constexpr uint8_t tapCount = 8;")
    parts.append("")

    goal_idents = []
    for i in range(2):
        ident = f"goal{i}"
        text, name = emit_bitmap(ident, args.art / f"goal_{i}.png")
        parts.append(text)
        goal_idents.append(name)
    parts.append(
        "inline constexpr Bitmap goalFrames[] = {" + ", ".join(goal_idents) + "};"
    )
    parts.append("inline constexpr uint8_t goalCount = 2;")
    parts.append("")

    masks = json.loads((args.art / "glass_masks.json").read_text())
    for glass in GLASSES:
        parts.append(emit_glass_mask(glass, masks[glass]))

    parts.append("}  // namespace rootbear_art")
    parts.append("")
    args.out.write_text("\n".join(parts))
    print(f"wrote {args.out} ({args.out.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
