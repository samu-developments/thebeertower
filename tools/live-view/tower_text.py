"""
The sprayed words on the beer container for the stats page's 3D view: "GOAT" on one side (tap to its right, as in
docs/img/beer-tower-party.jpg) and "CAPRA" on the other, both reading downwards. The letters are traced from that
photo; C, P and R are drawn in the same style. Used by make_glb.py.
"""
import numpy as np
import trimesh
from shapely.geometry import Polygon, box
from shapely.ops import unary_union

W = 41.0        # letter width for a height of 100, y down
STEP = 46.5     # letter pitch
HALF = [(0, 16), (17, 0), (19, 0), (19, 12), (13.5, 20), (13.5, 80), (19, 88), (19, 100), (17, 100), (0, 83)]
TOP_R = [(22, 0), (26, 0), (41, 16), (41, 27), (27.5, 34), (27.5, 20), (22, 12)]


def mx(p):
    return [(W - x, y) for x, y in p]


def my(p):
    return [(x, 100 - y) for x, y in p]


A_HALF = [(0, 16), (17, 0), (19, 0), (19, 12), (13.5, 20), (13.5, 100), (0, 100)]
STEM = [(0, 0), (13.5, 0), (13.5, 100), (0, 100)]
BOWL = [(16.5, 0), (28, 0), (41, 15), (41, 42), (28, 56), (16.5, 56), (16.5, 44), (22, 44), (27.5, 38), (27.5, 19), (22, 12), (16.5, 12)]
T_ARM = [(0, 0), (11, 0), (9.5, 7), (3, 12), (0, 12)]
LETTERS = {
    "G": [HALF, TOP_R, [(22, 51), (41, 51), (41, 83), (26, 100), (22, 100), (22, 88), (27.5, 80), (27.5, 64), (22, 64)]],
    "O": [HALF, mx(HALF)],
    "A": [A_HALF, mx(A_HALF), [(13, 54), (28, 54), (28, 66), (13, 66)]],
    "T": [[(13.75, 0), (27.25, 0), (27.25, 100), (13.75, 100)], T_ARM, mx(T_ARM)],
    "C": [HALF, TOP_R, my(TOP_R)],
    "P": [STEM, BOWL],
    "R": [STEM, BOWL, [(16.5, 59), (28, 59), (41, 73), (41, 100), (27.5, 100), (27.5, 78), (16.5, 68)]],
}


def word_mesh(word, angle_deg, z_mid, height, radius, lift=0.35, strip=3.0):
    """The word wrapped round the shell: letter tops towards increasing angle, reading downwards (-z)."""
    k, length = height / 100.0, STEP * (len(word) - 1) + W
    verts, faces = [], []
    for i, ch in enumerate(word):
        shape = unary_union([Polygon(p) for p in LETTERS[ch]])
        for y0 in np.arange(0, 100, strip):          # narrow strips round the curve, so the triangles follow it
            cut = shape.intersection(box(-1, y0, W + 1, y0 + strip))
            for poly in getattr(cut, "geoms", [cut]):
                if poly.geom_type != "Polygon" or poly.area < 1e-6:
                    continue
                v, f = trimesh.creation.triangulate_polygon(poly, engine="earcut")
                z = z_mid + (length / 2 - (v[:, 0] + i * STEP)) * k
                r = radius(z) + lift
                a = np.radians(angle_deg) + (50 - v[:, 1]) * k / r
                p = np.column_stack([r * np.cos(a), r * np.sin(a), z])
                n = np.cross(p[f[:, 1]] - p[f[:, 0]], p[f[:, 2]] - p[f[:, 0]])
                flip = (n * p[f[:, 0]] * [1, 1, 0]).sum(axis=1) < 0
                f = np.where(flip[:, None], f[:, ::-1], f)
                faces.append(f + sum(map(len, verts)))
                verts.append(p)
    m = trimesh.Trimesh(np.vstack(verts), np.vstack(faces), process=False)
    m.merge_vertices()
    return m
