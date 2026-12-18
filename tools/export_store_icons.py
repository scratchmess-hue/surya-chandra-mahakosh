#!/usr/bin/env python3
"""Export 512x512 Play Store icon & 1024x500 feature graphic cleanly from SVG/math."""

from __future__ import annotations

import math
import struct
import zlib
from pathlib import Path

OUT_DIR = Path(__file__).resolve().parent.parent / "dist"


def _png_chunk(ctype: bytes, payload: bytes) -> bytes:
    crc = zlib.crc32(ctype + payload) & 0xFFFFFFFF
    return struct.pack(">I", len(payload)) + ctype + payload + struct.pack(">I", crc)


def write_png(path: Path, width: int, height: int, rgba_rows: bytearray) -> None:
    ihdr = struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0)
    idat = zlib.compress(bytes(rgba_rows), 9)
    png = b"\x89PNG\r\n\x1a\n" + _png_chunk(b"IHDR", ihdr) + _png_chunk(b"IDAT", idat) + _png_chunk(b"IEND", b"")
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(png)


def render_store_icon(size: int = 512) -> bytearray:
    """Render 512x512 Simrik Crimson + Temple Brass Gold Surya-Chandra-Himalaya icon."""
    rows = bytearray()
    cx = cy = (size - 1) / 2.0
    max_r = size * 0.63

    for y in range(size):
        rows.append(0)
        dy = y - cy
        for x in range(size):
            dx = x - cx
            dist = math.hypot(dx, dy)
            t = min(1.0, dist / max_r)
            # Simrik Crimson radial gradient (#B91C1C -> #6B0F0F)
            r = int(185 * (1 - t) + 107 * t)
            g = int(28 * (1 - t) + 15 * t)
            b = int(28 * (1 - t) + 15 * t)

            # 6% Dhaka diamond weave
            u = (x + y) % (size // 6)
            v = (x - y) % (size // 6)
            if u < 2 or v < 2:
                r = min(255, r + 10)
                g = min(255, g + 10)
                b = min(255, b + 8)

            # Outer Mandala Ring (r = 0.28*size)
            ring_r = size * 0.28
            if abs(dist - ring_r) < size * 0.008:
                r, g, b = 245, 208, 97

            # Surya (Sun) at (cx, cy - 0.09*size)
            sx, sy = dx, dy + size * 0.09
            sr = math.hypot(sx, sy)
            ang = math.atan2(sy, sx)
            ray_r = size * (0.055 + 0.035 * max(0.0, math.cos(12 * ang)))
            if sr <= ray_r:
                r, g, b = 245, 208, 97
            if sr <= size * 0.025:
                r, g, b = 255, 251, 242
            if sr <= size * 0.011:
                r, g, b = 185, 28, 28

            # Crescent Chandra (Moon) cradling Sun
            mx, my = dx, dy - size * 0.015
            mr1 = math.hypot(mx, my)
            mr2 = math.hypot(mx, my + size * 0.026)
            if my > -size * 0.025 and mr1 <= size * 0.125 and mr2 >= size * 0.105:
                r, g, b = 255, 251, 242

            # Two-peak Himalaya silhouette
            nx, ny = dx / size, dy / size
            if 0.07 <= ny <= 0.17:
                left_peak = 0.17 - max(0.0, 0.09 - abs(nx + 0.08))
                right_peak = 0.17 - max(0.0, 0.11 - abs(nx - 0.05))
                if ny >= min(left_peak, right_peak) and abs(nx) <= 0.18:
                    r, g, b = 255, 251, 242

            rows.extend((r, g, b, 255))
    return rows


def render_feature_graphic(width: int = 1024, height: int = 500) -> bytearray:
    """Render 1024x500 Play Store feature graphic with centered Surya-Chandra emblem."""
    icon = render_store_icon(500)
    rows = bytearray()
    for y in range(height):
        rows.append(0)
        for x in range(width):
            if 262 <= x < 762:
                ix = x - 262
                idx = y * (1 + 500 * 4) + 1 + ix * 4
                rows.extend(icon[idx:idx + 4])
            else:
                t = abs(x - width / 2.0) / (width / 2.0)
                r = int(127 * (1 - t) + 75 * t)
                g = int(29 * (1 - t) + 12 * t)
                b = int(29 * (1 - t) + 12 * t)
                rows.extend((r, g, b, 255))
    return rows


if __name__ == "__main__":
    write_png(OUT_DIR / "playstore_icon_512.png", 512, 512, render_store_icon(512))
    write_png(OUT_DIR / "feature_graphic_1024x500.png", 1024, 500, render_feature_graphic(1024, 500))
    print("Exported Play Store assets to", OUT_DIR)
