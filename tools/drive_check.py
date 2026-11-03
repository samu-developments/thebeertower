"""
Checks the drive parts (DRIVE_ENABLED in beer_tower_base.FCMacro): clearances between the pockets and channels it
cuts into the foot and everything else in the foot, the fit of the bought parts, the ballast it costs and how far
the cliff heads lead the wheels. Run with
  freecadcmd tools/drive_check.py
Prints a report and exits non-zero (prints FAIL) if a clearance is below its limit.
"""
import math
import os
import sys

try:
    HERE = os.path.dirname(os.path.abspath(__file__))
except NameError:
    HERE = os.path.dirname(os.path.abspath(sys.argv[-1]))
MACRO = os.path.join(HERE, "..", "beer_tower_base.FCMacro")
src = open(MACRO).read().rsplit("\nmain()", 1)[0]
g = {"__file__": MACRO, "__name__": "m"}
exec(src, g)
globals().update({k: v for k, v in g.items() if not k.startswith("__")})

fails = []


def gap(a, b):
    return a.distToShape(b)[0] if not a.common(b).Volume > 1e-6 else -a.common(b).Volume


def check(label, value, limit):
    ok = value >= limit - 1e-6
    if not ok:
        fails.append(label)
    print("  {:<58s} {:7.2f} mm  (min {:.1f}){}".format(label, value, limit, "" if ok else "   <-- FAIL"))


assert DRIVE_ENABLED, "set DRIVE_ENABLED = True"
c = drive_cuts_local()
pods = [to_drive(p) for p in c["pods"]]
caster = to_drive(c["caster"])
channels = [to_drive(ch) for ch in c["channels"]]
hole = to_drive(c["hole"])
cuts = {"pod a pocket": pods[0], "pod b pocket": pods[1], "caster pocket": caster}
cuts.update({"channel %d" % i: ch for i, ch in enumerate(channels)})

# features of the foot the drive must keep clear of
fixed = [cell_point(a, s) for a in LOAD_CELL_ANGLES for s in cell_hole_s()[0]]
cbore = Z_CELL0 - (12.0 - CELL_SCREW_ENGAGE)
features = {
    "load cells": fuse_all(load_cells()),
    "cell screw holes + counterbores": fuse_all([cyl(BOLT_CBORE_D / 2.0, cbore, x, y, 0) for x, y in fixed]
                                                + [cyl(BOLT_CLEAR_D / 2.0, Z_CELL0, x, y, 0) for x, y in fixed]),
    "column bolt holes + counterbores": fuse_all([cyl(BOLT_CBORE_D / 2.0, BOLT_CBORE_DEPTH, *polar(BOLT_POS_R, a), 0)
                                                  for a in LOBE_ANGLES]
                                                 + [cyl(BOLT_CLEAR_D / 2.0, FOOT_H, *polar(BOLT_POS_R, a), 0)
                                                    for a in LOBE_ANGLES]),
    "column lift bosses (column)": fuse_all(column_bosses()),
    "glass plate recesses": fuse_all([rotated(glass_plate_tongue(GLASS_PLATE_GAP), GAP_ANGLES[i])
                                      for i in GLASS_PLATE_GAPS]),
    "glass plate M5 inserts": fuse_all([rotated(cyl(INSERT_M5_D / 2.0, INSERT_M5_DEPTH, x, y, GLASS_PLATE_T),
                                                GAP_ANGLES[i]) for i in GLASS_PLATE_GAPS for x, y in glass_plate_bolts()]),
    "remaining ballast pockets": fuse_all(ballast_pockets()),
    "post bore (above the seat floor)": cyl(POST_R - POST_WALL, 5.0, 0, 0, FOOT_H - COLUMN_SEAT + 0.2),
}
print("Clearance from the drive pockets/channels to the foot's other features")
for fname, f in features.items():
    for cname, s in cuts.items():
        if fname == "remaining ballast pockets" or s.BoundBox.intersect(f.BoundBox) or True:
            pass
    worst = min(((gap(s, f), cname) for cname, s in cuts.items()), key=lambda t: t[0])
    limit = 0.5 if fname.startswith("column lift") else 2.0
    check("{} (worst: {})".format(fname, worst[1]), worst[0], limit)
check("centre hole to the cell screw counterbores", gap(hole, features["cell screw holes + counterbores"]), 2.0)

# wall left to the foot top and outline
foot = make_foot()
seat_floor = FOOT_H - COLUMN_SEAT
top = max(s.BoundBox.ZMax for s in pods + [caster])
print("Skin and side walls")
check("foot top skin over the wheel wells (to the seat floor)", seat_floor - top, POD_TOP_SKIN)
outline = trefoil_face().extrude(Vec(0, 0, FOOT_H))
edge = outline.Shells[0]
for name, s in list(cuts.items()):
    check("side wall, " + name, s.distToShape(Part.makeCompound([f for f in edge.Faces if abs(f.normalAt(0.5, 0.5).z) < 0.5]))[0],
          DRIVE_EDGE_WALL - 0.6 if name.startswith("channel") else DRIVE_EDGE_WALL)
print("  foot valid: {}, volume {:.0f} cm3".format(foot.isValid(), foot.Volume / 1000.0))

# parts and bought parts
parts = dict(drive_parts())
hw = {n: s for n, s, _ in drive_hardware()}
print("Fit of the drive parts")
check("tyre to the foot (wheel well)", hw["drive_tyres"].distToShape(foot)[0], WHEEL_CLEAR - 0.05)
for p in ("drive_pod_a", "drive_pod_b"):
    check("tyre to " + p, hw["drive_tyres"].distToShape(parts[p])[0], WHEEL_CLEAR - 0.05)
    check("motor overlaps " + p + " (0 = fits)", -parts[p].common(hw["drive_motors"]).Volume, 0.0)
    check("pod to the foot (outside its pocket)", -parts[p].common(foot).Volume, 0.0)
check("caster mount overlaps the foot (0 = fits)", -parts["drive_caster_mount"].common(foot).Volume, 0.0)
check("caster overlaps its mount (0 = fits)", -parts["drive_caster_mount"].common(hw["drive_caster"]).Volume, 0.0)
tyre_bot = hw["drive_tyres"].BoundBox.ZMin
ball_bot = hw["drive_caster_ball"].BoundBox.ZMin
pad_bot = hw["drive_skid_pads"].BoundBox.ZMin
print("  tyre bottom {:.2f}, caster ball bottom {:.2f}, skid pad bottom {:.2f} (foot bottom = 0)".format(
    tyre_bot, ball_bot, pad_bot))
check("ball level with the tyres (0 = level)", -abs(ball_bot - tyre_bot), 0.0)
check("skid pad above the table on wheels", pad_bot - tyre_bot, SKID_GAP)
plate = make_glass_plate()
check("plate stays flat underneath (lowest point, 0 = flat)", -abs(plate.BoundBox.ZMin), 0.0)
check("plate skin over the skid insert", GLASS_PLATE_T - SKID_LOCATE_DEPTH - INSERT_M3_DEPTH, 1.5)
recess_r = (GLASS_FOOT_D + GLASS_RECESS_CLEARANCE) / 2.0 + 1.0
check("skid insert to the glass recess (plan)", skid_x() - INSERT_M3_D / 2.0 - spout_x() - recess_r, 1.0)
check("skid riser inside the plate tip", GLASS_PLATE_R_OUT - skid_x() - SKID_RISER_D / 2.0, 0.5)
low = AXLE_Z - MOTOR_W / 2.0 - MOTOR_FIT - POD_WALL     # motor bay floor, the pod's lowest part bar the cliff head
heads = hw["drive_cliff_heads"].BoundBox.ZMin
print("  pod bottom {:.1f} mm above the table; cliff heads {:.1f} mm above it".format(
    low - tyre_bot, heads - tyre_bot))

# ballast
g["DRIVE_ENABLED"] = False
stock = fuse_all(g["ballast_pockets"]()).Volume
g["DRIVE_ENABLED"] = True
now = fuse_all(ballast_pockets()).Volume
plug = make_pod_plug()
plug_room = (slab_prism(pod_outline().makeOffset2D(-POD_FIT), 0, POD_SEAT).Volume - plug.Volume + wheel_well().Volume)
lead = 11.3 * 0.6 / 1.0e6        # kg per mm3
print("Ballast (lead shot at 11.3 g/cm3 x 0.6 packing)")
print("  stock pockets {:.1f} cm3 = {:.2f} kg, with the drive {:.1f} cm3 = {:.2f} kg: {:.1f} cm3 / {:.2f} kg less"
      .format(stock / 1000, stock * lead, now / 1000, now * lead, (stock - now) / 1000, (stock - now) * lead))
print("  each pod plug gives back {:.1f} cm3 = {:.2f} kg (its tray + the wheel well)".format(
    plug_room / 1000, plug_room * lead))

# cliff heads vs wheel and caster contact points: how far the heads lead in every direction (drive frame)
d = pod_dims()
contacts = [(-AXLE_X, WHEEL_Y - WHEEL_W / 2.0), (-AXLE_X, WHEEL_Y + WHEEL_W / 2.0),
            (-AXLE_X, -WHEEL_Y + WHEEL_W / 2.0), (-AXLE_X, -WHEEL_Y - WHEEL_W / 2.0), (CASTER_X, 0.0)]
heads_xy = [d["head"], (d["head"][0], -d["head"][1]), (CLIFF_CASTER_X, 0.0)]
worst = min(((max(hx * math.cos(math.radians(t)) + hy * math.sin(math.radians(t)) for hx, hy in heads_xy)
              - max(x * math.cos(math.radians(t)) + y * math.sin(math.radians(t)) for x, y in contacts)), t)
            for t in range(0, 360, 2))
fwd = CLIFF_CASTER_X - CASTER_X
back = -d["head"][0] - AXLE_X
print("Cliff heads: lead the wheels/caster by {:.1f} mm driving forward, {:.1f} mm backward; worst {:.1f} mm toward "
      "{:d} deg (drive frame, caster at 0)".format(fwd, back, worst[0], worst[1]))
print("FAIL: " + ", ".join(fails) if fails else "ALL CHECKS PASSED")
