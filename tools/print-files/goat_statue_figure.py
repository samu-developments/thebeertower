"""
Goat statue for the original cap, with a figure and a rock base you downloaded yourself (their files stay with you:
they are not part of this repository, so check their licence before you share prints or files).

The figure is turned to leap sideways (seen from the front, where the GOAT text is), its hind hooves sunk into the
highest part of the rock; rock and figure become ONE object with two sub-parts (give each its filament), to print in
one go on the rock's flat bottom with tree supports. The disc (statue_disc + statue_text from beer_tower_badge.FCMacro,
STATUE_FIGURE = True) is a second object, top face down. Glue the rock onto the disc behind the text.

  python3 tools/print-files/goat_statue_figure.py FIGURE.stl BASE.stl OUT_FOLDER [base scale] [figure scale]
Needs trimesh, numpy, manifold3d (pip). Reads out/statue_disc.stl and out/statue_text.stl.
"""
import os
import sys

import numpy as np
import trimesh

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from split_goat_statue import flipped, write_3mf  # noqa: E402

DISC_TOP = 3.0          # disc top above the cap top's recess floor (PLATE_T + STATUE_DISC_H)
BASE_Y = 12.0           # rock centre, behind the text
SINK = 1.0              # hooves sunk this far into the rock
BED = 256.0
GAP = 8.0


def main(figure_path, base_path, out, base_scale=0.55, figure_scale=1.0):
    fig = trimesh.load(figure_path)
    fig = max(fig.split(only_watertight=False), key=lambda p: len(p.faces))   # drop stray specks
    base = trimesh.load(base_path)

    base.apply_scale(base_scale)
    base.apply_translation([-base.bounds[:, 0].mean(), BASE_Y - base.bounds[:, 1].mean(), DISC_TOP - base.bounds[0][2]])

    fig.apply_scale(figure_scale)
    fig.apply_translation([0, 0, -fig.bounds[0][2]])
    hooves = fig.vertices[fig.vertices[:, 2] < 1.0 * figure_scale]
    hx, hy = hooves[:, 0].mean(), hooves[:, 1].mean()
    # turn so the hooves point to -x (the figure leaps along +x, side on to the front)
    ang = np.arctan2(hy, hx)
    fig.apply_transform(trimesh.transformations.rotation_matrix(np.pi - ang, [0, 0, 1]))
    hooves = fig.vertices[fig.vertices[:, 2] < 1.0 * figure_scale]
    # put the hooves over the highest part of the rock, on its centre line
    top = base.vertices[base.vertices[:, 2] > base.bounds[1][2] - 3.0]
    tx = top[:, 0].mean()
    fig.apply_translation([tx - hooves[:, 0].mean(), BASE_Y - hooves[:, 1].mean(), 0])
    hooves = fig.vertices[fig.vertices[:, 2] < 1.0 * figure_scale]
    ray = trimesh.ray.ray_triangle.RayMeshIntersector(base)
    surf = []
    for p in hooves[:: max(1, len(hooves) // 200)]:
        loc, _, _ = ray.intersects_location([[p[0], p[1], 500.0]], [[0, 0, -1.0]])
        if len(loc):
            surf.append(loc[:, 2].max() - p[2])
    assert surf, "the hooves are not over the rock"
    fig.apply_translation([0, 0, float(np.median(surf)) - SINK])

    disc = trimesh.load("out/statue_disc.stl")
    text = trimesh.load("out/statue_text.stl")
    print("rock %.1f x %.1f x %.1f mm, figure %.1f x %.1f x %.1f mm, top %.1f above the cap" % (
        *base.extents, *fig.extents, fig.bounds[1][2]))
    os.makedirs(out, exist_ok=True)
    # assembled preview (as it sits on the cap)
    trimesh.util.concatenate([disc, text, base, fig]).export(os.path.join(out, "goat_statue_assembled.stl"))
    # print: disc top face down; rock + figure on the rock's flat bottom, beside it
    shift = [0, 0, 0]
    d = flipped(disc, shift)
    shift = [BED / 2 - d.bounds[:, 0].mean() - 60, BED / 2 - d.bounds[:, 1].mean(), -d.bounds[0][2]]
    d, t = flipped(disc, shift), flipped(text, shift)
    dz = -base.bounds[0][2]
    rock, goat = base.copy(), fig.copy()
    move = [d.bounds[1][0] + GAP - rock.bounds[0][0], BED / 2 - rock.bounds[:, 1].mean(), dz]
    rock.apply_translation(move)
    goat.apply_translation(move)
    write_3mf(os.path.join(out, "goat_statue_figure.3mf"),
              [("statue_disc", [("disc_GOLD", d), ("text_WHITE", t)]),
               ("goat_on_rock", [("rock", rock), ("goat_WHITE", goat)])])
    return disc, text, base, fig


if __name__ == "__main__":
    a = sys.argv[1:]
    main(a[0], a[1], a[2], *(float(x) for x in a[3:5]))
