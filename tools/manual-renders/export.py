"""
Exports the base parts, the stand-ins for the bought parts and the wiring (make_hardware() and make_wiring() in the
macro, the same shapes as in the model's Hardware and Wiring groups) as STL meshes in their assembled positions, for
the assembly manual renders. Run with
  freecadcmd tools/manual-renders/export.py
then render with `node shoot.js` (see README.md).
"""
import json
import math
import os
import sys

try:
    HERE = os.path.dirname(os.path.abspath(__file__))
except NameError:
    HERE = os.path.dirname(os.path.abspath(sys.argv[-1]))
MACRO = os.path.join(HERE, "..", "..", "beer_tower_base.FCMacro")
OUT = os.path.join(HERE, "meshes")
os.makedirs(OUT, exist_ok=True)
src = open(MACRO).read().rsplit("\nmain()", 1)[0]
g = {"__file__": MACRO, "__name__": "m"}
exec(src, g)
globals().update({k: v for k, v in g.items() if not k.startswith("__")})
import Part, MeshPart

def save(name, shape):
    mesh = MeshPart.meshFromShape(Shape=shape, LinearDeflection=0.15, AngularDeflection=0.3, Relative=False)
    mesh.write(os.path.join(OUT, name + ".stl"))

cup_body, cup_inlay, cup_glow = make_cup()
parts = {
    "foot_body": make_foot(), "foot_inlay": fuse_all(foot_inlays()), "column_body": make_column(),
    "halo_ring": make_halo(), "cup_body": cup_body, "cup_inlay": cup_inlay, "cup_glow": cup_glow,
    "tap_sensor_arm": make_sensor_arm(), "slip_ring_key": make_slip_key(),
}
plate = make_glass_plate()
for n, i in enumerate(GLASS_PLATE_GAPS):
    parts["glass_plate_%d" % n] = rotated(plate, GAP_ANGLES[i] - GAP_ANGLES[0])
if DRIVE_ENABLED:
    # the drive parts, a table under the wheels, and a section of pod a and its wheel along the axle line, keeping
    # the half away from the caster so the cut face looks at it
    parts.update(dict(drive_parts()))
    parts["drive_table"] = Part.makeBox(800, 800, 3, Vec(-400, -400, -GROUND_CLEARANCE - 3))
tower, tube, tap, glass, badges = make_ghosts()
parts.update({"ghost_tower": tower, "ghost_tube": tube, "ghost_tap": tap, "ghost_glass": glass,
              "ghost_badges": badges})
CUP_ROT = GAP_ANGLES[0]

# the bought parts and the wiring, as the macro puts them in the model's Hardware and Wiring groups
hw = {name: shape for name, shape, _ in make_hardware()}
wiring = make_wiring()
hw.update({name: shape for name, shape, _ in wiring})
wire_runs = {}
for name, _, _ in wiring:
    if name.startswith("wire_"):
        wire_runs.setdefault(name[5:].rsplit("_", 1)[0], []).append(name)
# the lit logo faces, for the glowing logo picture
logo_span = cup_logo()[1]
box_span = glow_box_span(logo_span)
band_h = max(LOGO_GOAT_H, LOGO_TEXT_H) + 2
wedges = [rotated(Part.makeCylinder(COLUMN_R_END + 1, band_h, Vec(0, 0, Z_CUP0 + LOGO_Z - band_h / 2), Vec(0, 0, 1), box_span), CUP_ROT + a - box_span / 2)
          for a in logo_angles()]
hw["logo_face"] = cup_inlay.common(fuse_all(wedges)).removeSplitter()
hw["inlay_rest"] = cup_inlay.cut(hw["logo_face"])

# halo close-up: the column top, halo, strip and magnets cut through the halo LED nearest the first detent magnet,
# keeping a 50 deg wedge of r 54-80 on the higher-angle side, so the cut faces are solid in the render
halo_span, halo_a0 = halo_strip_span()
halo_pcb_ro = HALO_LED_R + HALO_LED_PCB_T / 2
z_halo0 = Z_COL_TOP - HALO_SEAT
halo_chip_angles = [(halo_a0 + (k + 0.5) * HALO_LED_PITCH / HALO_LED_R * 180 / math.pi) % 360.0 for k in range(HALO_LEDS)]
HALO_SEC = min(halo_chip_angles, key=lambda a: angle_gap(a, GAP_ANGLES[0]))
sec_wedge = rotated(Part.makeCylinder(80, 30, Vec(0, 0, Z_COL_TOP - 15), Vec(0, 0, 1), 50).cut(
    Part.makeCylinder(54, 30, Vec(0, 0, Z_COL_TOP - 15))), HALO_SEC)
for name, shape in (("column_body", parts["column_body"]), ("halo_ring", parts["halo_ring"]), ("magnets_halo", hw["magnets_halo"]),
                    ("pos_switches", hw["pos_switches"]), ("halo_strip", hw["halo_strip"]), ("halo_chips", hw["halo_chips"])):
    hw[name + "_sec"] = shape.common(sec_wedge)
# light fan from the cut LED out through the thin outer skin and a little past it, just in front of the cut face
# (drawn translucent)
chip_ro = halo_pcb_ro + HALO_LED_CHIP_H
z_chip = z_halo0 + HALO_LED_STRIP_W / 2
fan_r = COLUMN_R_END + 3.0
fan = Part.Face(Part.makePolygon([Vec(chip_ro, 0, z_chip - 0.6), Vec(chip_ro, 0, z_chip + 0.6), Vec(fan_r, 0, z_chip + 2.6),
                                  Vec(fan_r, 0, z_chip - 2.6), Vec(chip_ro, 0, z_chip - 0.6)])).extrude(Vec(0, 0.15, 0))
hw["halo_light_sec"] = rotated(fan.translate(Vec(0, -0.3, 0)), HALO_SEC)

if DRIVE_ENABLED:
    half = to_drive(Part.makeBox(300, 600, 200, Vec(-300 - AXLE_X, -300, -100)))
    for name in ("foot_body", "drive_pod_a", "drive_wheel_adapter", "drive_wheel_stub"):
        hw[name + "_dsec"] = parts[name].common(half)
    for name in ("drive_tyres", "drive_rims", "drive_motors", "drive_m3", "ballast", "drive_cliff_heads"):
        hw[name + "_dsec"] = hw[name].common(half)

for k, v in list(parts.items()) + list(hw.items()):
    save(k, v)

info = dict(RAISE=RAISE, Z_CUP0=Z_CUP0, Z_COL_TOP=Z_COL_TOP, Z_COL_BOT=Z_COL_BOT, Z_POST_TOP=Z_POST_TOP,
            Z_PLATE=Z_PLATE, USB_Z=USB_Z, SWITCH_Z=SWITCH_Z, CUP_ROT=CUP_ROT, GAP_ANGLES=GAP_ANGLES,
            ACCESS=ACCESS_ANGLE + CUP_ROT, INNER_PCD=INNER_HOLE_PCD, channel=sensor_channel_angle() + CUP_ROT,
            SOCKET_R=SOCKET_R, CELL_ANGLES=LOAD_CELL_ANGLES, Z_DOME_TOP=Z_DOME_TOP, SPEAKER_ANGLE=SPEAKER_ANGLE, GLOW_FEED=GLOW_FEED_ANGLE + CUP_ROT, GLOW_BOX_RI=GLOW_BOX_RI, LOGO_ANGLES=[a + CUP_ROT for a in logo_angles()], SPEAKER_Z=SPEAKER_Z, SLIP_TIP_Z=SLIP_TIP_Z, TAP_SHANK_Z=TAP_SHANK_Z, SENSOR_Z=SENSOR_Z,
            POS_ANGLES=position_angles(), POS_HOLE_R=POS_HOLE_R,
            HALO_LEDS=HALO_LEDS, HALO_LED_FEED=HALO_LED_FEED_ANGLE, HALO_SEC=HALO_SEC, HALO_LED_R=HALO_LED_R, LED_WIRE_POS_R=LED_WIRE_POS_R,
            WIRES=wire_runs, DRIVE=DRIVE_ENABLED, DRIVE_ROT=DRIVE_ROT, GROUND_CLEARANCE=GROUND_CLEARANCE,
            AXLE_X=AXLE_X, AXLE_Z=AXLE_Z, WHEEL_Y=WHEEL_Y, CASTER_X=CASTER_X, SKID_X=skid_x(), SKID_H=skid_boss_h())
json.dump(info, open(os.path.join(OUT, "info.json"), "w"), indent=1)
print("OK", info)
