#!/usr/bin/env python3
"""Build the first GBA-ready Market Square tile package from the concept atlas.

Run: python3 tools/build_market_tiles.py path/to/market_atlas_source.png
Requires Pillow. Outputs 4bpp tile data, BGR555 palette, 24x16 map indices,
and a palette-limited preview in build/market_square/.
"""
from pathlib import Path
from PIL import Image
import struct, sys

if len(sys.argv) != 2:
    raise SystemExit("Usage: python3 tools/build_market_tiles.py market_atlas_source.png")
source = Path(sys.argv[1])
out = Path("build/market_square")
out.mkdir(parents=True, exist_ok=True)
width, height, tile_size = 384, 256, 16
image = Image.open(source).convert("RGB").resize((width, height), Image.Resampling.NEAREST)
indexed = image.quantize(colors=16, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
raw_palette = indexed.getpalette()[:48]
colors = []
for i in range(16):
    r, g, b = raw_palette[i*3:i*3+3]
    colors.append((r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10))
(out / "market_palette.pal").write_bytes(b"".join(struct.pack("<H", c) for c in colors))
indexed.save(out / "market_preview.png")
pixels = indexed.load()
unique, indices = {}, []
for ty in range(height // tile_size):
    for tx in range(width // tile_size):
        tile = bytes(pixels[tx*tile_size+x, ty*tile_size+y]
                     for y in range(tile_size) for x in range(tile_size))
        if tile not in unique:
            unique[tile] = len(unique)
        indices.append(unique[tile])
graphics = bytearray()
for tile in unique:
    for by in (0, 8):
        for bx in (0, 8):
            for y in range(8):
                for x in range(0, 8, 2):
                    lo = tile[(by+y)*16+bx+x]
                    hi = tile[(by+y)*16+bx+x+1]
                    graphics.append((hi << 4) | lo)
(out / "market_tiles.4bpp").write_bytes(graphics)
(out / "market_map.bin").write_bytes(b"".join(struct.pack("<H", n) for n in indices))
(out / "tile_report.txt").write_text(
    f"Unique 16x16 tiles: {len(unique)}\nMap dimensions: 24x16\n"
    "Palette: 16 colours, GBA BGR555\nGraphics: 4bpp, four 8x8 character blocks per 16x16 tile\n"
)
print(f"Built {len(unique)} unique 16x16 tiles and a 24x16 map in {out}")
