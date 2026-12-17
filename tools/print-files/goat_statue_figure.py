"""
Goat statue for the original cap, with a goat figure you downloaded yourself (the file stays with you: it is not part
of this repository, so check its licence before you share prints or files).

The figure stands on the small pedestal from beer_tower_badge.FCMacro (STATUE_FIGURE = True, pedestal at
STATUE_FIGURE_PED_XY). Its two lowest hooves (the hind hooves of a leaping goat) get a pin each (STATUE_PIN_D x
PIN_DOWN, starting PIN_UP inside the hoof) that goes into a hole drilled in the pedestal top, to glue. The figure is
turned to leap sideways along +x, so it is seen side-on from the front, where the GOAT text is.

  python3 tools/print-files/goat_statue_figure.py FIGURE.stl OUT_FOLDER [figure scale, default 1.5 = STATUE_FIGURE_SCALE]
Needs trimesh, numpy, scipy, manifold3d (pip). Reads out/statue_disc.stl, statue_text.stl, statue_pedestal.stl.
Writes goat_statue_figure.3mf (disc, pedestal, goat: three objects) and goat_statue_assembled.stl (preview on the cap).
"""
import os
import sys

import manifold3d as m3d
import numpy as np
import trimesh
from scipy.cluster.vq import kmeans2

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from split_goat_statue import flipped, write_3mf  # noqa: E402

# keep in step with beer_tower_badge.FCMacro
PED_TOP = 1.0 + 2.0 + 6.0      # PLATE_T + STATUE_DISC_H + STATUE_PED_H, above the recess floor
PIN_D = 3.0                    # pin under each hoof (hooves ~4.5 mm wide at 1.5x)
FIT = 0.15                     # STATUE_FIT, per side
PIN_DOWN = 4.0                 # pin below the hoof, into the pedestal (6 mm tall)
PIN_UP = 2.0                   # pin start inside the hoof
HOLE_EXTRA = 0.3               # hole deeper than the pin, room for glue
HOOF_Z = 1.0                   # vertices this close to the figure's bottom are its standing hooves
BED, GAP = 256.0, 8.0


def to_manifold(t):
    return m3d.Manifold(m3d.Mesh(vert_properties=np.asarray(t.vertices, np.float32), tri_verts=np.asarray(t.faces, np.uint32)))


def to_trimesh(m):
    k = m.to_mesh()
    return trimesh.Trimesh(np.asarray(k.vert_properties)[:, :3], np.asarray(k.tri_verts))


def cyl(r, z0, z1, xy):
    c = trimesh.creation.cylinder(radius=r, height=z1 - z0, sections=32)
    c.apply_translation([xy[0], xy[1], (z0 + z1) / 2.0])
    return c


def place_figure(figure_path, figure_scale=1.5, out_dir="out"):
    """The figure (with its hoof pins) and the drilled pedestal, in the badge macro's coordinates."""
    fig = trimesh.load(figure_path)
    fig = max(fig.split(only_watertight=False), key=lambda p: len(p.faces))   # drop stray specks
    fig.apply_scale(figure_scale)
    fig.apply_translation([0, 0, -fig.bounds[0][2]])

    def hooves():
        low = fig.vertices[fig.vertices[:, 2] < HOOF_Z]
        _, lab = kmeans2(low[:, :2], 2, seed=1, minit="++")
        return [low[lab == k][:, :2].mean(axis=0) for k in range(2)]

    # turn so the hooves point to -x (the figure leaps along +x, side on to the front)
    mid = np.mean(hooves(), axis=0)
    c = fig.vertices[:, :2].mean(axis=0)
    ang = np.arctan2(*(mid - c)[::-1])
    fig.apply_transform(trimesh.transformations.rotation_matrix(np.pi - ang, [0, 0, 1]))

    ped = trimesh.load(os.path.join(out_dir, "statue_pedestal.stl"))
    px, py = ped.bounds[:, :2].mean(axis=0)
    top = ped.vertices[ped.vertices[:, 2] > ped.bounds[1][2] - 0.01]
    ped_top_r = np.hypot(top[:, 0] - px, top[:, 1] - py).max()     # flat top radius, inside the chamfer
    h = hooves()
    mid = np.mean(h, axis=0)
    fig.apply_translation([px - mid[0], py - mid[1], PED_TOP])
    h = [p - mid + [px, py] for p in h]
    for p in h:
        d = np.hypot(p[0] - px, p[1] - py)
        assert d + PIN_D / 2.0 + FIT + 0.8 < ped_top_r, "hoof pin %.1f mm out, too close to the pedestal edge" % d

    pins = [cyl(PIN_D / 2.0, PED_TOP - PIN_DOWN, PED_TOP + PIN_UP, p) for p in h]
    holes = [cyl(PIN_D / 2.0 + FIT, PED_TOP - PIN_DOWN - HOLE_EXTRA, PED_TOP + 1.0, p) for p in h]
    try:
        goat = to_trimesh(to_manifold(fig) + to_manifold(pins[0]) + to_manifold(pins[1]))
        assert goat.volume > fig.volume * 0.9
    except Exception:   # downloaded resin meshes are often not closed: let the slicer merge the shells instead
        goat = trimesh.util.concatenate([fig] + pins)
    ped = to_trimesh(to_manifold(ped) - to_manifold(holes[0]) - to_manifold(holes[1]))
    return fig, goat, ped, h


def main(figure_path, out, figure_scale=1.5):
    fig, goat, ped, h = place_figure(figure_path, figure_scale)

    disc = trimesh.load(os.path.join("out", "statue_disc.stl"))
    text = trimesh.load(os.path.join("out", "statue_text.stl"))
    print("figure %.1f x %.1f x %.1f mm, hoof pins %.1f mm apart, top %.1f above the cap" % (
        *fig.extents, np.hypot(*(h[0] - h[1])), fig.bounds[1][2]))
    os.makedirs(out, exist_ok=True)
    trimesh.util.concatenate([disc, text, ped, goat]).export(os.path.join(out, "goat_statue_assembled.stl"))

    # print: disc and pedestal top face down; goat upright, standing on its pins, tree supports
    d0 = flipped(disc, [0, 0, 0])
    shift = [BED / 2 - d0.bounds[:, 0].mean() - 50, BED / 2 - d0.bounds[:, 1].mean(), -d0.bounds[0][2]]
    d, t = flipped(disc, shift), flipped(text, shift)
    p = flipped(ped, [0, 0, 0])
    p.apply_translation([d.bounds[1][0] + GAP - p.bounds[0][0], BED / 2 - 40 - p.bounds[:, 1].mean(), -p.bounds[0][2]])
    g = goat.copy()
    g.apply_translation([d.bounds[1][0] + GAP - g.bounds[0][0], BED / 2 + 15 - g.bounds[:, 1].mean(), -g.bounds[0][2]])
    write_3mf(os.path.join(out, "goat_statue_figure.3mf"),
              [("statue_disc", [("disc_GOLD", d), ("text_WHITE", t)]),
               ("statue_pedestal_BLACK", [("pedestal", p)]),
               ("goat_WHITE", [("goat", g)])])
    return disc, text, ped, goat


if __name__ == "__main__":
    a = sys.argv[1:]
    main(a[0], a[1], *(float(x) for x in a[2:3]))
