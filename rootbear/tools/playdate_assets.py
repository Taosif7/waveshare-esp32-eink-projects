#!/usr/bin/env python3
"""Unpack Playdate PDI, PDT, and PFT assets used by Root Bear."""
from __future__ import annotations

import struct
import zlib
from dataclasses import dataclass, field


def _decompress_payload(blob: bytes, ident: bytes) -> bytes:
    if not blob.startswith(ident):
        raise ValueError(f"expected {ident!r}, got {blob[:12]!r}")
    flags = struct.unpack_from("<I", blob, 12)[0]
    if flags & 0x80000000:
        return zlib.decompress(blob[32:])
    return blob[16:]


@dataclass
class Cell:
    clip_w: int
    clip_h: int
    stride: int
    left: int
    right: int
    top: int
    bottom: int
    flags: int
    pixels: bytes
    mask: bytes

    @property
    def canvas_w(self) -> int:
        return self.left + self.clip_w + self.right

    @property
    def canvas_h(self) -> int:
        return self.top + self.clip_h + self.bottom

    @property
    def masked(self) -> bool:
        return bool(self.mask)


def parse_cell(raw: bytes, offset: int = 0) -> tuple[Cell, int]:
    clip_w, clip_h, stride, left, right, top, bottom, flags = struct.unpack_from(
        "<HHHHHHHH", raw, offset
    )
    offset += 16
    plane = stride * clip_h
    pixels = raw[offset : offset + plane]
    offset += plane
    mask = b""
    if flags & 0x3:
        mask = raw[offset : offset + plane]
        offset += plane
    if len(pixels) != plane:
        raise ValueError("truncated image cell")
    return (
        Cell(clip_w, clip_h, stride, left, right, top, bottom, flags, pixels, mask),
        offset,
    )


def unpack_pdi(blob: bytes) -> Cell:
    raw = _decompress_payload(blob, b"Playdate IMG")
    cell, _ = parse_cell(raw, 0)
    return cell


def unpack_pdt(blob: bytes) -> list[Cell]:
    raw = _decompress_payload(blob, b"Playdate IMT")
    count, per_row = struct.unpack_from("<HH", raw, 0)
    table_bytes = 4 + 4 * count
    offsets = [0]
    for i in range(count - 1):
        offsets.append(struct.unpack_from("<I", raw, 4 + 4 * i)[0])
    end = struct.unpack_from("<I", raw, 4 + 4 * (count - 1))[0]
    cells = []
    for rel in offsets:
        cell, _ = parse_cell(raw, table_bytes + rel)
        cells.append(cell)
    if table_bytes + end > len(raw) + 16:
        raise ValueError("imagetable offsets look wrong")
    _ = per_row
    return cells


@dataclass
class Glyph:
    code: int
    advance: int
    cell: Cell


@dataclass
class Font:
    width: int
    height: int
    tracking: int
    glyphs: dict[int, Glyph] = field(default_factory=dict)

    def glyph(self, code: int) -> Glyph | None:
        return self.glyphs.get(code) or self.glyphs.get(ord("?"))


def unpack_pft(blob: bytes) -> Font:
    raw = _decompress_payload(blob, b"Playdate FNT")
    glyph_w, glyph_h, tracking = struct.unpack_from("<BBH", raw, 0)
    usage = raw[4:68]
    pages = [i for i in range(512) if usage[i >> 3] & (1 << (i & 7))]
    page_table = 68
    # Like PDT: first page starts immediately after the table; the table stores
    # offsets for later pages and a final end offset, all relative to pages_base.
    table_count = len(pages)
    pages_base = page_table + 4 * table_count
    page_rels = [0]
    for i in range(len(pages) - 1):
        page_rels.append(struct.unpack_from("<I", raw, page_table + 4 * i)[0])
    font = Font(glyph_w, glyph_h, tracking)
    for page_index, page_rel in zip(pages, page_rels):
        page = pages_base + page_rel
        glyph_count = raw[page + 3]
        glyph_usage = raw[page + 4 : page + 36]
        cursor = page + 36
        present = [
            i for i in range(256) if glyph_usage[i >> 3] & (1 << (i & 7))
        ]
        if len(present) != glyph_count:
            # Some fonts store the count separately from the bitfield.
            present = present[:glyph_count] if glyph_count <= len(present) else present
        for glyph_index in present:
            advance = raw[cursor]
            short_n = raw[cursor + 1]
            long_n = struct.unpack_from("<H", raw, cursor + 2)[0]
            cursor += 4
            cursor += 2 * short_n
            cursor = (cursor + 3) & ~3
            cursor += 4 * long_n
            cell, cursor = parse_cell(raw, cursor)
            code = (page_index << 8) | glyph_index
            font.glyphs[code] = Glyph(code, advance, cell)
    return font
