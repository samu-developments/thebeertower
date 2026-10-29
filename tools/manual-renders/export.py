"""
Exports the base parts and simple stand-ins for the bought parts (screws, inserts, bearing, magnets, electronics)
as STL meshes in their assembled positions, for the assembly manual renders. Run with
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
tower, tube, tap, glass, badges = make_ghosts()
parts.update({"ghost_tower": tower, "ghost_tube": tube, "ghost_tap": tap, "ghost_glass": glass,
              "ghost_badges": badges})
CUP_ROT = GAP_ANGLES[0]

def zcyl(r, h, x, y, z):
    return Part.makeCylinder(r, h, Vec(x, y, z))

def screw_down(x, y, z_head_top, length, d, head_d, head_h, button=False):
    """head on top at z_head_top, shank pointing down"""
    head = zcyl(head_d / 2, head_h, x, y, z_head_top - head_h)
    if button:
        head = Part.makeSphere(head_d / 2 * 1.05, Vec(x, y, z_head_top - head_d / 2 * 1.05)).common(head)
    return head.fuse(zcyl(d / 2, length, x, y, z_head_top - head_h - length))

def screw_up(x, y, z_head_bot, length, d, head_d, head_h, button=False):
    head = zcyl(head_d / 2, head_h, x, y, z_head_bot)
    if button:
        head = Part.makeSphere(head_d / 2 * 1.05, Vec(x, y, z_head_bot + head_d / 2 * 1.05)).common(head)
    return head.fuse(zcyl(d / 2, length, x, y, z_head_bot + head_h))

hw = {}
# M5 column bolts, from below, head top at counterbore depth
hw["m5_column"] = fuse_all([screw_up(*polar(BOLT_POS_R, a), BOLT_CBORE_DEPTH - 2.75, 12, 5, 9.5, 2.75, True) for a in LOBE_ANGLES])
hw["ins_m5_column"] = fuse_all([zcyl(3.4, 8, *polar(BOLT_POS_R, a), Z_COL_BOT).cut(zcyl(2.5, 8, *polar(BOLT_POS_R, a), Z_COL_BOT))
                               for a in LOBE_ANGLES])
pb, pi = [], []
for i in GLASS_PLATE_GAPS:
    for x, y in glass_plate_bolts():
        bx, by = x * math.cos(math.radians(GAP_ANGLES[i])) - y * math.sin(math.radians(GAP_ANGLES[i])), x * math.sin(math.radians(GAP_ANGLES[i])) + y * math.cos(math.radians(GAP_ANGLES[i]))
        pb.append(screw_up(bx, by, GLASS_PLATE_CBORE_DEPTH - 2.75, 12, 5, 9.5, 2.75, True))
        pi.append(zcyl(3.4, 8, bx, by, GLASS_PLATE_T).cut(zcyl(2.5, 8, bx, by, GLASS_PLATE_T)))
hw["m5_plates"] = fuse_all(pb); hw["ins_m5_plates"] = fuse_all(pi)

# bearing
r_split = (BEARING_ID / 2 + BEARING_OD / 2) / 2
zb = Z_COL_TOP + WASHER_T
inner = ring(r_split - 0.5, BEARING_ID / 2, BEARING_H, zb)
outer = ring(BEARING_OD / 2, r_split + 0.5, BEARING_H, zb)
inner = cut_all(inner, holes_on_circle(1.7, BEARING_H, INNER_HOLE_PCD, INNER_HOLE_N, 0.0, zb))
outer = cut_all(outer, holes_on_circle(1.7, BEARING_H, OUTER_HOLE_PCD, OUTER_HOLE_N, OUTER_HOLE_ANGLE + CUP_ROT, zb))
hw["bearing_inner"] = inner; hw["bearing_outer"] = outer
# inner-ring screws: head on top of inner ring (in cup relief), down into column inserts
hw["m3_inner"] = fuse_all([screw_down(*polar(INNER_HOLE_PCD / 2, i * 90.0), zb + BEARING_H + SCREW_HEAD_H, 10, 3, 5.5, 3) for i in range(4)])
hw["washer_inner"] = fuse_all([zcyl(3.5, WASHER_T, *polar(INNER_HOLE_PCD / 2, i * 90.0), Z_COL_TOP).cut(zcyl(1.6, 1, *polar(INNER_HOLE_PCD / 2, i * 90.0), Z_COL_TOP)) for i in range(4)])
hw["ins_m3_column"] = fuse_all([zcyl(2.25, 4, *polar(INNER_HOLE_PCD / 2, i * 90.0), Z_COL_TOP - 4).cut(zcyl(1.5, 4, *polar(INNER_HOLE_PCD / 2, i * 90.0), Z_COL_TOP - 4)) for i in range(4)])
oa = [OUTER_HOLE_ANGLE + CUP_ROT + i * 90.0 for i in range(4)]
hw["m3_outer"] = fuse_all([screw_up(*polar(OUTER_HOLE_PCD / 2, a), zb - SCREW_HEAD_H, 10, 3, 5.5, 3) for a in oa])
hw["washer_outer"] = fuse_all([zcyl(3.5, WASHER_T, *polar(OUTER_HOLE_PCD / 2, a), Z_CUP0 - WASHER_T).cut(zcyl(1.6, 1, *polar(OUTER_HOLE_PCD / 2, a), Z_CUP0 - WASHER_T)) for a in oa])
hw["ins_m3_cup"] = fuse_all([zcyl(2.25, 4, *polar(OUTER_HOLE_PCD / 2, a), Z_CUP0).cut(zcyl(1.5, 4, *polar(OUTER_HOLE_PCD / 2, a), Z_CUP0)) for a in oa])
# magnets
z_halo_top = Z_COL_TOP - HALO_SEAT + HALO_H
hw["magnets_halo"] = fuse_all([zcyl(3, 3, *polar(MAGNET_POS_R, a), z_halo_top - 3) for a in GAP_ANGLES])
hw["magnets_cup"] = fuse_all([zcyl(3, 3, *polar(MAGNET_POS_R, CUP_ROT + i * 120.0), Z_CUP0) for i in range(3)])
hw["magnet_marker"] = zcyl(3, 3, *polar(MAGNET_POS_R, CUP_ROT + POS_MARKER_DEG), Z_CUP0)
# A3144 glass position switches lying flat at the top of their halo pockets, legs bent down to the column top
sw_top = z_halo_top - POS_SKIN
sw = Part.makeBox(3.0, 4.0, 1.5, Vec(MAGNET_POS_R - 1.5, -2.0, sw_top - 1.5))
for dy in (-1.27, 0.0, 1.27):
    sw = sw.fuse(Part.makeBox(1.6, 0.45, 0.4, Vec(MAGNET_POS_R - 3.1, dy - 0.22, sw_top - 1.0)))
    sw = sw.fuse(Part.makeBox(0.45, 0.45, sw_top - Z_COL_TOP + 0.5, Vec(MAGNET_POS_R - 3.1, dy - 0.22, Z_COL_TOP - 1.5)))
hw["pos_switches"] = fuse_all([rotated(sw, a) for a in position_angles()])
# halo LED strip standing on its edge in the halo slot, LEDs facing out with their tips on the outer slot wall (the
# bent strip springs outward), PCB HALO_LED_CHIP_H inside it; its ends meet at the feed angle
z_halo0 = Z_COL_TOP - HALO_SEAT
halo_pcb_ri = HALO_LED_R - HALO_LED_PCB_T / 2
halo_pcb_ro = HALO_LED_R + HALO_LED_PCB_T / 2
halo_span = HALO_LEDS * HALO_LED_PITCH / HALO_LED_R * 180 / math.pi
halo_band = ring(halo_pcb_ro, halo_pcb_ri, HALO_LED_STRIP_W, z_halo0).common(
    Part.makeCylinder(HALO_LED_R + 1, HALO_LED_STRIP_W, Vec(0, 0, z_halo0), Vec(0, 0, 1), halo_span))
hw["halo_strip"] = rotated(halo_band, HALO_LED_FEED_ANGLE + (360.0 - halo_span) / 2)
hw["halo_chips"] = fuse_all([rotated(Part.makeBox(HALO_LED_CHIP_H, 2.0, 2.0,
                                                  Vec(halo_pcb_ro, -1.0, z_halo0 + HALO_LED_STRIP_W / 2 - 1.0)),
                                     HALO_LED_FEED_ANGLE + (k + 0.5) * HALO_LED_PITCH / HALO_LED_R * 180 / math.pi + (360.0 - halo_span) / 2)
                             for k in range(HALO_LEDS)])
# uplight LED ring in the cup floor pocket, LEDs up
z_ring = RAISE - UPLIGHT_POCKET_DEPTH
hw["led_ring"] = ring(UPLIGHT_D / 2, UPLIGHT_ID / 2, 1.6, z_ring)
hw["led_chips"] = fuse_all([Part.makeBox(5, 5, 1.6, Vec(-2.5, -2.5, z_ring + 1.6)).translate(Vec(*polar((UPLIGHT_D + UPLIGHT_ID) / 4, i * 360.0 / UPLIGHT_N), 0)) for i in range(UPLIGHT_N)])
# logo LED strips on the back wall of each light box, LEDs facing out
logo_span = cup_logo()[1]
n_glow = glow_leds_per_logo(logo_span)
z_strip = Z_CUP0 + LOGO_Z
strips, chips = [], []
for a in logo_angles():
    span = (n_glow - 0.2) * GLOW_LED_PITCH / GLOW_BOX_RI * 180 / math.pi
    band = ring(GLOW_BOX_RI + 0.4, GLOW_BOX_RI, GLOW_STRIP_W, z_strip - GLOW_STRIP_W / 2).common(
        Part.makeCylinder(GLOW_BOX_RI + 1, GLOW_STRIP_W, Vec(0, 0, z_strip - GLOW_STRIP_W / 2), Vec(0, 0, 1), span))
    strips.append(rotated(band, CUP_ROT + a - span / 2))
    for k in range(n_glow):
        ang = CUP_ROT + a + (k - (n_glow - 1) / 2) * GLOW_LED_PITCH / GLOW_BOX_RI * 180 / math.pi
        chips.append(rotated(Part.makeBox(1.6, 5, 5, Vec(GLOW_BOX_RI + 0.4, -2.5, z_strip - 2.5)), ang))
hw["logo_strips"] = fuse_all(strips); hw["logo_chips"] = fuse_all(chips)
box_span = glow_box_span(logo_span)
band_h = max(LOGO_GOAT_H, LOGO_TEXT_H) + 2
wedges = [rotated(Part.makeCylinder(COLUMN_R_END + 1, band_h, Vec(0, 0, Z_CUP0 + LOGO_Z - band_h / 2), Vec(0, 0, 1), box_span), CUP_ROT + a - box_span / 2)
          for a in logo_angles()]
hw["logo_face"] = cup_inlay.common(fuse_all(wedges)).removeSplitter()
hw["inlay_rest"] = cup_inlay.cut(hw["logo_face"])
# slip ring
housing_top = Z_CUP0 + SLIP_FLANGE_T
hw["slip_ring"] = fuse_all([zcyl(SLIP_FLANGE_D / 2, SLIP_FLANGE_T, 0, 0, Z_CUP0),
                            zcyl(6.25, SLIP_L - SLIP_ROTOR_L - SLIP_FLANGE_T, 0, 0, SLIP_TIP_Z + SLIP_ROTOR_L),
                            zcyl(SLIP_ROTOR_D / 2, SLIP_ROTOR_L, 0, 0, SLIP_TIP_Z)])
# battery holder: 2 cells vertical side by side at 180 deg, back against the post
bx0 = -(POST_R + 1.0)
holder = Part.makeBox(21, 42, 78, Vec(bx0 - 21, -21, 28)).cut(Part.makeBox(19, 39, 70, Vec(bx0 - 22, -19.5, 32)))
hw["battery_holder"] = holder
hw["cells"] = fuse_all([zcyl(9.2, 66, bx0 - 11.0, s * 10.0, 34) for s in (-1, 1)])
# Lolin S3 Pro (65.3 x 25.4) at 90 deg, upright on the post, USB-C down, module and antenna up
ex = POST_R + 1.0
hw["esp32_board"] = Part.makeBox(25.4, 1.2, 65.3, Vec(-12.7, ex, 25))
hw["esp32_parts"] = fuse_all([Part.makeBox(9, 3.2, 7.5, Vec(-4.5, ex + 1.2, 25 - 1.0)),      # USB-C
                              Part.makeBox(14, 2.0, 15, Vec(-7, ex + 1.2, 34)),               # microSD socket
                              Part.makeBox(18, 3.1, 25.5, Vec(-9, ex + 1.2, 90.3 - 25.5))])   # ESP32-S3 module
# charger at 0 deg, USB-C in the column slot
cx_out = 50.5
charger_board = Part.makeBox(22, 18, 1.6, Vec(cx_out - 22, -9, USB_Z - 1.6 - 1.6))
charger_usb = Part.makeBox(7.3, 8.9, 3.2, Vec(cx_out - 1.5, -4.45, USB_Z - 1.6))
hw["charger_board"] = charger_board; hw["charger_usb"] = charger_usb
# MAX98357A amp on the post face under the charger side (0 deg), between the zip-tie slots;
# board in the YZ plane, screw terminal up
hw["amp_board"] = Part.makeBox(1.2, 17.8, 19.3, Vec(ex, -8.9, 64))
hw["amp_parts"] = fuse_all([Part.makeBox(6.5, 8, 6, Vec(ex + 1.2, -4, 76)),                 # speaker terminal
                            Part.makeBox(0.8, 3, 3, Vec(ex + 1.2, -1.5, 68))])               # chip
xs = speaker_face_x() + SPEAKER_SEAT
spk = Part.makeCylinder(SPEAKER_D / 2, 2.5, Vec(xs - 2.5, 0, SPEAKER_Z), Vec(1, 0, 0)).fuse(
      Part.makeCone(SPEAKER_D / 2 - 1.5, 12.0, 6.0, Vec(xs - 2.5, 0, SPEAKER_Z), Vec(-1, 0, 0))).fuse(
      Part.makeCylinder(11.0, SPEAKER_DEPTH - 8.5, Vec(xs - SPEAKER_DEPTH, 0, SPEAKER_Z), Vec(1, 0, 0)))
hw["speaker"] = rotated(spk, SPEAKER_ANGLE)
# INMP441 microphone module on the flat spot inside the wall at MIC_ANGLE, its sound port over the hole
xm = mic_flat_x()
mic = Part.makeBox(1.2, 14, 14, Vec(xm - 1.2, -7, MIC_Z - 7)).fuse(
      Part.makeBox(2.5, 14, 2.5, Vec(xm - 3.7, -7, MIC_Z - 7)))                                   # pin header
hw["mic"] = rotated(mic, MIC_ANGLE)
# toggle switch through the column at SWITCH_Z, beside the USB slot
sw_r = column_radius((SWITCH_Z - Z_COL_BOT) / (Z_COL_TOP - Z_COL_BOT)) - COLUMN_WALL - FLUTE_AMP - 1.0
sw = Part.makeBox(10, 13, 10, Vec(sw_r - 10, -6.5, SWITCH_Z - 5)).fuse(
     Part.makeCylinder(3, 12, Vec(sw_r, 0, SWITCH_Z), Vec(1, 0, 0))).fuse(
     Part.makeCylinder(1.5, 11, Vec(sw_r + 12, 0, SWITCH_Z), Vec(1, 0, 0.25)))
sw = rotated(sw, PORT_ANGLE + SWITCH_ANGLE)
hw["switch"] = sw
# load cells on their pedestals, M5 screws up into the fixed ends, domed M5 heads in the free ends; HX711 on the post at 270
hw["load_cells"] = fuse_all(load_cells())
fixed_s, free_s = cell_hole_s()
cbore = Z_CELL0 - (12.0 - CELL_SCREW_ENGAGE)
hw["m5_cells"] = fuse_all([screw_up(*cell_point(a, s), cbore - 2.75, 12, 5, 9.5, 2.75, True) for a in LOAD_CELL_ANGLES for s in fixed_s])
hw["cell_domes"] = fuse_all([screw_down(*cell_point(a, free_s[0]), Z_DOME_TOP, 12, 5, 9.5, 2.75, True) for a in LOAD_CELL_ANGLES])
hx = Part.makeBox(1.6, 21, 34, Vec(POST_R + 1.0, -10.5, Z_CELL0 + 2.0)).fuse(
     Part.makeBox(3.0, 12, 12, Vec(POST_R + 2.6, -6, Z_CELL0 + 13.0)))
hw["hx711"] = rotated(hx, 270.0)
# lead shot + cork
foot2d = trefoil_face()
hw["cork"] = foot2d.extrude(Vec(0, 0, 2)).fuse(fuse_all([parts["glass_plate_%d" % n].common(Part.makeBox(400, 400, 2, Vec(-200, -200, 0))) for n in range(3)])).translate(Vec(0, 0, -2))

# halo close-up: the column top, halo, strip and magnets cut through the halo LED nearest the first detent magnet,
# keeping a 50 deg wedge of r 54-80 on the higher-angle side, so the cut faces are solid in the render
halo_chip_angles = [(HALO_LED_FEED_ANGLE + (k + 0.5) * HALO_LED_PITCH / HALO_LED_R * 180 / math.pi + (360.0 - halo_span) / 2) % 360.0
                    for k in range(HALO_LEDS)]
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

for k, v in list(parts.items()) + list(hw.items()):
    save(k, v)

info = dict(RAISE=RAISE, Z_CUP0=Z_CUP0, Z_COL_TOP=Z_COL_TOP, Z_COL_BOT=Z_COL_BOT, Z_POST_TOP=Z_POST_TOP,
            Z_PLATE=Z_PLATE, USB_Z=USB_Z, SWITCH_Z=SWITCH_Z, CUP_ROT=CUP_ROT, GAP_ANGLES=GAP_ANGLES,
            ACCESS=ACCESS_ANGLE + CUP_ROT, INNER_PCD=INNER_HOLE_PCD, channel=sensor_channel_angle() + CUP_ROT,
            SOCKET_R=SOCKET_R, CELL_ANGLES=LOAD_CELL_ANGLES, Z_DOME_TOP=Z_DOME_TOP, SPEAKER_ANGLE=SPEAKER_ANGLE, GLOW_FEED=GLOW_FEED_ANGLE + CUP_ROT, GLOW_BOX_RI=GLOW_BOX_RI, LOGO_ANGLES=[a + CUP_ROT for a in logo_angles()], SPEAKER_Z=SPEAKER_Z, SLIP_TIP_Z=SLIP_TIP_Z, TAP_SHANK_Z=TAP_SHANK_Z, SENSOR_Z=SENSOR_Z,
            POS_ANGLES=position_angles(), POS_HOLE_R=POS_HOLE_R,
            HALO_LEDS=HALO_LEDS, HALO_LED_FEED=HALO_LED_FEED_ANGLE, HALO_SEC=HALO_SEC, HALO_LED_R=HALO_LED_R, LED_WIRE_POS_R=LED_WIRE_POS_R)
json.dump(info, open(os.path.join(OUT, "info.json"), "w"), indent=1)
print("OK", info)
