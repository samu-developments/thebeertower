# 3. Column

The twisted hourglass that lifts the tower. Made by `beer_tower_base.FCMacro`.

**Prints:** `column_body` (green), **upside down** with the top plate on the bed. No supports.

## Shape

- 146.5 mm across at both ends (`COLUMN_R_END`; the green shell turned out to be 140 at the bottom, but the switch lead hole needs the room), and narrowing to 104 mm at the waist (`COLUMN_R_MID` 52).
  The waist gives the glass room next to it.
- 12 flutes (`FLUTES`, `FLUTE_AMP`) twisted 150° from bottom to top (`TWIST_DEG`). They fade out at both ends, so
  the column meets the foot and the halo in clean circles. The worst overhang when printed upside down is about 42°.
  Going past 150° of twist pushes it over 45°.
- Height comes out of the raise: 114.5 mm with the current settings (the 8.5 mm bearing).

## Inside and on top

- Hollow, 3.5 mm wall. It slides down over the LED post on the foot.
- Three bosses at the bottom for the M5 heat-set inserts of the lift-stop bolts from the foot. They end in cones
  so they print without supports.
- Three pads on the wall near the bottom, each with a 120° cone seat underneath, that rest on the domed screws in
  the load ring, which sits on the load cells. The column stands on those, 0.5 mm above the foot, so the base can weigh the tower. Their tops
  slope at 45° into the wall for printing upside down. See [beer level](13-beer-level.md).
- A 9 mm top plate (`PLATE_T`) carries the bearing: 4× M3 inserts for the inner ring, a 68 mm hole the slip ring
  hangs through, a wire hole for the LED strip, a groove that seats the halo. The bearing's countersunk screws end flush, so no groove for screw heads.
  Three short grooves and Ø5 holes (`POS_HOLE_*`) take the glass position switch leads from the halo into the column;
  the bore narrows fast under the plate, so the holes sit 57.5 mm out, inside the halo.
- A USB-C slot at the back, over a lobe, 50 mm up (`PORT_ANGLE`, `USB_*`), 12 × 7.2 mm (was 9.5 × 3.6: too thin for
  the real charger, 2026-12-13). Round it, a 21 mm wide pocket (`CHARGER_POCKET_W`, board 20 + 1) takes the charger board's front
  edge into the wall, stopping 1.2 mm short of the outside (`CHARGER_POCKET_SKIN`), so the USB-C sits nearly flush.
  It sits above the bolt boss on that side; lower than about 45 mm it cuts into the boss.
- The switch hole beside it, 25° round and low down, 42 mm up (`SWITCH_*`). Inside, the switch body sits in a 1.5 mm deep flat seat
  (`SWITCH_RECESS`), so enough thread comes through for a silicone boot; the outside hole is the same. Closer to the slot, the switch body
  hits the charger board inside.
- A speaker seat and grille at the waist, over the third lobe gap (`SPEAKER_*`, `GRILLE_*`): a pad inside the wall
  that the 40 mm speaker's rim drops into, and 73 Ø2 holes through the wall in front of it (were 37 Ø3 until 2026-12-13). The pad ends in a 45° point
  at the top, so it prints upside down without supports. See [sound](11-sound.md).
- A Ø2 mm microphone hole at the waist over the lobe opposite the speaker (`MIC_*`), with a 16 × 18 mm flat spot
  on the inside for the mic module. See [music mode](12-music.md).
