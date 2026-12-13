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
open(OUT, "wb").write(scene.export(file_type="glb"))
info = json.load(open(os.path.join(SRC, "info.json")))
print(total, "faces,", os.path.getsize(OUT) // 1024, "kB ->", OUT)
print("info for stats.htm:", json.dumps(info))
