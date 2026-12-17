"""
Makes goat.glb, the goat figure on top of the stats page's 3D tower, from YOUR downloaded figure. The figure's licence
doesn't allow sharing it, so goat.glb is not in the repo: make it yourself and upload it to the tower next to
stats.htm and tower.glb (the page shows the tower without the goat when it's missing).

Run after beer_tower_badge.FCMacro (for out/statue_pedestal.stl) and export_live.py (for meshes/info.json):
  python3 tools/live-view/make_goat_glb.py FIGURE.stl OUT/goat.glb [figure scale, default 1.5]
Needs trimesh, numpy, scipy, manifold3d, fast-simplification (pip).
"""
import json
import os
import sys

import fast_simplification
import numpy as np
import trimesh

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, "..", "print-files"))
from goat_statue_figure import place_figure  # noqa: E402

MAX_FACES = 20000          # the tower serves it from flash: keep it under ~0.4 MB


def main(figure, out, scale=1.5):
    info = json.load(open(os.path.join(HERE, "meshes", "info.json")))
    fig, goat, ped, h = place_figure(figure, scale, os.path.join(HERE, "..", "..", "out"))
    goat.merge_vertices()
    if len(goat.faces) > MAX_FACES:
        v, f = fast_simplification.simplify(goat.vertices.astype(np.float32), goat.faces, 1 - MAX_FACES / len(goat.faces))
        goat = trimesh.Trimesh(v, f)
    goat.apply_transform(trimesh.transformations.rotation_matrix(np.radians(info["STATUE_TURN"]), [0, 0, 1]))
    goat.apply_translation([0, 0, info["STATUE_Z"]])
    goat.vertices = goat.vertices.astype(np.float32)
    scene = trimesh.Scene()
    scene.add_geometry(goat, node_name="cover_statue_goat", geom_name="cover_statue_goat")
    open(out, "wb").write(scene.export(file_type="glb"))
    print("goat %d faces, top %.1f mm, %d kB -> %s" % (len(goat.faces), goat.bounds[1][2], os.path.getsize(out) // 1024, out))


if __name__ == "__main__":
    main(sys.argv[1], sys.argv[2], float(sys.argv[3]) if len(sys.argv) > 3 else 1.5)
