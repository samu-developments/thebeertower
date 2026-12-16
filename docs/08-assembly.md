# 8. Assembly manual

Step by step, from printed parts to a working tower. It covers the base (layers 1 to 5), the electronics and the
tap sensor. The top cover is a push fit, see [top cover](06-top-cover.md) and, for the goat cam on it, [mood camera](15-mood-camera.md). The ESP32 firmware has its
own page: [ESP32 setup](10-esp32-setup.md).

![All parts, exploded](img/assembly/overview.png)

The pictures are rendered from `beer_tower_base.FCMacro`, so they follow the parameters. Screws, inserts, the
bearing and the electronics in them are stand-ins at the right size and place. To render them again after a change,
see [`tools/manual-renders`](../tools/manual-renders/README.md).

## What you need

### Printed parts

| Part | Colour | Count | Notes |
|---|---|---|---|
| `foot_body` + `foot_inlay` | green + white | 1 | Flat side down, thick bridges on. See [foot](01-foot.md). |
| `glass_plate` | green | 3 | The same STL three times. |
| Glass pads | any 2-3 colours | 1 per person | From `beer_tower_pad.scad`, one STL per colour. See [glass pads](17-glass-pads.md). |
| `column_body` | green | 1 | Upside down, top plate on the bed. |
| `halo_ring` | translucent white | 1 | 100% infill, so no infill pattern shows when lit. |
| `cup_body` + `cup_inlay` + `cup_glow` | green + white + clear | 1 | Floor on the bed. |
| `tap_sensor_arm` | green | 1 | Lying on its sensor face, as exported. |
| `slip_ring_key` | any | 1 | Tiny. |
| `lever_badge` | white | 2 | Optional: a goat head that replaces the white flower on each side of the tap lever. Its horn tips and beard are the 3 push-in tabs, 0.4 mm long past the Ø23 circle (`LEVER_BADGE_CLIP_L`, `LEVER_BADGE_*`, `BADGE_GOAT_*`). Flat on the bed. |
| `fit_test_ring` | any | 1 | Chamfered face on the bed, as exported. Print this first, see [before you start](#before-you-start). |
| `bearing_test_column` + `bearing_test_cup` | any | 1 each | Bearing face on the bed, as exported. Print once the bearing is measured, see [bearing test print](04-halo-and-bearing.md#bearing-test-print). |

### Screws and inserts

Only two screw sizes go into the base.

| Screw | Count | Where | Into |
|---|---|---|---|
| **M5×12 button head** | 3 | Foot to column, from below, as lift stops (backed out a turn) | M5 heat-set inserts in the column bosses |
| **M5×12 button head** | 6 | Load cell fixed (M5) ends to the foot, 2 per cell, from below | The cells' own M5 threads |
| **M5×12 button head** | 3 | Domes the column rests on, one in each boss of the printed load ring, from above | The ring's Ø4.2 holes (they cut their own thread) |
| **M5×12 button head** | 6 | Glass plates to foot, 2 per plate, from below | M5 heat-set inserts in the plate recesses |
| **M3×14 countersunk** | 4 | Bearing outer ring to cup, from below | M3 heat-set inserts in the cup underside |
| **M3×14 countersunk** | 4 | Bearing inner ring to column, from above | M3 heat-set inserts in the column top |

- 9× M5 heat-set inserts (OD 7 × 8 mm, for the Ø6.4 holes) and 8× M3 heat-set inserts (M3 × 4 mm, OD 4.0, for the
  Ø3.7 holes; use Ø4.2 (`INSERT_M3_D`) for OD 4.5 inserts).
- 8× M3 washers. The macro leaves 1 mm for a washer (`WASHER_T`), but standard DIN125 M3 washers are 0.5 mm, so use
  two per screw (16 in all), or set `WASHER_T` to 0.5 before printing.
- The M5 button heads take a 3 mm hex key and the M3 countersunk heads a 2 mm one.

### Bought parts

Listings for all of these are in [AliExpress parts](aliexpress-parts.md).

- Round aluminium turntable bearing, Ø119.5 × Ø70 × 8.5 (the 4" one on the buy list, measured 2026-11-13).
- 7× 6×3 mm neodymium magnets (6 detents and the glass position marker), plus one spare for the tap lever
- Lolin S3 Pro (ESP32-S3), which you already have
- USB-C 5 V charge/boost module (the Type-C 5V 2A module on the buy list)
- 2× protected 18650 cells and a 2-cell **parallel** holder
- 24-LED WS2812 ring, Ø72 × Ø54
- For the halo light: 26 LEDs (about 45 cm) of 5 V WS2812B strip, 60 LEDs/m, **5 mm wide**, bare (IP30), and a
  4-pin plug and socket. See [halo light](04-halo-and-bearing.md#halo-light).
- For the glowing logos: 15 LEDs (25 cm) of 5 V WS2812B strip, 60 LEDs/m, 10 mm wide, bare (IP30), plus a roll of
  aluminium tape. See [cup](05-cup.md#glowing-logos).
- Mini toggle switch (6 mm thread), 330 Ω resistor, 1000 µF 16 V capacitor
- 22 AWG silicone wire in red, black and a third colour, plus thin 3-core wire for the sensor
- Tap sensor: SS49E linear hall sensor (TO-92S), 12.5 mm 6-wire capsule slip ring, one M3×10 and one M3 insert for the clamp.
  See [tap sensor](09-tap-sensor.md).
- Beer level: 3× TAL220-type 5 kg bar load cells (80 mm, M5 threads one end, M4 the other), the printed load ring
  and an HX711 board. See [beer level](13-beer-level.md).
- Pour stats: 3× A3144 hall switches (bare TO-92S, not KY-003 modules), thin 5-core wire and a 5-pin plug and
  socket. See [pour stats](14-pour-stats.md).
- Glass pads: 3× RC522 mini RFID readers (37.5 × 20 mm measured, SPI), a 25 mm NTAG213 sticker per person, thin 6-core wire
  and three 6-pin plugs and sockets. See [glass pads](17-glass-pads.md).
- Music mode: INMP441 I2S microphone module and some double-sided foam tape. See [music mode](12-music.md).
- Sound: MAX98357A I2S amplifier board and a 40 mm 4 Ω 3 W speaker, plus a 2-pin plug and socket for the speaker
  leads. See [sound](11-sound.md).
- Plug pairs J1-J9 (JST SM 3, 4 and 5-pin, JST SH 6-pin) so the column, cup, tower and plates come off. Which is
  which, and what's still to buy: [wiring guide](18-wiring-guide.md#the-plugs)
- About 1.1 kg of lead shot, and a 2 mm cork sheet for the foot and plates. The outline is 309 × 350 mm, a little wider
  than a 305 mm roll: cut the plate tip that sticks out as a separate patch, or use the 40 cm roll.

### Tools and glue

Soldering iron with a heat-set insert tip, heat-shrink, zip ties (3 mm wide), superglue, 5-minute epoxy, hot glue,
clear tape, a 3 mm and a 2.5 mm hex key.

## Before you start

1. **Fit test.** `fit_test_ring` has no floor. Slide it over the tower collar from the bottom, chamfered side first,
   with the four ribs in the collar grooves, and push it up to the shoulder. It should slide smoothly the whole way.
   The tap should line up with the V-notch (`TAP_FROM_NOTCH_DEG` 45, measured 2026-10-29; see [cup](05-cup.md#fit-test-ring)).
   The ring's outside is the cup's outside, so also check how flush it sits with the green shell.
2. **Measure** the bearing, the slip ring and the tap lever, set their parameters and re-run the macro. The list is
   in [open items](#open-items). Then print the [bearing test plates](04-halo-and-bearing.md#bearing-test-print)
   and screw the bearing between them, to check the inserts, screw lengths and access hole before the big prints.
3. **Flash the ESP32** while it's still loose on the bench. Once it's in the column you can only update it over
   Wi-Fi. See [ESP32 setup](10-esp32-setup.md).

## 1. Heat-set inserts

![Where the inserts go](img/assembly/inserts.png)

Press each insert in with the iron until it sits flush. Keep it square, and let it cool before you touch it.

| Part | Inserts | Where |
|---|---|---|
| Foot, underside | 6× M5 | Two in the ceiling of each plate recess |
| Column, underside | 3× M5 | In the three bolt bosses inside the bottom rim |
| Column, top plate | 4× M3 | On the inner circle, for the bearing's inner ring |
| Cup, underside | 4× M3 | On the outer circle, for the bearing's outer ring |

The other holes in the cup underside are the four magnet pockets and the screw access hole. Leave those empty.
Each M3 hole has a narrower Ø3.2 hole under it for the screw tip and the plastic the insert pushes down. Stop each
M3 insert flush with the surface, don't push it into the narrow part.

## 2. Detent magnets

![Magnets in the halo and the cup](img/assembly/magnets.png)

The magnets make the cup click into the three tap positions. Each halo magnet must **attract** the cup magnet that
passes over it. A fourth cup magnet is the marker the glass position switches look for, and those switches only
react to a **south** pole, so the marked face has to be south.

1. Stack seven magnets into one column, so they all stick together. Find the south end: the north end of a compass
   needle swings toward it (a phone compass works too: the reading jumps as that end comes close). Mark that end
   face of the stack with a pen, then mark the matching face of each magnet as you take it off (each magnet's top
   face is the same pole as the stack's top).
2. Glue three of them into the pockets on top of the halo ring, **marked face up**, with a drop of superglue.
3. Glue three into the detent pockets in the cup underside, **marked face up as well** (with the cup standing
   upright, the marked face points up into the pocket, away from the halo). With the cup upside down on the bench,
   that means marked face in first. Facing the halo magnets, they now attract.
4. Glue the last one into the fourth pocket in the cup underside, the one right next to a detent magnet, **marked
   face down** (toward the halo). It pushes away from the halo magnets as it passes, which is right.
5. Hold the cup over the halo before the glue sets and check that it pulls in, not away.

No compass: glue the six detent magnets as above, leave the marker loose, and fix it at step 7 once the switches
are wired: hold it under a switch both ways round and glue it the way that makes "Glass position" change on the
WLED Info page.

## 3. Wiring

![Wiring](img/assembly/wiring.png)

Solder the harness on the bench first and test it, then mount it in the base. Every wire, plug and pin is in the
[wiring guide](18-wiring-guide.md), in twelve stages from the easy ones (power, ESP32, halo strip) to the ones that
cross the slip ring, each with a check before you go on. Do stages 1 to 9 now; stages 10 and 11 happen at steps 7 to
9 below, and stage 12 at step 10.

In short: battery → charger → switch → 5 V bus to the ESP32, the LEDs, the amp and the glass switches. The halo
strip sits on the fixed side, in the halo ring on top of the column. LED data runs ESP32 GPIO4 → 330 Ω → halo strip
(J1) → back down the halo lead → slip ring (J2, at the post cap) → uplight ring → logo LEDs. The tap sensor gets
3V3, GND and GPIO3 through the other three slip ring circuits and unplugs at the cup rim (J3). Leave the wires to the
charger, the switch, the speaker, the microphone and the glass switches 15-20 cm long: they sit in the column wall,
and the column has to come down over the post after they're plugged in.

**Don't** plug a USB cable into the ESP32 while the switch is on. The S3 Pro's VIN pin is joined to its USB
socket, so the two supplies would push against each other. Charging goes through the charger's USB-C socket,
which is fine with the switch on or off.

The glass position switch harness is wired now and fitted in step 7: solder the three A3144s to their 5-core lead
first, legs bent 90° down so each lies flat with the marked face up, and cover each joint in heat-shrink.
Which switch goes in which pocket doesn't matter; the Info page tells you, and the names are set in software.

## 4. Electronics on the post

![Electronics on the post](img/assembly/electronics.png)

The post in the middle of the foot carries everything except the charger, the switch, the speaker and the
microphone, which sit in the column wall. In the picture the column is cut away to show where things go.

![Load cells in the foot](img/assembly/scale.png)

1. **Load cells** (see [beer level](13-beer-level.md)): lay each 80 mm cell in its trench in the foot, **M5 end**
   on the pedestal, its lead along the inner side (toward the post) and up the slot past that end, and the arrow on the cell pointing down. Tape it in place,
   tip the foot onto its edge and screw it down with **2× M5×12** from underneath. The M4 end stays free and must
   not touch the trench. The load ring goes on later, just before the column (step 6 of the next section).
2. **HX711** flat against the post at 270° (opposite the ESP32), low down, with foam tape. Twist the three cells'
   leads together by colour and solder them to it ([wiring guide](18-wiring-guide.md) stage 5). Keep the leads off the seat floor where the
   column rim lands.
3. **Slip ring socket lead:** push the 6-wire socket lead (sensor and LEDs) up through the post from the bottom slot
   and out of the cap hole. Leave the socket lying on the cap for now. The LED ring goes in the cup later (step 7).
5. **Battery holder** against the post on the side facing away from the USB slot (the slot is over one lobe; the
   holder goes over the lobe gap opposite it). Hold it with two zip ties through the slots in the post. Cells in.
6. **ESP32 (Lolin S3 Pro)** flat and upright against the post, a quarter turn round from the battery, its bottom
   end just above the foot, USB-C down and the module's antenna end up (it reaches about 90 mm up). Two zip ties
   round the post hold it, one near each end. Keep it off the battery holder's metal contacts.
7. **Amplifier** flat against the post on the charger side (over the slot at the foot of the post), between the two
   zip-tie slots, screw terminal up. Use a dab of hot glue or a strip of double-sided foam tape. Leave the speaker
   socket hanging free.
8. Tuck the spare wire round the post so nothing sticks out past the battery holder. The column's waist is only 91 mm
   across inside, and the back of the speaker comes to within 3 mm of the post.

## 5. Column onto the foot

![Column onto the foot](img/assembly/column.png)

1. Push the charger's USB-C socket into the slot in the column wall from inside, so its mouth sits flush with the
   outside, and fix the board with hot glue. The board sits flat, under the socket.
2. Put the switch through its hole beside the slot and tighten the nut on the outside.
   The wall there is thicker than a panel because of the flutes. If the nut can't catch, glue the switch in from
   inside with epoxy.
3. **Speaker:** reach in from the open bottom of the column and drop the speaker into the round seat behind the
   grille, cone toward the holes. Run a bead of hot glue round its rim; it also seals the front from the back, which
   helps the bass. Put the 2-pin plug on its leads and plug it into the amp's socket.

   ![Speaker in the column](img/assembly/speaker.png)

4. **Microphone:** cut a ring of double-sided foam tape the size of the module with a 3 mm hole in the middle.
   Stick the module onto the flat spot inside the wall at the waist, opposite the speaker, with the module's tiny
   sound hole over the Ø2 mm hole in the wall. Plug its 5-pin lead into the ESP32's lead. See
   [music mode](12-music.md).
5. **Halo lead:** from inside, push the 4-wire halo lead up through the Ø6 wire hole at 90° in the column top and
   lay it in the groove running out from it, with a strip of tape. Plug it into the ESP32's halo socket, leaving it
   slack.
   **Glass position switches:** from inside, push each switch edgeways up through one of the three Ø5 holes in the
   column top (beside the halo groove) and lay it flat in the short groove next to the hole, where it sits below the
   surface, so the base can stand on the column top in the next steps. A strip of tape holds it. Plug the 5-pin lead
   into the ESP32's lead, leaving it slack like the others.
   **Glass pad readers:** plug them in now too (see section 6, step 2): the column interior can't be reached later.
6. **Load ring:** screw an **M5×12** button head into each of its 3 bosses from the top, dome up, until the head
   sits flat (it cuts its own thread). Lower the ring over the post electronics with the blocks down, so each
   block's 2 pegs drop into the M4 threads of a cell's free end. It only fits one way round. Check it rocks on
   nothing else: it must not touch the battery holder, the switch or the trench walls.
   Lower the column over the post, with the USB slot over the lobe opposite the battery. Its three pads land on
   the ring's domes and the cone seats centre it; the rim hangs 0.5 mm above the seat floor with 1 mm all round. Check that
   no wire is pulled tight between the column and the post: a tight wire carries weight and spoils the beer level. The speaker ends up facing the lobe gap between the USB slot and the battery, and the
   microphone over the lobe on the ESP32 side.
7. Turn the whole base over onto the column top. It stands flat and steady on it, foot up.
8. Put **3× M5×12** button heads through the deep counterbores near the middle, into the column inserts. Turn
   each in until the head just touches, then **back it out one full turn**, and lock it with a drop of medium
   threadlocker. These are lift stops: the column must float on the load cells, so they mustn't clamp it.

## 6. Glass plates, ballast and cork

![Glass plates, ballast and cork](img/assembly/plates.png)

With the base still upside down:

0. If you're fitting the [glass pads](17-glass-pads.md): solder a 6-core lead to each RFID reader (bridge RST to
   3.3V), press the board into the pocket under the plate, antenna side in, lay the lead in the groove and feed it up
   through the hole in the tongue. A dab of hot glue at the corners holds the board.
1. Drop each glass plate's tongue into its recess, recess side of the plate (glass side) facing the table, i.e. down
   in this position.
2. Bolt each plate with **2× M5×12** button heads. They sit flush in the plate's counterbores. With the pads, the
   reader lead goes on up through the hole in the foot into the column. **The column interior can't be reached
   any more at this point**, so the reader plugs must already be joined inside, before the column goes on (step 5.6):
   either fit the readers to their plates then and feed the leads up and plug them in, or plug in a 20 cm 6-wire lead
   per reader and push its bare ends down through the reader's Ø6 hole in the foot, then solder the reader to those
   ends here.
3. Fill the ballast pockets with lead shot, level with the rim. That's about 170 cm³, or 1.1 kg. A few drops of
   superglue or a thin coat of epoxy on top stops it rattling.
4. Cut the cork sheet to the outline of foot and plates (trace round them) and stick it on. It closes the pockets and
   stops the base sliding on the table.
5. Turn the base back upright.

## 7. Halo, slip ring and bearing on the cup

![Halo, slip ring and bearing](img/assembly/cupbearing.png)

![Glass position switches](img/assembly/positions.png)

1. **Glass position switches:** take the tape off the three switches parked in the column top. Set the halo ring
   over the groove with a switch pocket over each hole, and push each switch up into its pocket from below, marked
   face up, legs toward the middle and the lead in the groove. A dot of hot glue holds it.
   **Halo strip:** cut 26 LEDs from the 5 mm strip. Solder the halo lead to it, DIN, 5V and GND to the input end and
   the DOUT wire to the output end, so both ends meet over the wire groove at 90°. Stand the strip on its edge in the
   slot in the halo underside, LEDs facing **out**, and push it all the way round. It springs out against the outer wall and holds
   itself there. Switch on and check that the halo lights before gluing.
   **Halo:** glue the clear halo ring into the groove round the column top, magnets up and the switch pockets over
   the holes. Use a thin bead of epoxy in the groove and keep it off the top face, which has to stay 0.6 mm below the
   cup. Keep epoxy out of the lead grooves.
2. **Washers for the inner ring:** put a drop of superglue on each of the four M3 inserts in the column top and stick
   the washers (two per insert if they're 0.5 mm) on, centred over the holes. They're impossible to place later.
3. **Slip ring:** turn the cup upside down on the bench. Glue the slip ring's flange into the round pocket under the
   floor with epoxy. Thread all six housing leads up through the hole in the middle: three for the sensor, three for
   the LEDs.
   **Flanged slip ring with the rotor stub on the flange end (Senring SNM012A and similar):** skip the gluing above
   and the key in step 5. This type sits the other way up, on the post: see [Flange-end slip ring](#flange-end-slip-ring-snm012a)
   below. Only its rotor leads (the ones out of the small stub) go up through the hole in the cup floor.
   **LED ring:** turn the cup over. Solder the three LED leads to the ring's input pads (DIN, 5V, GND) and three
   wires about 10 cm long to its output pads (DOUT, 5V, GND). Push the output wires down through the slot where the
   deep groove breaks through the pocket floor, under where the ring's board will lie, and lay the ring in the
   pocket, LEDs up, and hold it with a few dots of hot glue at its edge.
4. **Logo LEDs:** turn the cup upside down again. Cut three pieces of 5 LEDs from the strip. Run the three wires
   from the ring's output along the deep groove to the light box it leads into. Solder them to the input end (DIN, 5V, GND) of the first piece and stick it
   on the back wall of that box, LEDs facing out, with the strip's arrows pointing away from the groove. Link the
   next box with three short wires in the groove round the underside, and so on round the cup. Hold the wires in
   the grooves with dabs of hot glue, so nothing hangs below the underside. Close each box's open bottom with
   aluminium tape. If the harness is still on the bench, plug the slip ring into it and check that all 15 light up
   before the bearing covers the grooves.

   ![Glowing logos](img/assembly/glow.png)

5. **Key:** push `slip_ring_key` onto the rotor stub, tabs out, and glue it with superglue. Cut the rotor leads to
   about 6 cm and splice them to the J2 male plug: pin 1 LED data, 2 LED 5V, 3 LED GND, 4 sensor 3V3, 5 sensor GND,
   6 sensor out ([wiring guide stage 10](18-wiring-guide.md#stage-10-slip-ring-uplight-ring-and-logos-in-the-cup)).
   Note which colours they are.
6. **Bearing outer ring:** lay the bearing on the cup underside, outer-ring holes over the M3 inserts. Fix the outer
   ring with **4× M3×14 countersunk** from below, into the ring's countersinks, a washer between the ring and the cup
   on each screw, so the ring stands off the cup. The heads end flush with the ring.

### Flange-end slip ring (SNM012A)

On the Senring SNM012A the small rotor stub comes out through the flange, and the housing (stator) leads leave the
far end of the 25 mm body. So the housing stands still on the post and the stub turns with the cup:

1. Cut the small slotted socket tube off the post cap, flush with the cap, and open the cap hole to 13 mm (step
   drill or round file) so the Ø12.5 body drops through.
2. Cut the housing leads to about 8 cm and join them to the six wires coming up the post (LED data, LED 5V, LED GND,
   3V3, signal GND, GPIO3). Beep each pair through before you heat-shrink.
3. Drop the body down through the cap hole, big end down, so the flange rests on the cap and the stub points up.
   Fix the flange with a few dots of hot glue or three small screws through its holes.
4. Thread the rotor leads (out of the stub) up through the hole in the cup floor when the cup goes on, and fix them
   in the hole with a dab of hot glue. Leave a little slack below the floor: the leads turn the stub (the maker
   allows this), and slack keeps the cup's weight off the post so the beer scale still reads.
5. Find which rotor lead belongs to which housing lead with the beep test, not by colour. Step 9 then joins the
   rotor leads, not the housing leads, to the LED ring and the tap sensor wire.

## 8. Cup onto the column

![Cup onto the column](img/assembly/cupon.png)

1. Plug the slip ring's rotor plug into the 6-pin socket lying on the post cap, and push the plug and the slack
   down through the cap hole into the post.
2. Set the cup on the column. The key tabs drop into the slots of the small socket on the post cap. The bearing's
   inner ring lands on the washers you glued on.
3. The access hole is in the cup floor just outside the LED ring. Look down through it, turn the bearing's inner
   ring until a hole lines up with an insert under it, then drive an **M3×14 countersunk** through the access hole
   into the ring's countersink. Turn the cup a quarter turn and do the next one, four in all. The heads end flush
   with the ring.
4. The cup should now turn freely all the way round and click into the three detents. If it rubs, a screw head
   is standing proud: tighten it into its countersink and check its washers.

The right picture is a section through the joint: the inner ring is fixed to the column, the outer ring to the cup,
and the slip ring hangs from the cup floor with its keyed rotor held still by the post. The LED ring lies in the
cup floor above it.

## 9. Tower and tap sensor

![Tap sensor and wire route](img/assembly/sensor.png)

1. Seat the tower in the cup with the **tap over the triangle marker**. The four ribs only let it in four ways, and
   only one of them puts the tap over the marker.
2. **Magnet:** glue the spare 6×3 magnet to the back of the tap lever (the side facing the tower), 23 mm above the
   shank, with epoxy.
3. **Sensor:** solder the SS49E to the thin 3-core wire, flat face toward the lever, and push it into the pocket at
   the top of the `tap_sensor_arm` post, wires out of the slot on the tower side (an M3 insert goes in the ear with
   the smaller hole first). Clamp it round the tap shank, between the chrome seal ring and the lever housing, so the
   sensor sits 2 mm behind the magnet with the tap closed, and tighten the M3×10 through the ears. Nothing is stuck
   to the tower itself.
4. **Wire:** cut the sensor wire about 2 cm below the cup rim and put the second 3-pin plug and socket in the cut,
   so the tower can come off (see [Lifting the tower off](#lifting-the-tower-off)). The sensor half runs down the
   tower body under clear tape and ends in the plug just above the rim. The cup half runs from the rim down the
   channel in the socket wall (next to the tap, the collar covers it) and across the floor to the hole in the middle,
   with about 3 cm sticking up out of the channel at the rim. Join it to the slip ring's housing leads at the hole:
   the housing leads that match J2 pins 4, 5 and 6 (3V3, GND, sensor out) go to J3 pins 1, 2 and 3 (sensor Vcc, GND, Out). See [wiring guide stage 11](18-wiring-guide.md#stage-11-tap-sensor-through-the-cup-j3).
5. Seal the hole in the middle and the slot under the ring with hot glue, so spills stay out of the base. A thin
   coat of clear nail varnish or conformal coating on the ring's back keeps a drip off its pads.
6. Plug the rim connector together and tuck it against the tower body, behind the tap.

## 10. Switch on

1. Switch on. The uplight comes on with the boot preset.
2. Calibrate the tap sensor: [ESP32 setup](10-esp32-setup.md#5-calibrate-the-tap-sensor). Pull the lever and a sound
   plays from the grille. Set the volume under Config → Usermods → TapPour.
3. Tare the scale with the tower empty, then calibrate it with a litre of water: [beer level](13-beer-level.md#setup).
4. Turn the tower through the three glasses: "Glass position" on the Info page should read each number in turn, and
   "between" in between. Then set up the stats page: [ESP32 setup](10-esp32-setup.md#8-pour-stats).
5. Charge through the USB-C socket at the back. Switch off when the tower is put away, or the cells run down.
6. Fit the [top cover](06-top-cover.md).

![Finished](img/assembly/final.png)

## Lifting the tower off

The tower is not screwed in. Its collar just drops into the cup and the four key ribs stop it turning, so it lifts
straight up for cleaning:

1. Empty the tower first. Full, it is about 3.5 kg of beer on a narrow collar.
2. Unplug the sensor connector at the cup rim and push the cup's short tail down into its channel.
3. Lift the tower straight up. The ribs run the full 46 mm of the socket, so keep it upright until the collar is
   clear, or it can catch on them.
4. The top cover is a push fit, so it pulls off too. The sensor clamp stays on the tap and its wire on the tower.
   Wash by hand and keep the sensor end and plug out of the water, or slip a small bag over them. To take the beer
   container out of the shell, the clamp comes away with the tap, so nothing is stuck to the container.
5. To put it back, line the tap up with the triangle marker, lower it in and plug the sensor back in.

## Check during the dry fit

These come from the parts list and the macro and haven't been tried on real parts yet.

- **Bearing screws:** the M3×14s reach about 4-4.5 mm past the washers into the 5.5 mm insert holes. Each hole has a
  Ø3.2 tip hole under it (through into the column, blind with 1 mm left in the cup floor), so the tip has room even when
  the insert pushes melted plastic down. Press each insert flush, not below the surface.
- **Bearing holes:** the hole circles (Ø82 and Ø107.5) come from a ruler reading of "6 mm from the edge", and
  each hole is machined a little differently. The [bearing test plates](04-halo-and-bearing.md#bearing-test-print)
  check them before the big prints.
- **Switch:** if the 6 mm thread is too short for the column wall, glue it in from inside. The bore narrows above
  the hole, so the switch body bears on the wall at its top edge; the wall along the hole is about 8 mm thick and
  its outside slopes, so a nut won't sit square.
- **Uplight ring and sensor lead:** the sensor channel in the cup floor is shallower than the ring's pocket, so the
  three slip ring leads cross over the ring's board on their way to the channel. Lay the ring with a gap between two
  LEDs over the channel.
- **Logo light boxes:** if the green round the logos glows too, the skin is too thin for that filament: raise
  `LOGO_DEPTH` to 2.5. If one end of a logo is darker, the strip piece is off-centre in its box.
- **Battery holder:** the 78 × 42 × 20 mm holder clears the column waist by about 3 mm with its back on the post.
  A bigger holder won't fit.
- **Load cells:** the 80 mm cells lie in trenches in the foot, M5 end screwed down and M4 end free under the load
  ring (`LOAD_CELL_*`, `RING_*`). With the base upright and empty, press lightly on the cup:
  the Info page's scale reading should change smoothly and come back. If it doesn't, something touches the column.
- **Speaker depth:** the seat leaves room for a speaker up to 20 mm deep (rim to the back of the magnet) in front of
  the post. Measure yours and set `SPEAKER_DEPTH`; the macro stops if it doesn't fit.

## Open items

- Measure the bearing and set its parameters.
- Measure the slip ring (`SLIP_*`) before printing the cup. The tower and tap were measured on 2026-10-26.
