# 17. RC drive

Optional: makes the base a slow RC car. Two N20 gear motors drive LEGO Technic wheels from pods under two lobes, a
ball caster sits under the third, and three cliff sensors stop it at a table edge. Made by `beer_tower_base.FCMacro`
(`DRIVE_ENABLED = True`, the default). `DRIVE_ENABLED = False` builds the stock foot, byte for byte as before.

Everything that drives is a separate part, screwed into pockets that only open underneath. The foot's top and sides
are unchanged, so if you never fit wheels, put the pod plugs in and nobody can tell.

**Prints:** `drive_pod_a` + `drive_pod_b` (mirror images), `drive_caster_mount`, `drive_wheel_adapter` ×2,
`drive_wheel_stub` ×2, `drive_skid_riser` ×1 per glass plate. Without wheels: `drive_pod_plug_a` + `drive_pod_plug_b`.
The STLs are in place in the assembly; lay them flat in the slicer (pods and the caster mount top down).

## Layout

- Caster under the lobe at 240°, wheels under the lobes at 0° and 120° (`DRIVE_CASTER_LOBE`). This way none of the
  load cell screws gets in the way. The axles share one line, 44.5 mm from the centre on the side away from the
  caster (`AXLE_X`), with the wheels 75 mm either side (`WHEEL_Y`). The robot drives toward and away from the caster.
- The tyre (43.2 × 22, `WHEEL_D`, `WHEEL_W`) is taller than the 24 mm foot. Its well in the foot stops 3 mm under the
  column seat floor (`POD_TOP_SKIN`), so the axle is 4.1 mm below the foot bottom. **The whole base stands
  25.7 mm higher on wheels** (`GROUND_CLEARANCE`). There's 2 mm round each tyre (`WHEEL_CLEAR`).
- Wire channels under the foot, under the cork, run from each pod and the caster mount to a Ø10 hole up into the LED
  post, where the DRV8833 and the TCRT5000 boards go. Nothing touches the column, which floats on the load cells.

## Pod

- A 5 mm slab fills the pocket (`POD_SEAT`). Below the foot hang the motor bay, the two cheeks and the cliff head block.
- The N20 lies on edge (10 across, 12 tall) with its shaft on the axle line. It drops into the bay from the top
  before the pod goes in, and the foot closes it from above. Put a zip tie round it in one of the two bands round the
  bay. There's 4 mm behind it for the wires, which leave through the open top of the bay into the channel.
- The **wheel adapter** (printed) has a D hole for the 3 mm shaft, and a cross axle stub that pushes into the wheel hub.
- The far side of the wheel is held too: push the **wheel stub** (printed: cross stub + Ø4.8 pin) in from outside,
  through the bushing in the outer cheek and into the hub.
- 2× M3×10 from below into M3 inserts in the foot.

## Caster

A 15 mm ball transfer unit (`CASTER_*`, all **GUESS**: "CY-15A" style, 38 × 24 flange, 2 M3 holes 30 apart,
Ø24 × 12 cup, ball 8 mm below the flange). Measure yours and set them. The mount sets the ball bottom level with the
tyre bottoms. Its cup sits in a bore, with 2× M3×10 into inserts in the mount, and the mount takes 2× M3×10 into
the foot.

## Cliff sensors

Bare TCRT5000 heads look down from blocks on the pods and the caster mount, 3 mm above the table (`CLIFF_GAP`). The
module board is too high and too big to go there, and the sensor needs 1-5 mm. So desolder the head from each module
(or buy bare heads) and run its 4 wires up the channel. The 3 boards sit on the post.
The heads are ahead of the caster by 24 mm when driving forward, and behind the axle line by 10.5 mm when reversing.
At worst, 60° off the drive direction, they're only 2.5 mm ahead of a wheel, so drive slowly and stop on any sensor.

## Skids

When the base tips on its wheels, it lands on felt pads under the glass plate tips, not on the plate edges. Each
plate has a shallow recess and an M3 insert under its tip. A **skid riser** (23.2 mm tall, `skid_boss_h()`) screws
into it with an M3×10 from below, through a counterbore under the Ø18 felt pad (`SKID_PAD_*`). On wheels the pad is
1.5 mm above the table (`SKID_GAP`). Without wheels, leave the risers off and the plates sit flat, as before.

## Ballast

The pods and caster cover the lobe pockets, and the channels cut across the hub ring. Lead shot (11.3 g/cm³, 0.6
packing) goes from 214 cm³ ≈ 1.45 kg to 89 cm³ ≈ 0.60 kg. Each pod plug gives back 25 cm³ ≈ 0.17 kg: fill the
wheel well and the plug's tray with lead, then screw it in. On wheels the skids take over tipping.

## Check

`freecadcmd tools/drive_check.py` checks the clearances to the load cells, cell and column bolts, plate recesses
and inserts, column bosses and the remaining ballast pockets (2 mm), the skin and side walls (3 mm), the fit of the
tyres, motors and caster, the caster and skid heights, the ballast and the cliff sensor lead. Renders:
`OUT=<folder> node shoot.js drive_under drive_section drive_whole skids_closeup` (see
[manual renders](../tools/manual-renders/README.md)).
