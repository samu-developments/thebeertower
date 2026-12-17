"""Preview sheets for the stencils: how the spray result and the plates look.

Usage: python3 preview.py <fonts dir> <out dir>
"""
import os
import sys

import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont
from shapely import affinity

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import make_stencils as M  # noqa: E402
from glyphs import polys  # noqa: E402

PX = 5.0  # px per mm


def mask(g, W, H, ox, oy):
    im = Image.new("L", (W, H), 0)
    d = ImageDraw.Draw(im)
    for p in polys(g):
        d.polygon([(ox + x * PX, oy - y * PX) for x, y in p.exterior.coords], fill=255)
        for i in p.interiors:
            d.polygon([(ox + x * PX, oy - y * PX) for x, y in i.coords], fill=0)
    return im


def sprayed(g, bg=(28, 30, 27), paint=(222, 186, 92), rng=None):
    rng = rng or np.random.default_rng(1)
    b = g.bounds
    W, H = int((b[2] + 30) * PX), int((b[3] + 30) * PX)
    m = mask(g, W, H, 15 * PX, H - 15 * PX)
    # matte background with slight grain
    base = np.empty((H, W, 3), np.uint8)
    base[:] = bg
    base = np.clip(base.astype(np.int16) + rng.integers(-6, 7, (H, W, 1)), 0, 255).astype(np.uint8)
    # paint coverage: crisp mask, a soft overspray halo and speckle
    hard = np.asarray(m.filter(ImageFilter.GaussianBlur(0.6)), np.float32) / 255
    soft = np.asarray(m.filter(ImageFilter.GaussianBlur(4)), np.float32) / 255
    speck = (rng.random((H, W)) < soft * 0.18).astype(np.float32)
    mottle = np.asarray(Image.fromarray((rng.random((H // 8 + 1, W // 8 + 1)) * 255).astype(np.uint8))
                        .resize((W, H), Image.BILINEAR), np.float32) / 255
    a = np.clip(hard * (0.86 + 0.14 * mottle) + speck * 0.5 + soft * 0.06, 0, 1)[..., None]
    out = base * (1 - a) + np.array(paint, np.float32) * a
    return Image.fromarray(out.astype(np.uint8))


def plate_img(g, colour=(46, 125, 70)):
    pl, outer = M.plate(g)
    b = outer.bounds
    W, H = int((b[2] - b[0]) * PX) + 20, int((b[3] - b[1]) * PX) + 20
    ox, oy = 10 - b[0] * PX, H - 10 + b[1] * PX
    im = Image.new("RGB", (W, H), (245, 243, 238))
    sh = mask(pl, W, H, ox + 6, oy + 6).filter(ImageFilter.GaussianBlur(5))
    im.paste((190, 188, 182), (0, 0), sh)
    im.paste(colour, (0, 0), mask(pl, W, H, ox, oy))
    return im


def sheet(res, out):
    font = ImageFont.load_default(size=34)
    rows = []
    for name, r in res.items():
        a = sprayed(r["geoms"]["CAPRA"])
        b = sprayed(r["geoms"]["GOAT"])
        pa, pb = plate_img(r["geoms"]["CAPRA"]), plate_img(r["geoms"]["GOAT"])
        W = a.width + b.width + 40
        hp = int(pa.height * 0.6)
        row = Image.new("RGB", (W, 60 + max(a.height, b.height) + 20 + hp), (245, 243, 238))
        d = ImageDraw.Draw(row)
        d.text((10, 12), f"{name}: {r['title']}", fill=(40, 40, 40), font=font)
        row.paste(a, (0, 60))
        row.paste(b, (a.width + 40, 60))
        y = 60 + max(a.height, b.height) + 20
        row.paste(pa.resize((int(pa.width * 0.6), hp)), (0, y))
        row.paste(pb.resize((int(pb.width * 0.6), int(pb.height * 0.6))), (a.width + 40, y))
        rows.append(row)
        # full-size spray mock per style
        full = Image.new("RGB", (W, max(a.height, b.height)), (28, 30, 27))
        full.paste(a, (0, 0))
        full.paste(b, (a.width + 40, 0))
        full.save(os.path.join(out, f"{name}_sprayed.png"))
    W = max(r.width for r in rows)
    img = Image.new("RGB", (W, sum(r.height for r in rows)), (245, 243, 238))
    y = 0
    for r in rows:
        img.paste(r, (0, y))
        y += r.height
    img.save(os.path.join(out, "all_styles.png"))


if __name__ == "__main__":
    res = M.build(sys.argv[1], 150.0)
    sheet(res, sys.argv[2])
