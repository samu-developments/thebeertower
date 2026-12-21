"""
Packs tools/live-view/meshes/*.stl into firmware/web/tower.glb for the stats page's 3D view: each part one named
node, merged vertices, big parts thinned out so the file stays small (the tower serves it from flash).
Run after export_live.py:  python3 tools/live-view/make_glb.py
"""
import json
import os

import fast_simplification
import numpy as np
import trimesh

from tower_text import word_mesh

HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, "meshes")
OUT = os.path.join(HERE, "..", "..", "firmware", "web", "tower.glb")
KEEP = {"column_body": 0.25, "cup_body": 0.3, "foot_body": 0.4, "cover_body": 0.5}   # fraction of faces kept

scene = trimesh.Scene()
total = 0
for f in sorted(os.listdir(SRC)):
    if not f.endswith(".stl"):
        continue
    name = f[:-4]
    m = trimesh.load(os.path.join(SRC, f), force="mesh")
    m.merge_vertices()
    if name in KEEP and len(m.faces) > 4000:
        v, fa = fast_simplification.simplify(m.vertices.astype(np.float32), m.faces, 1 - KEEP[name])
        m = trimesh.Trimesh(v, fa)
    m.vertices = m.vertices.astype(np.float32)
    total += len(m.faces)
    scene.add_geometry(m, node_name=name, geom_name=name)
    print("%-18s %6d faces" % (name, len(m.faces)))
# the sprayed words on the container, a quarter turn either side of the tap
info = json.load(open(os.path.join(SRC, "info.json")))
shell = scene.geometry["tower"].vertices
rad = np.hypot(shell[:, 0], shell[:, 1])
z0, z1 = info["RAISE"] + 57.0, info["RIM"]
r0, r1 = (rad[np.abs(shell[:, 2] - z) < 1.0].max() for z in (z0, z1))
words = trimesh.util.concatenate([
    word_mesh(w, info["CUP_ROT"] + a, info["RAISE"] + z, 115.0, lambda z: r0 + (z - z0) * (r1 - r0) / (z1 - z0))
    for w, a, z in (("GOAT", -90.0, 187.0), ("CAPRA", 90.0, 194.0))])
words.vertices = words.vertices.astype(np.float32)
total += len(words.faces)
scene.add_geometry(words, node_name="tower_text", geom_name="tower_text")
open(OUT, "wb").write(scene.export(file_type="glb"))
print(total, "faces,", os.path.getsize(OUT) // 1024, "kB ->", OUT)
print("info for stats.htm:", json.dumps(info))
