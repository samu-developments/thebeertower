"""
Print file for the goat statue on the original cap (beer_tower_badge.FCMacro, STATUE_*): the disc upside down (clips
up) and the 3D goat cut down its middle (y = 0) into two halves, each lying on its flat cut face, so nothing needs
support. Glue the halves together, the hoof pins into the pedestal and the pedestal into the disc.

Run after beer_tower_badge.FCMacro, with plain Python (pip install trimesh manifold3d numpy):
  python3 tools/print-files/split_goat_statue.py out
It reads statue_disc.stl, statue_text.stl (the white GOAT inlay), statue_pedestal.stl and statue_goat.stl there and writes print/goat_statue.3mf (three objects, one plate) and
print/statue_disc.stl, print/statue_text.stl, print/statue_pedestal.stl, print/statue_goat_left.stl, print/statue_goat_right.stl.
"""
import os
import sys
import zipfile

import manifold3d as m3
import numpy as np
import trimesh

BED = 256.0
GAP = 8.0
SMOOTH_EDGE = 0.45      # the goat is remeshed to triangles this small, then smoothed, so its carved edges come out
SMOOTH_STEPS = 40       # naturally rounded (Taubin smoothing keeps the volume)
PIN_KEEP = 2.4          # vertices this close above the bottom (the hoof pins) stay as they are


def to_manifold(t):
    return m3.Manifold(m3.Mesh(vert_properties=np.asarray(t.vertices, np.float32),
                               tri_verts=np.asarray(t.faces, np.uint32)))


def to_trimesh(m):
    mm = m.to_mesh()
    t = trimesh.Trimesh(mm.vert_properties[:, :3], mm.tri_verts)
    t.merge_vertices()
    return t


def turned(t, axis, deg):
    t = t.copy()
    t.apply_transform(trimesh.transformations.rotation_matrix(np.radians(deg), axis))
    t.apply_translation([0, 0, -t.bounds[0][2]])
    return t


def smoothed(goat):
    """
    Rounded edges for the goat: fine remesh, then Taubin smoothing, leaving the hoof pins sharp.
    """
    v, f = trimesh.remesh.subdivide_to_size(goat.vertices, goat.faces, max_edge=SMOOTH_EDGE)
    m = trimesh.Trimesh(v, f)
    m.merge_vertices()
    keep = m.vertices[:, 2] < m.bounds[0][2] + PIN_KEEP
    orig = m.vertices.copy()
    trimesh.smoothing.filter_taubin(m, lamb=0.5, nu=-0.53, iterations=SMOOTH_STEPS)
    m.vertices[keep] = orig[keep]
    return m


def mesh_xml(oid, name, t):
    v = "".join('<vertex x="%.5f" y="%.5f" z="%.5f"/>' % tuple(p) for p in t.vertices)
    f = "".join('<triangle v1="%d" v2="%d" v3="%d"/>' % tuple(tri) for tri in t.faces)
    return '<object id="%d" name="%s" type="model"><mesh><vertices>%s</vertices><triangles>%s</triangles></mesh></object>' % (
        oid, name, v, f)


def write_3mf(path, objects):
    """
    objects: (name, [(sub-part name, mesh), ...]); an object with several sub-parts stays one object in the slicer.
    """
    res, items, oid = [], [], 0
    for name, subs in objects:
        ids = []
        for sub, t in subs:
            oid += 1
            res.append(mesh_xml(oid, sub, t))
            ids.append(oid)
        if len(ids) > 1:
            oid += 1
            res.append('<object id="%d" name="%s" type="model"><components>%s</components></object>' % (
                oid, name, "".join('<component objectid="%d"/>' % i for i in ids)))
        items.append('<item objectid="%d"/>' % oid)
    model = ('<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" '
             'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><metadata name="Title">goat_statue</metadata>'
             '<resources>%s</resources><build>%s</build></model>' % ("".join(res), "".join(items)))
    with zipfile.ZipFile(path, "w", zipfile.ZIP_DEFLATED) as z:
        z.writestr("[Content_Types].xml",
                   '<?xml version="1.0" encoding="UTF-8"?>\n<Types xmlns="http://schemas.openxmlformats.org/package/2006/'
                   'content-types"><Default Extension="rels" ContentType="application/vnd.openxmlformats-package.'
                   'relationships+xml"/><Default Extension="model" ContentType="application/vnd.ms-package.3dmanufacturing'
                   '-3dmodel+xml"/></Types>')
        z.writestr("_rels/.rels",
                   '<?xml version="1.0" encoding="UTF-8"?>\n<Relationships xmlns="http://schemas.openxmlformats.org/'
                   'package/2006/relationships"><Relationship Target="/3D/3dmodel.model" Id="rel0" Type="http://'
                   'schemas.microsoft.com/3dmanufacturing/2013/01/3dmodel"/></Relationships>')
        z.writestr("3D/3dmodel.model", model)


def flipped(t, shift):
    t = t.copy()
    t.apply_transform(trimesh.transformations.rotation_matrix(np.pi, [1, 0, 0]))
    t.apply_translation(shift)
    return t


def main(folder):
    disc = trimesh.load(os.path.join(folder, "statue_disc.stl"))
    text = trimesh.load(os.path.join(folder, "statue_text.stl"))
    ped = trimesh.load(os.path.join(folder, "statue_pedestal.stl"))
    goat = trimesh.load(os.path.join(folder, "statue_goat.stl"))
    goat.merge_vertices()
    assert goat.is_watertight, "statue_goat.stl is not closed"
    goat = smoothed(goat)
    goat.export(os.path.join(folder, "statue_goat_smooth.stl"))
    pos, neg = to_manifold(goat).split_by_plane([0, 1, 0], 0.0)       # y >= 0 is the goat's left half
    # the cut can leave a sliver of a couple of triangles: keep each half's main piece
    left, right = [max(to_trimesh(h).split(only_watertight=False), key=lambda c: len(c.faces)) for h in (pos, neg)]
    # disc and its text turned together (top face on the bed, clips up), centred on the plate
    d = flipped(disc, [0, 0, 0])
    shift = [BED / 2 - d.bounds[:, 0].mean(), BED / 2 - d.bounds[:, 1].mean(), -d.bounds[0][2]]
    d, txt = flipped(disc, shift), flipped(text, shift)
    halves = [("statue_goat_left", turned(left, [1, 0, 0], 90)),        # cut face (-y) on the bed
              ("statue_goat_right", turned(right, [1, 0, 0], -90)),     # cut face (+y) on the bed
              ("statue_pedestal", turned(ped, [1, 0, 0], 180))]         # top face on the bed, spigot up
    x = BED / 2 - GAP - sum(t.bounds[1][0] - t.bounds[0][0] for _, t in halves) / 2.0
    for _, t in halves:   # in a row above the disc
        t.apply_translation([x - t.bounds[0][0], d.bounds[1][1] + GAP - t.bounds[0][1], 0])
        x += t.bounds[1][0] - t.bounds[0][0] + GAP
    out = os.path.join(folder, "print")
    os.makedirs(out, exist_ok=True)
    for name, t in [("statue_disc", d), ("statue_text", txt)] + halves:
        assert t.is_watertight, name + " is not closed"
        flat = t.area_faces[(t.triangles_center[:, 2] < 0.01) & (t.face_normals[:, 2] < -0.99)].sum()
        print("%s: %.1f x %.1f x %.1f mm, %.2f cm3, %.0f mm2 on the bed" % (
            name, *(t.bounds[1] - t.bounds[0]), t.volume / 1000.0, flat))
        t.export(os.path.join(out, name + ".stl"))
    write_3mf(os.path.join(out, "goat_statue.3mf"),
              [("statue_disc", [("disc_GOLD", d), ("text_WHITE", txt)])] + [(n, [(n, t)]) for n, t in halves])


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "out")
