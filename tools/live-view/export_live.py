"""
Exports the parts the live view on the stats page shows (tools/live-view, firmware/web/tower.glb), in their
assembled positions with the tap over the first glass plate, at a coarse resolution. Run with
  freecadcmd tools/live-view/export_live.py
then  python3 tools/live-view/make_glb.py  (needs: pip install trimesh fast-simplification numpy shapely mapbox_earcut).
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
    # the column's swirl needs a close mesh: at the coarse one the twisted flutes broke up into flat shards
    lin, ang = (0.08, 0.15) if name == "column_body" else (0.25, 0.35) if fine else (0.6, 0.6)
    mesh = MeshPart.meshFromShape(Shape=shape, LinearDeflection=lin, AngularDeflection=ang, Relative=False)
    mesh.write(os.path.join(OUT, name + ".stl"))

b = load("beer_tower_base.FCMacro", "\nmain()")
cup_body, cup_inlay, cup_glow = b["make_cup"]()
parts = {"foot_body": b["make_foot"](), "foot_inlay": b["fuse_all"](b["foot_inlays"]()),
         "column_body": b["make_column"](), "halo_ring": b["make_halo"](), "cup_body": cup_body, "cup_inlay": cup_inlay}
plate = b["make_glass_plate"]()
for n, i in enumerate(b["GLASS_PLATE_GAPS"]):
    parts["glass_plate_%d" % n] = b["rotated"](plate, b["GAP_ANGLES"][i] - b["GAP_ANGLES"][0])
tower, tube, tap, glass, badges = b["make_ghosts"]()
tap, _ = b["make_tap"](True)      # the lever apart, so the page can tip it as the tap opens
# The lever anew, with its real open ring head: the macro's head is flush with the lever's sides, and those coincident
# faces meshed as a lid over the goat inserts. Here the ring stands 0.6 proud and is bored through behind the inserts.
P, V = b["Part"], b["Vec"]
hw, zc = b["lever_half_width"](b["LEVER_BADGE_Z"]), b["RAISE"] + b["TAP_SHANK_Z"] + b["LEVER_BADGE_Z"]
xc = b["LEVER_PIVOT_R"] + b["LEVER_BADGE_X"]


def across(r, half):
    return P.makeCylinder(r, 2 * half, V(xc, -half, zc), V(0, 1, 0))


tap_lever = P.makeLoft([b["lever_section"](*p) for p in b["LEVER_PROFILE"]], True, False)
tap_lever = tap_lever.cut(across(b["LEVER_BADGE_D"] / 2 + 0.45, hw + 2)).fuse(
    across(b["LEVER_HEAD_R"] + 0.5, hw + 0.6).cut(across(b["LEVER_BADGE_D"] / 2 + 0.45, hw + 2)))
tap_lever = tap_lever.fuse(across(b["LEVER_BADGE_D"] / 2 + 0.6, hw - b["LEVER_BADGE_T"] - 0.1).cut(across(9.5, hw)))
tap_lever = b["rotated"](tap_lever, b["GAP_ANGLES"][0])
parts.update({"tower": tower, "tube": tube, "tap": tap, "tap_lever": tap_lever, "glass": glass, "lever_badges": badges})
# The column as seen from outside: the macro's own twisted skin with its real openings (grille, USB, switch, mic), but
# solid inside, so every triangle goes to the swirl and none to the bore and bosses.
skin = b["column_outer"]()
usb = b["rotated"](P.makeBox(30.0, b["USB_W"], b["USB_H"], V(48.0, -b["USB_W"] / 2, b["USB_Z"] - b["USB_H"] / 2)), b["PORT_ANGLE"])
switch = b["rotated"](P.makeCylinder(b["SWITCH_D"] / 2, 30.0, V(48.0, 0, b["SWITCH_Z"]), V(1, 0, 0)), b["PORT_ANGLE"] + b["SWITCH_ANGLE"])
holes = [usb, switch] + list(b["speaker_mount"](skin)[1]) + list(b["mic_cuts"]())
holes.append(b["ring"](b["COLUMN_R_END"] + 1.0, b["HALO_RI"] - 0.2, b["HALO_SEAT"], b["Z_COL_TOP"] - b["HALO_SEAT"]))   # halo seat
core = P.makeCylinder(43.0, b["Z_COL_TOP"] - b["Z_COL_BOT"] - 1.0, V(0, 0, b["Z_COL_BOT"] + 0.5))
column = b["cut_all"](skin, holes).fuse(core)
assert column.isValid() and len(column.Solids) == 1
parts["column_body"] = column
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
# the top: the cover's body stands in for the original cap, with the goat statue (beer_tower_badge.FCMacro, disc +
# GOAT text + pedestal) on it, its front (text, -y in the macro) turned to the tap. The downloaded goat figure is
# not in the repo: tools/live-view/make_goat_glb.py makes goat.glb for the page from your own copy.
cap = cover["cover_body"].copy()
cap.translate(Vec(0, 0, rim))
parts["cover_body"] = cap
cap_top = rim + c["COVER_H"]
sm = load("beer_tower_badge.FCMacro", "\nmain()")
statue = {"cover_statue_disc": sm["make_statue_disc"](), "cover_statue_text": sm["make_statue_text"](),
          "cover_statue_pedestal": sm["make_statue_pedestal"]()}
STATUE_TURN = b["GAP_ANGLES"][0] - 270.0
STATUE_Z = cap_top - sm["RECESS_DEPTH"]           # macro z 0 = the recess floor, 1 mm under the cap top
for name, shape in statue.items():
    shape = shape.copy()
    shape.rotate(Vec(0, 0, 0), Vec(0, 0, 1), STATUE_TURN)
    shape.translate(Vec(0, 0, STATUE_Z))
    parts[name] = shape

for k, v in parts.items():
    save(k, v, fine=k.startswith(("logo_", "goat_", "tap_lever", "cover_inlay", "cover_statue", "foot_inlay", "lever", "tower", "cover_body", "foot_body", "cup_body")))

z_halo0 = b["Z_COL_TOP"] - b["HALO_SEAT"]
info = dict(
    CUP_ROT=cup_rot, GAP_ANGLES=b["GAP_ANGLES"], LOGO_ANGLES=[a + cup_rot for a in b["logo_angles"]()],
    LOGO_SPAN=box_span, HALO_LED_R=b["HALO_LED_R"], HALO_LED_Z=z_halo0 + b["HALO_LED_STRIP_W"] / 2,
    HALO_LED_FEED=b["HALO_LED_FEED_ANGLE"], Z_CUP0=b["Z_CUP0"], CUP_FLOOR=b["CUP_FLOOR"],
    UPLIGHT_R=(b["UPLIGHT_D"] + b["UPLIGHT_ID"]) / 4, UPLIGHT_Z=b["Z_CUP0"] + b["CUP_FLOOR"],
    RAISE=b["RAISE"], RIM=rim, TUBE_FLOOR=b["RAISE"] + b["TUBE_FLOOR_Z"], TUBE_R=b["tube_r"](b["TOWER_H"]) - b["TUBE_WALL"],
    TUBE_R_LOW=b["tube_r"](b["COLLAR_H"]) - b["TUBE_WALL"], SPOUT_X=b["spout_x"](), GLASS_Z=b["GLASS_Z"],
    LEVER_PIVOT_R=b["LEVER_PIVOT_R"], LEVER_PIVOT_Z=b["RAISE"] + b["TAP_SHANK_Z"],
    STATUE_TURN=STATUE_TURN, STATUE_Z=STATUE_Z, STATUE_PED_TOP=sm["statue_ped_top"](), STATUE_PED_XY=list(sm["statue_ped_xy"]()),
)
json.dump(info, open(os.path.join(OUT, "info.json"), "w"), indent=1)
print("OK", info)
