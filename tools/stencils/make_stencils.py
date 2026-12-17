"""Spray-paint stencils for the tower: "CAPRA" on one side, "GOAT" on the other.

For each style: bridges are cut into every letter that would leave a loose island
(the inside of A, P, R, O ...), then it writes, per word:
  <style>_<WORD>.svg        cut lines in mm (plate outline + letter holes), for a cutter/laser
  <style>_<WORD>.stl/.3mf   printable plate, letters cut through
and a preview sheet.  Both words share one cap height, set so CAPRA is TEXT_W wide.

Usage: python3 make_stencils.py <fonts dir> <out dir> [TEXT_W mm]
Fonts (OFL, Google Fonts): PirataOne-Regular, AlfaSlabOne-Regular, GermaniaOne-Regular,
StardosStencil-Bold.
"""
import os
import sys

import manifold3d
import numpy as np
import trimesh
from shapely import affinity
from shapely.geometry import Polygon, box
from shapely.geometry.polygon import orient
from shapely.ops import unary_union

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from glyphs import text_geom, polys  # noqa: E402

WORDS = ["CAPRA", "GOAT"]
# name, font file, tracking (em), bridge width (x cap height), title
STYLES = [
    ("beerhall", "PirataOne-Regular.ttf", 0.09, 0.055, "Beer hall (blackletter)"),
    ("saloon", "AlfaSlabOne-Regular.ttf", 0.04, 0.050, "Saloon (heavy slab serif)"),
    ("guild", "GermaniaOne-Regular.ttf", 0.06, 0.055, "Guild (gothic slab)"),
    ("military", "StardosStencil-Bold.ttf", 0.05, 0.050, "Field crate (serif stencil)"),
]
MARGIN = 14.0      # plate border around the text, mm
PLATE_T = 1.0      # plate thickness, mm (thin so it bends a little round the base)
CORNER_R = 6.0
MIN_BRIDGE = 2.2   # mm, never thinner than this


def bridge_holes(letters, w):
    """Cut bridges so no letter keeps an enclosed island. Returns new geometry."""
    g = unary_union(letters)
    for _ in range(40):
        holes = [Polygon(r) for p in polys(g) for r in p.interiors]
        holes = [h for h in holes if h.area > (w * w) * 0.05]
        if not holes:
            # drop specks so tiny pin holes don't count
            return unary_union([Polygon(p.exterior) for p in polys(g)]) if any(
                p.interiors for p in polys(g)) else g
        h = max(holes, key=lambda h: h.area)
        c = h.centroid if h.contains(h.centroid) else h.representative_point()
        big = 1e4
        cands = []
        for dx, dy in [(0, 1), (0, -1), (1, 0), (-1, 0)]:
            if dx == 0:
                ray = box(c.x - w / 2, min(c.y, c.y + dy * big), c.x + w / 2, max(c.y, c.y + dy * big))
            else:
                ray = box(min(c.x, c.x + dx * big), c.y - w / 2, max(c.x, c.x + dx * big), c.y + w / 2)
            cut = ray.intersection(g)
            parts = [p for p in polys(cut) if p.distance(h) < 1e-6]
            if not parts:
                continue
            part = min(parts, key=lambda p: p.centroid.distance(c))
            bx0, by0, bx1, by1 = part.bounds
            length = (by1 - by0) if dx == 0 else (bx1 - bx0)
            cands.append((length, (dx, dy), part))
        cands.sort(key=lambda t: t[0])
        cut = [cands[0]]
        opp = [t for t in cands[1:] if t[1] == (-cands[0][1][0], -cands[0][1][1])]
        if opp and opp[0][0] < 1.6 * cands[0][0]:
            cut.append(opp[0])  # second bridge on the other side: sturdier island
        for _, _, part in cut:
            g = g.difference(part.buffer(0.01, join_style=2))
    raise RuntimeError("bridging did not converge")


def build(fonts_dir, text_w):
    out = {}
    for name, fname, track, bw, title in STYLES:
        path = os.path.join(fonts_dir, fname)
        geoms = {}
        lay = {w: text_geom(path, w, tracking=track)[0] for w in WORDS}
        # scale so CAPRA is text_w wide; GOAT uses the same scale (same cap height)
        cb = unary_union(lay["CAPRA"]).bounds
        s = text_w / (cb[2] - cb[0])
        cap_h = (cb[3] - cb[1]) * s
        for w in WORDS:
            ls = [affinity.scale(l, s, s, origin=(0, 0)) for l in lay[w]]
            gb = unary_union(ls).bounds
            ls = [affinity.translate(l, -gb[0], -gb[1]) for l in ls]
            g = bridge_holes(ls, max(MIN_BRIDGE, bw * cap_h))
            geoms[w] = g
        out[name] = dict(title=title, geoms=geoms, cap_h=cap_h)
    return out


def plate(g):
    minx, miny, maxx, maxy = g.bounds
    outer = box(minx - MARGIN + CORNER_R, miny - MARGIN + CORNER_R,
                maxx + MARGIN - CORNER_R, maxy + MARGIN - CORNER_R).buffer(CORNER_R, resolution=8)
    return outer.difference(g), outer


def write_svg(path, g, outer):
    minx, miny, maxx, maxy = outer.bounds
    W, H = maxx - minx, maxy - miny

    def ring(coords):
        pts = [f"{x - minx:.3f},{maxy - y:.3f}" for x, y in coords]
        return "M" + " L".join(pts) + " Z"
    letters = " ".join(ring(p.exterior.coords) + " ".join(ring(i.coords) for i in p.interiors)
                       for p in polys(g))
    with open(path, "w") as f:
        f.write(f'<?xml version="1.0" encoding="UTF-8"?>\n'
                f'<svg xmlns="http://www.w3.org/2000/svg" width="{W:.2f}mm" height="{H:.2f}mm" '
                f'viewBox="0 0 {W:.3f} {H:.3f}">\n'
                f'<g id="plate_outline" fill="none" stroke="#ff0000" stroke-width="0.1">'
                f'<path d="{ring(outer.exterior.coords)}"/></g>\n'
                f'<g id="letters_cut" fill="#000000" fill-rule="evenodd" stroke="#0000ff" stroke-width="0.1">'
                f'<path d="{letters}"/></g>\n</svg>\n')


def write_mesh(base, g):
    pl, _ = plate(g)
    pl = pl.buffer(-0.01, join_style=2).buffer(0.01, join_style=2).simplify(0.005)
    rings = []
    for p in polys(pl):
        p = orient(p, 1.0)  # CCW outside, CW holes: Positive fill rule
        rings.append(np.array(p.exterior.coords[:-1]))
        rings += [np.array(i.coords[:-1]) for i in p.interiors]
    cs = manifold3d.CrossSection(rings)
    mm = manifold3d.Manifold.extrude(cs, PLATE_T).to_mesh()
    m = trimesh.Trimesh(np.asarray(mm.vert_properties)[:, :3], np.asarray(mm.tri_verts))
    m.merge_vertices()
    assert m.is_watertight, base
    m.export(base + ".stl")
    m.export(base + ".3mf")
    return m


if __name__ == "__main__":
    fonts_dir, out_dir = sys.argv[1], sys.argv[2]
    text_w = float(sys.argv[3]) if len(sys.argv) > 3 else 150.0
    os.makedirs(out_dir, exist_ok=True)
    res = build(fonts_dir, text_w)
    for name, r in res.items():
        for w, g in r["geoms"].items():
            pl, outer = plate(g)
            base = os.path.join(out_dir, f"{name}_{w}")
            write_svg(base + ".svg", g, outer)
            m = write_mesh(base, g)
            b = outer.bounds
            print(f"{name:9s} {w:6s} plate {b[2]-b[0]:.0f} x {b[3]-b[1]:.0f} mm, letters "
                  f"{g.bounds[2]-g.bounds[0]:.0f} x {r['cap_h']:.0f} mm, {len(polys(g))} pieces")
    import pickle
    with open(os.path.join("/tmp", "stencil_geoms.pkl"), "wb") as f:
        pickle.dump({k: dict(title=v["title"], geoms=v["geoms"]) for k, v in res.items()}, f)
