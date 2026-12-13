"""
Exports the parts the live view on the stats page shows (tools/live-view, firmware/web/tower.glb), in their
assembled positions with the tap over the first glass plate, at a coarse resolution. Run with
  freecadcmd tools/live-view/export_live.py
then  python3 tools/live-view/make_glb.py  (needs: pip install trimesh fast-simplification numpy).
"""
import json
import math
import os
import sys

try:
    HERE = os.path.dirname(os.path.abspath(__file__))
except NameError:
    HERE = os.path.dirname(os.path.abspath(sys.argv[-1]))
ROOT = os.path.join(HERE, "..", "..")
OUT = os.path.join(HERE, "meshes")
os.makedirs(OUT, exist_ok=True)


def load(macro, tail):
    src = open(os.path.join(ROOT, macro)).read().rsplit(tail, 1)[0]
    g = {"__file__": os.path.join(ROOT, macro), "__name__": "m"}
    exec(src, g)
    return g


import FreeCAD as App
import MeshPart

def save(name, shape, fine=False):
    mesh = MeshPart.meshFromShape(Shape=shape, LinearDeflection=0.25 if fine else 0.6,
                                  AngularDeflection=0.35 if fine else 0.6, Relative=False)
    mesh.write(os.path.join(OUT, name + ".stl"))

b = load("beer_tower_base.FCMacro", "\nmain()")
cup_body, cup_inlay, cup_glow = b["make_cup"]()
parts = {"foot_body": b["make_foot"](), "foot_inlay": b["fuse_all"](b["foot_inlays"]()),
         "column_body": b["make_column"](), "halo_ring": b["make_halo"](), "cup_body": cup_body, "cup_inlay": cup_inlay}
plate = b["make_glass_plate"]()
for n, i in enumerate(b["GLASS_PLATE_GAPS"]):
    parts["glass_plate_%d" % n] = b["rotated"](plate, b["GAP_ANGLES"][i] - b["GAP_ANGLES"][0])
tower, tube, tap, glass, badges = b["make_ghosts"]()
parts.update({"tower": tower, "tube": tube, "tap": tap, "glass": glass, "lever_badges": badges})
# the lit logo faces (the part of the white inlay in front of each light box)
Part, Vec = b["Part"], b["Vec"]
logo_span = b["cup_logo"]()[1]
box_span = b["glow_box_span"](logo_span)
band_h = max(b["LOGO_GOAT_H"], b["LOGO_TEXT_H"]) + 2
cup_rot = b["GAP_ANGLES"][0]
for k, a in enumerate(b["logo_angles"]()):
    wedge = b["rotated"](Part.makeCylinder(b["COLUMN_R_END"] + 1, band_h, Vec(0, 0, b["Z_CUP0"] + b["LOGO_Z"] - band_h / 2),
                                           Vec(0, 0, 1), box_span), cup_rot + a - box_span / 2)
    parts["logo_%d" % k] = cup_inlay.common(wedge).removeSplitter()
    parts["cup_inlay"] = parts["cup_inlay"].cut(wedge)

c = load("beer_tower_cover.FCMacro", "\nmain()")
cover = c["build"]()
rim = b["RAISE"] + b["TOWER_H"]
for name in ("cover_body", "cover_inlay", "goat_head_left", "goat_head_right", "goat_eye_left", "goat_eye_right",
             "goat_horn_left", "goat_horn_right", "goat_nose", "goat_bezel"):
    shape = cover[name].copy()
    shape.translate(Vec(0, 0, rim))
    parts[name] = shape

for k, v in parts.items():
    save(k, v, fine=k.startswith(("logo_", "goat_", "cover_inlay", "foot_inlay", "lever")))

z_halo0 = b["Z_COL_TOP"] - b["HALO_SEAT"]
info = dict(
    CUP_ROT=cup_rot, GAP_ANGLES=b["GAP_ANGLES"], LOGO_ANGLES=[a + cup_rot for a in b["logo_angles"]()],
    LOGO_SPAN=box_span, HALO_LED_R=b["HALO_LED_R"], HALO_LED_Z=z_halo0 + b["HALO_LED_STRIP_W"] / 2,
    HALO_LED_FEED=b["HALO_LED_FEED_ANGLE"], Z_CUP0=b["Z_CUP0"], CUP_FLOOR=b["CUP_FLOOR"],
    UPLIGHT_R=(b["UPLIGHT_D"] + b["UPLIGHT_ID"]) / 4, UPLIGHT_Z=b["Z_CUP0"] + b["CUP_FLOOR"],
    RAISE=b["RAISE"], RIM=rim, TUBE_FLOOR=b["RAISE"] + b["TUBE_FLOOR_Z"], TUBE_R=b["tube_r"](b["TOWER_H"]) - b["TUBE_WALL"],
    TUBE_R_LOW=b["tube_r"](b["COLLAR_H"]) - b["TUBE_WALL"], SPOUT_X=b["spout_x"](), GLASS_Z=b["GLASS_Z"],
)
json.dump(info, open(os.path.join(OUT, "info.json"), "w"), indent=1)
print("OK", info)
