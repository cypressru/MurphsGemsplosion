#!/usr/bin/env python3
# Moves sprite colors to the palette slots the game expects.
# ImageMagick can't pick palette indices, so build-assets.sh runs this last.
#
# sparkle_sheet.png:   white at index 15 (PAL0, the font color) so the border keeps 1-14
# explosion_sheet.png: colors in 6-15 of PAL2, which Murph leaves free (he uses 0-5)
import sys
from PIL import Image

res = sys.argv[1] if len(sys.argv) > 1 else "res"


def rgb_pixels(img):
    data = img.convert("RGB").tobytes()
    return [tuple(data[i : i + 3]) for i in range(0, len(data), 3)]


def save(img, pixels, palette, path):
    out = Image.new("P", img.size)
    out.putdata(pixels)
    palette = palette + [(0, 0, 0)] * (16 - len(palette))
    out.putpalette([c for rgb in palette for c in rgb])
    out.save(path)


sparkle = Image.open(f"{res}/sparkle_sheet.png")
pixels = [15 if sum(p) > 384 else 0 for p in rgb_pixels(sparkle)]
save(sparkle, pixels, [(0, 0, 0)] * 15 + [(255, 255, 255)], f"{res}/sparkle_sheet.png")

murph = Image.open(f"{res}/murph_sheet.png")
murph_pal = murph.getpalette()[: 6 * 3]
murph_pal = [tuple(murph_pal[i : i + 3]) for i in range(0, len(murph_pal), 3)]

explosion = Image.open(f"{res}/explosion_sheet.png")
opaque = [i != 0 for i in explosion.tobytes()]
colors = rgb_pixels(explosion)
fill = next(p for p, keep in zip(colors, opaque) if keep)
rgb = Image.new("RGB", explosion.size)
rgb.putdata([p if keep else fill for p, keep in zip(colors, opaque)])
reduced = rgb.quantize(colors=10, method=Image.Quantize.MEDIANCUT, dither=Image.Dither.NONE)
colors = reduced.getpalette()[: 10 * 3]
colors = [tuple(colors[i : i + 3]) for i in range(0, len(colors), 3)]
pixels = [6 + i if keep else 0 for i, keep in zip(reduced.tobytes(), opaque)]
save(explosion, pixels, murph_pal + colors, f"{res}/explosion_sheet.png")
