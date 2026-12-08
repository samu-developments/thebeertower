"""
Splits the foot's centre post (everything above z = 24.0 inside the post footprint) into its own sub-part, so the
slicer can give it its own filament (black) without a filament change on the layer slider. Bambu Studio greys out
"Change filament" when the plate is already multi-colour (gold body + white goat inlay).

Run after make_print_files.py, with plain Python (pip install trimesh manifold3d numpy):
  python3 tools/print-files/split_foot_post.py out/print
It reads foot_body.stl and foot_inlay.stl there and writes foot.3mf (3 sub-parts) plus foot_gold.stl and
foot_post.stl. The 24.5 mm bumps on the foot's top face stay gold; the goats stay white.
"""
import sys
import zipfile

import manifold3d as m3
import numpy as np
import trimesh

POST_Z = 24.0           # top face of the foot; the post starts here
POST_MARGIN = 5.0       # box around the post footprint, mm past the post on each side


def to_manifold(t):
    return m3.Manifold(m3.Mesh(vert_properties=np.asarray(t.vertices, np.float32),
                               tri_verts=np.asarray(t.faces, np.uint32)))


def to_trimesh(m):
    mm = m.to_mesh()
    return trimesh.Trimesh(mm.vert_properties[:, :3], mm.tri_verts)


def post_box(body):
    """The tallest piece above POST_Z is the post; box its footprint."""
    above, _ = to_manifold(body).split_by_plane([0, 0, 1], POST_Z)
    pieces = to_trimesh(above).split(only_watertight=False)
    post = max(pieces, key=lambda p: p.bounds[1][2])
    (x0, y0, _), (x1, y1, _) = post.bounds
    return m3.Manifold.cube([x1 - x0 + 2 * POST_MARGIN, y1 - y0 + 2 * POST_MARGIN, 1000.0]).translate(
        [x0 - POST_MARGIN, y0 - POST_MARGIN, POST_Z])


def model_xml(parts):
    res, comps = [], []
    for i, (name, t) in enumerate(parts, 1):
        v = "".join('<vertex x="%.5f" y="%.5f" z="%.5f"/>' % tuple(p) for p in t.vertices)
        f = "".join('<triangle v1="%d" v2="%d" v3="%d"/>' % tuple(tri) for tri in t.faces)
        res.append('<object id="%d" name="%s" type="model"><mesh><vertices>%s</vertices><triangles>%s</triangles>'
                   '</mesh></object>' % (i, name, v, f))
        comps.append('<component objectid="%d"/>' % i)
    oid = len(parts) + 1
    res.append('<object id="%d" name="foot" type="model"><components>%s</components></object>' % (oid, "".join(comps)))
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" '
            'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><metadata name="Title">foot</metadata>'
            '<resources>%s</resources><build><item objectid="%d"/></build></model>' % ("".join(res), oid))


def write_3mf(path, parts):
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
        z.writestr("3D/3dmodel.model", model_xml(parts))


def main(folder):
    body = trimesh.load(folder + "/foot_body.stl")
    inlay = trimesh.load(folder + "/foot_inlay.stl")
    whole, box = to_manifold(body), post_box(body)
    gold, post = to_trimesh(whole - box), to_trimesh(whole ^ box)
    for name, t in (("gold", gold), ("post", post)):
        assert t.is_watertight, name + " is not closed"
        print("%s: z %.1f-%.1f, %.1f cm3" % (name, t.bounds[0][2], t.bounds[1][2], t.volume / 1000.0))
    gold.export(folder + "/foot_gold.stl")
    post.export(folder + "/foot_post.stl")
    write_3mf(folder + "/foot.3mf", [("body_GOLD", gold), ("goats_WHITE", inlay), ("post_BLACK", post)])


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) > 1 else "out/print")
