"""
Turns the macros' STLs in out/ into print-ready files: every part turned to its print orientation, dropped onto the
bed (z = 0) and centred on a 256 x 256 mm plate (Bambu P2S). A multi-colour part becomes one 3MF object with one
sub-part per colour, so the slicer keeps the pieces aligned: give each sub-part its filament.

Run the macros first, then this, all with freecadcmd:
  freecadcmd beer_tower_base.FCMacro
  freecadcmd beer_tower_cover.FCMacro
  freecadcmd beer_tower_badge.FCMacro
  freecadcmd tools/print-files/make_print_files.py
Files go to out/print/ (3MF per print job, plus one STL per part). To rebuild only some jobs, set
PRINT_JOBS=tap_sensor_arm_and_key,cup (comma-separated job names) in the environment.
"""
import math
import os
import sys
import zipfile

import FreeCAD as App
import Mesh

try:
    HERE = os.path.dirname(os.path.abspath(__file__))
except NameError:
    HERE = os.path.dirname(os.path.abspath(sys.argv[-1]))
SRC = os.path.join(HERE, "..", "..", "out")
OUT = os.path.join(SRC, "print")
BED = 256.0
GAP = 8.0       # between objects that share a plate

AS_IS = ("x", 0)
FLIP = ("x", 180)          # upside down
FLAT_XPLUS = ("y", 90)     # the face pointing +x goes on the bed
FLAT_XMINUS = ("y", -90)   # the face pointing -x goes on the bed
FACE_YMINUS = ("x", 90)    # the face pointing -y goes on the bed
SENSOR_FACE_DOWN = [("z", -60), ("y", 90)]   # tap sensor clamp: undo its turn to the tap (60 deg), sensor face on the bed

# file name: list of objects on the plate; an object is (name, turn, [sub-parts]), sub-parts sharing one turn
JOBS = {
    "foot": [("foot", AS_IS, ["foot_body", "foot_inlay"])],
    "column": [("column", FLIP, ["column_body"])],
    "load_ring": [("load_ring", FLIP, ["load_ring"])],
    "cup": [("cup", AS_IS, ["cup_body", "cup_inlay", "cup_glow"])],
    "cup_spacer_ring": [("cup_spacer_ring", FLIP, ["cup_spacer_ring"])],
    "glass_plate": [("glass_plate", AS_IS, ["glass_plate"])],
    "cover": [("cover", FLIP, ["cover_body", "cover_inlay"])],
    "cover_floor": [("cover_floor", AS_IS, ["cover_floor"])],
    "cover_fit_test": [("cover_fit_test", FLIP, ["cover_fit_test"])],
    "cover_badge": [("cover_badge", FLIP, ["badge_body", "badge_inlay"])],
    "goat_head": [("goat_head_left", FLAT_XPLUS, ["goat_head_left", "goat_eye_left"]),
                  ("goat_head_right", FLAT_XMINUS, ["goat_head_right", "goat_eye_right"])],
    "goat_horns": [("goat_horn_left", FLAT_XPLUS, ["goat_horn_left"]),
                   ("goat_horn_right", FLAT_XMINUS, ["goat_horn_right"])],
    "goat_nose_bezel": [("goat_nose", FACE_YMINUS, ["goat_nose"]), ("goat_bezel", FLIP, ["goat_bezel"])],
    "tap_sensor_arm_and_key": [("tap_sensor_arm", SENSOR_FACE_DOWN, ["tap_sensor_arm"]),
                               ("slip_ring_key", AS_IS, ["slip_ring_key"])],
    "lever_badges_x2": [("lever_badge_1", AS_IS, ["lever_badge"]), ("lever_badge_2", AS_IS, ["lever_badge"])],
}


def turned(name, turn):
    mesh = Mesh.Mesh(os.path.join(SRC, name + ".stl"))
    for axis, deg in (turn if isinstance(turn, list) else [turn]):  # a list of turns is applied in order
        if deg:
            mat = App.Matrix()
            {"x": mat.rotateX, "y": mat.rotateY, "z": mat.rotateZ}[axis](math.radians(deg))
            mesh.transform(mat)
    return mesh


def place(job):
    """Turns each object, drops it on the bed and lays the objects out in a row, centred on the plate."""
    objects = []
    for obj_name, turn, subs in job:
        meshes = [turned(s, turn) for s in subs]
        box = _box(meshes)
        objects.append((obj_name, subs, meshes, box))
    width = sum(b.XLength for *_, b in objects) + GAP * (len(objects) - 1)
    x = BED / 2.0 - width / 2.0
    placed = []
    for obj_name, subs, meshes, box in objects:
        shift = App.Vector(x - box.XMin, BED / 2.0 - box.Center.y, -box.ZMin)
        for m in meshes:
            m.translate(shift.x, shift.y, shift.z)
        placed.append((obj_name, subs, meshes))
        x += box.XLength + GAP
    return placed


def model_xml(title, placed):
    res, items, oid = [], [], 1
    for obj_name, subs, meshes in placed:
        ids = []
        for sub, m in zip(subs, meshes):
            pts, faces = m.Topology
            v = "".join('<vertex x="%.5f" y="%.5f" z="%.5f"/>' % (p.x, p.y, p.z) for p in pts)
            t = "".join('<triangle v1="%d" v2="%d" v3="%d"/>' % f for f in faces)
            res.append('<object id="%d" name="%s" type="model"><mesh><vertices>%s</vertices><triangles>%s</triangles>'
                       '</mesh></object>' % (oid, sub, v, t))
            ids.append(oid)
            oid += 1
        comps = "".join('<component objectid="%d"/>' % i for i in ids)
        res.append('<object id="%d" name="%s" type="model"><components>%s</components></object>' % (oid, obj_name, comps))
        items.append('<item objectid="%d"/>' % oid)
        oid += 1
    return ('<?xml version="1.0" encoding="UTF-8"?>\n<model unit="millimeter" xml:lang="en-US" '
            'xmlns="http://schemas.microsoft.com/3dmanufacturing/core/2015/02"><metadata name="Title">%s</metadata>'
            '<resources>%s</resources><build>%s</build></model>' % (title, "".join(res), "".join(items)))


def write_3mf(path, title, placed):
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
        z.writestr("3D/3dmodel.model", model_xml(title, placed))


def main():
    os.makedirs(OUT, exist_ok=True)
    only = [j for j in os.environ.get("PRINT_JOBS", "").split(",") if j]
    for job_name, job in JOBS.items():
        if only and job_name not in only:
            continue
        placed = place(job)
        write_3mf(os.path.join(OUT, job_name + ".3mf"), job_name, placed)
        for obj_name, subs, meshes in placed:
            for sub, m in zip(subs, meshes):
                stl = sub if len(job) == 1 or len(subs) > 1 else obj_name
                m.write(os.path.join(OUT, stl + ".stl"))
        sizes = ["%s %.0f x %.0f x %.0f" % (o, _box(ms).XLength, _box(ms).YLength, _box(ms).ZLength)
                 for o, _, ms in placed]
        App.Console.PrintMessage("%s.3mf: %s\n" % (job_name, "; ".join(sizes)))


def _box(meshes):
    box = meshes[0].BoundBox
    for m in meshes[1:]:
        box.add(m.BoundBox)
    return box


main()
