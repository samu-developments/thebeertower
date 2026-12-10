# 7. Electronics and lighting

Battery-powered LEDs inside the base. Most of it rides on the LED post of the [foot](01-foot.md), inside the column.
Every wire, plug and pin, in stages with a test after each, is in the [wiring guide](18-wiring-guide.md); fitting is in the [assembly manual](08-assembly.md#3-wiring), and the
firmware in [ESP32 setup](10-esp32-setup.md).

## Parts

- Lolin S3 Pro (ESP32-S3, 16 MB flash, 8 MB PSRAM, microSD slot) running WLED. Its 16 MB leaves about 10 MB for
  sound files, roughly 4 minutes, and room for the planned web page that sets which sounds play when.
- USB-C charge/boost module ([Type-C 5V 2A module](aliexpress-parts.md#electronics-and-lighting)) (5 V, 2.1 A), with 2× protected 18650 cells in a parallel holder
- 26 LEDs of 5 mm wide WS2812B strip (60/m) standing on edge in a slot inside the clear halo ring, so the halo glows.
  First in the data chain. See [halo light](#halo-light).
- WS2812 24-LED ring (Ø72 × Ø54) in a pocket in the cup floor, under the tower collar. It shines up into the beer and turns
  with the cup.
- 15 LEDs of WS2812B strip (60/m), 5 in a light box behind each CAPRA logo on the cup, chained after the ring. See
  [glowing logos](#glowing-logos).
- Mini toggle switch (Ø6 mm), 330 Ω resistor, 1000 µF capacitor, wire
- SS49E linear hall sensor behind the tap lever, wired through a slip ring. See [tap sensor](09-tap-sensor.md).
- MAX98357A I2S amplifier and a 40 mm 4 Ω 3 W speaker, for the sounds when the tap opens. See [sound](11-sound.md).
- INMP441 I2S microphone, so the light can follow music. See [music mode](12-music.md).
- 3 bar load cells in the foot under the column, a printed load ring, and an HX711, to weigh how much beer is left. See [beer level](13-beer-level.md).
- 3× A3144 hall switches in the halo ring, which tell the ESP32 which glass the tap is over, for
  [pour stats](14-pour-stats.md).

## Where it goes

![Electronics on the post](img/assembly/electronics.png)

- **Battery holder:** against the post, over the lobe gap opposite the USB slot, with two zip ties through the
  post's slots.
- **ESP32 (Lolin S3 Pro):** flat and upright on the post, a quarter turn from the battery, from just above the foot
  to about 90 mm up. USB-C down, module and antenna up. Its battery socket stays empty: power comes from the charger
  module.
- **Charger:** its USB-C socket in the slot at the back of the column (over a lobe, 50 mm up), board hot-glued inside.
- **Switch:** low down beside the USB slot (42 mm up, 25° round from it).
- **Amplifier:** flat on the post on the charger side, between the two zip-tie slots (about 64-83 mm up), screw
  terminal up. The S3 Pro takes the whole height where the amp used to go.
- **Speaker:** in its seat in the column wall at the waist, behind the grille over the third lobe gap. Its leads plug
  into the amp before the column goes on.
- **Microphone:** on the flat spot inside the column wall at the waist, over the lobe opposite the speaker, its
  sound hole over the Ø2 mm hole in the wall. Its lead plugs into the ESP32 before the column goes on.
- **Load cells:** three 80 mm bars in trenches in the foot, just under the seat floor, centred over the lobe gaps
  (60°, 180° and 300°). A printed load ring on their free ends carries the column.
- **HX711:** flat on the post at 270°, opposite the ESP32, from just above the foot to about 60 mm up.
- **Halo strip:** in the slot in the halo underside, LEDs facing out. Its 4-wire lead goes down through the Ø5 wire
  hole at 90° in the column top and plugs into the ESP32's lead before the column goes on.
- **Glass position switches:** in pockets in the halo underside, at the column top. Their 5-wire lead runs down
  the inside of the column wall and plugs into the ESP32 before the column goes on.
- **Slip ring:** hangs under the cup floor, its keyed rotor in the socket on the post cap. Its rotor leads plug into
  a 6-pin socket on a lead that comes up through the post: three wires for the sensor and three for the LEDs.
- **LED ring:** in its pocket in the cup floor. Three of the slip ring's housing leads come up the middle to its
  input pads, and its output pads feed the logo LEDs through the floor.

## In the model

The macro also builds a stand-in for every bought part in the base, and the wiring, in their assembled places:
screws, inserts, washers, bearing, magnets, hall switches and sensor, LED strips and ring, slip ring, battery,
ESP32, charger, switch, amp, speaker, microphone, load cells, HX711, zip ties, plugs, the resistor and capacitor,
lead shot and cork. The wires are tubes coloured by what they carry (red 5 V, black GND, orange 3V3, yellow LED data,
blue signals, green the tap sensor) and run along the grooves, holes and channels in the printed parts, as in the
[wiring guide](18-wiring-guide.md). In `out/beer_tower_base.FCStd` they're in the **Hardware** and **Wiring**
groups: select a group in the tree and press Space to hide or show it. None of it is exported, so the STL files don't
change. Sizes are from the listings; where there's none, such as the ESP32 pad positions or where the plugs hang, the
macro says it's a guess.

## Why the Lolin S3 Pro

It replaced the ESP32-C3 SuperMini, which only had about 1 MB for files (some 20 seconds of sound). The S3 Pro is
three times as long, but the column has room: the post face is free from 22.5 to 111 mm up, and the bore is at least
45 mm from the axis, against about 25 mm for the board's corners. The pins in use keep their numbers.

**microSD:** the slot faces up or down inside the column, so the card can't be changed once the column is on. Add
sounds over Wi-Fi instead. WLED's file upload only uses the internal flash, so the card is spare until the sound web
page is written. If a reachable slot is ever wanted, a microSD extension flex cable to a slot beside the USB-C would
do it.

## Wiring

![Wiring](img/assembly/wiring.png)

Battery → charger → switch → 5 V to the ESP32, to the halo strip, and through the slip ring to the LEDs in the cup.
ESP32 GPIO4 → 330 Ω → halo strip DIN → halo DOUT → slip ring → ring DIN, with the 1000 µF capacitor across the LED
5 V and GND at the halo lead's plug, where the first LED gets its power. Tap sensor: ESP32 3V3 → sensor Vcc, GND → GND, GPIO3 → sensor out, through
three circuits of the slip ring. Amp: 5 V and GND from the same rail, ESP32 GPIO5/6/7 → BCLK/LRC/DIN, speaker on its
screw terminal. Microphone: 3V3 and GND (L/R to GND too), GPIO15/16/17 → SCK/WS/SD. Load cells: all three in
parallel to the HX711, which takes 3V3 and GND, DT → GPIO39, SCK → GPIO40. Glass position switches: 5 V and GND to
all three, outputs to GPIO1, GPIO2 and GPIO8 (the ESP32's own pull-ups, no resistors). Glass pad readers (one RC522
mini under each plate): 3V3 and GND, SCK/MOSI/MISO → GPIO12/11/13 shared, SDA → GPIO9, 10 and 14, RST bridged to
3.3V on each board. They add about 0.1 A on 3V3. See [glass pads](17-glass-pads.md).

Logo LEDs: the ring's DOUT, 5V and GND pads → the three logo strips in a chain, all inside the cup. See below.

Current: LEDs capped at 0.7 A, ESP32 up to about 0.35 A, amp up to about 0.75 A at full volume. That's about 1.8 A
at worst, inside the charger's 2.1 A. The logo LEDs don't change this: the 0.7 A cap covers all 39 cup LEDs together,
so WLED dims them all a little if everything is at full white at once. The halo strip doesn't change it either: the
cap now covers all 127 LEDs.

In WLED, set 127 LEDs on GPIO4 (88 halo + 24 ring + 15 logos) and cap the current at 0.7 A. The tap sensor needs WLED built with the `tap_pour`
usermod; see [ESP32 setup](10-esp32-setup.md).

## Glowing logos

The uplight ring can't reach the logos (it points up into the beer, and the logos sat in front of solid wall), so
each logo has a light box with 5 LEDs behind it. The cup side is in [cup](05-cup.md#glowing-logos).

- **Data:** the logo strips are LEDs 50-64 on the same GPIO4 line. The ring's DOUT pad feeds them, so there's no
  new ESP32 pin and no second resistor.
- **Through the slip ring:** the sensor uses 3 of its 6 circuits; the 39 cup LEDs (ring and logos) take the other 3
  (5 V, GND, data). The LED GND gets its own circuit instead of sharing the sensor's: the LED current through the
  thin ring contacts would otherwise shift the sensor's ground and make the tap reading jump with the light.
- **Current through the slip ring:** the 39 cup LEDs could draw over 2 A at full white, but the 0.7 A cap holds the
  whole chain below that. 12.5 mm capsule rings are usually rated 1-2 A per circuit; check the listing.
- **In WLED** make three segments, LEDs 0-87 (halo), 88-111 (uplight) and 112-126 (logos), so each can run its own
  colour or effect. Details in [ESP32 setup](10-esp32-setup.md#4-led-settings).

## Halo light

The clear halo ring round the bearing glows from a strip inside it. The halo side is in
[halo ring and bearing](04-halo-and-bearing.md#halo-light).

- **Strip:** 26 LEDs of 5 mm wide WS2812B (60/m), on its edge in a slot in the halo, LEDs facing out through a
  1.25 mm skin. Each LED shows as a soft spot.
- **Data:** first in the chain, LEDs 0-25 on GPIO4. Its DOUT goes to the slip ring's data circuit, so the cup LEDs
  follow on the same pin with no second resistor. If the halo lead is unplugged, the cup LEDs go dark too, since
  their data passes through it.
- **Power:** 5 V and GND straight from the base's rail, not through the slip ring, so the slip ring current doesn't
  change.
- **Current:** 26 more LEDs, but the 0.7 A cap holds for the whole chain of 53. With everything at full white WLED
  dims them all; at the usual colours and brightness they stay well under it. Raise the cap to 1.0 A only with the amp
  quiet, since the charger gives 2.1 A in all.
- **Fuel gauge:** the beer level gauge now runs round the halo. See [beer level](13-beer-level.md).
