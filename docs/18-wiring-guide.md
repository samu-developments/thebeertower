# 18. Wiring guide

Every wire in the base, one part at a time, with a check after each part so a fault shows up while it's still easy
to find. Do it on the bench before anything goes into the column. The [assembly manual](08-assembly.md) says when
each finished harness goes into the base.

![Wiring](img/assembly/wiring.png)

The diagram has three zones. **Fixed** is everything that doesn't turn: the foot, the column, the post and the halo
ring on top of the column, with the halo strip in it. **Turns** is the cup: the uplight ring and the logo LEDs. **Lifts
off** is the tower with the tap sensor. Only the slip ring crosses from fixed to turning. Its rotor is keyed to the
post, so it and its leads stand still; its housing is glued under the cup floor, so it and its leads turn with the cup.
The LED data runs ESP32 GPIO4 → 330 Ω → halo strip (fixed) → back down the halo lead → slip ring → uplight ring →
logo LEDs.

## Before you start

### Tools

Soldering iron, solder, flux, wire stripper, heat-shrink (1.5, 2.5 and 4 mm), a multimeter with a continuity beep,
helping hands, Kapton or masking tape, a pen for labels. A 2.54 mm pin header strip is handy for bench tests.

**"Beep"** in the checks means the meter's continuity mode (speaker symbol), red probe in the VΩ socket, power
**off**. Never use the A (amps) setting across power and GND: in that mode the meter is a short circuit.

### Rules that apply everywhere

- **Never put 5 V on a 3.3 V part.** The tap sensor, microphone, HX711 and RFID readers all run from the ESP32's
  **3V3** pin. Only the LEDs, the amplifier and the glass position switches get 5 V.
- **Never plug USB into the ESP32 while the toggle switch is on.** Its VIN pin is joined to its USB 5 V. Flash it
  with the switch off, or with nothing else connected. Charge through the charger module's USB-C socket.
- **Plug halves:** in this guide **female** is the half with holes (sockets) inside and **male** the half with metal
  pins showing. Sellers sometimes name them the other way round, so go by what you see. The half on the ESP32 side,
  which is live, is always the female one, so no live pin is ever bare.
- **Pin 1** of each plug is the pin marked with a small triangle on the housing, or the red wire on most pigtails.
  Pigtail colours vary, so write down which colour sits on which pin number before you solder, and stick a tape label
  on each plug (J1 to J9, as below).
- **Joints:** every joint gets heat-shrink. Wire-to-wire joints: slide heat-shrink on first, twist or lay the
  stripped ends side by side, solder, shrink. Where wires are joined into one, that's a **splice**; keep it to four
  wires, and chain a second splice if more must meet.
- **Wire:** 22 AWG silicone from the kit for 5 V, GND and LED data in the base. Thin 28 AWG for the tap sensor, the
  microphone and the readers, where the grooves are tight.

### Wire colours

Use the same colours throughout so you can follow a wire by eye. The diagram uses them too.

| Colour | Carries |
|---|---|
| Red | 5 V |
| Black | GND |
| Yellow | LED data |
| Orange | 3V3 |
| Blue | Tap sensor and glass switch signals |
| Purple | Amplifier (I2S) |
| Green | Microphone (I2S) |
| White, grey, brown | HX711 and reader signals |

### The Lolin S3 Pro

Find each pin by the label printed next to its hole. Solder the wires straight into the header holes, from the top,
with no header pins: the board lies flat on the post, and push-on jumper wires would shake loose. The pins in use:

| Pin | To |
|---|---|
| VIN (the S3 Pro v1.0.0 has no pin printed 5V; other Lolin boards print 5V or VBUS) | The 5 V bus, after the switch. **Never** a 3V3 pin, the BAT pin or the battery socket. |
| GND (any of them) | GND |
| 3V3 | The 3V3 splice: tap sensor, mic, HX711, readers |
| GPIO4 | LED data, through the 330 Ω resistor |
| GPIO3 | Tap sensor output |
| GPIO5, 6, 7 | Amplifier BCLK, LRC, DIN |
| GPIO15, 16, 17 | Microphone SCK, WS, SD |
| GPIO39, 40 | HX711 DT, SCK |
| GPIO1, 2, 8 | Glass position switches 1, 2, 3 |
| GPIO12, 11, 13 | Readers SCK, MOSI, MISO (shared by all three) |
| GPIO9, 10, 14 | Reader chip selects (SDA) for plates 1, 2, 3 |

### Splices

Four splices hold the power together. They are plain soldered joints under heat-shrink, close to the ESP32.

| Splice | Fed by | Feeds |
|---|---|---|
| **5V bus** | Toggle switch outer pin | ESP32 VIN, amp Vin, J1 pin 1 (halo and cup LEDs), J6 pin 1 (glass switches) |
| **GND bus** | Charger OUT− | ESP32 GND, amp GND, J1 pin 2 (halo and cup LEDs), J6 pin 2 |
| **3V3** | ESP32 3V3 pin | J2 pin 4 (tap sensor), J5 pin 1 (mic), HX711 VCC, J7/J8/J9 pin 1 (readers) |
| **Signal GND** | A second ESP32 GND pin | J2 pin 5 (tap sensor), J5 pin 2, HX711 GND, J7/J8/J9 pin 2 |

The two grounds meet at the ESP32, so they are the same circuit. Keeping the LED and amp current on its own wires
stops it shifting the tap sensor's reading when the light changes.

### The plugs

Nine plug pairs, so the column, the cup, the tower and the glass plates can each come off.

| Plug | Type | Where it sits | Female half (live side) | Male half | Pins |
|---|---|---|---|---|---|
| **J1** halo | JST SM 4-pin | Inside the column, near the top | ESP32 harness | Halo lead | 1 5V, 2 GND, 3 DIN, 4 DOUT |
| **J2** slip ring | JST SH 6-pin (1.0 mm) | On the post cap, pushed down into the post | Post lead from the ESP32 | Slip ring rotor leads | 1 LED data, 2 LED 5V, 3 LED GND, 4 sensor 3V3, 5 sensor GND, 6 sensor out |
| **J3** tap sensor | JST SM 3-pin | Just above the cup rim | Cup half (from the slip ring) | Tower half (to the sensor) | 1 Vcc (3V3), 2 GND, 3 Out |
| **J4** speaker | JST SM 3-pin, pins 1 and 3 used | Inside the column wall | Amp lead | Speaker leads | 1 +, 2 empty, 3 − |
| **J5** microphone | JST SH 6-pin, 5 used | Inside the column wall | ESP32 harness | Mic lead | 1 3V3, 2 GND, 3 SCK, 4 WS, 5 SD, 6 empty |
| **J6** glass switches | JST SM 5-pin | Inside the column, near the top | ESP32 harness | Switch harness | 1 5V, 2 GND, 3 switch 1, 4 switch 2, 5 switch 3 |
| **J7, J8, J9** readers | JST SH 6-pin | Inside the column, by each plate's lead hole | ESP32 harness | Reader lead | 1 3V3, 2 GND, 3 SCK, 4 MOSI, 5 MISO, 6 SDA |

The glass switches use a JST SM 5-pin on purpose: they carry 5 V, and a different plug can't end up in a reader or
microphone socket. The SH sockets for J5 and J7-J9 all have 3V3 on pin 1 and GND on pin 2, so plugging the mic and
a reader the wrong way round does no harm; it just doesn't work. Never plug a reader into J2.

Nothing in the cup has a plug. The tower collar sits right on the cup floor, so there's no room for one; the
uplight ring and the logo LEDs are soldered.

---

## Order

Easy, quick to test parts first; the ones that cross the slip ring and need the cup last.

| Stage | Part | Difficulty | Test |
|---|---|---|---|
| 1 | Power: battery, charger, switch | Easy | Multimeter: 5 V |
| 2 | ESP32 | Easy | WLED starts, 3.3 V |
| 3 | Halo strip (J1) | Easy | All halo LEDs light (88 on the built tower) |
| 4 | Microphone (J5) | Easy | Light follows a clap |
| 5 | Load cells and HX711 | Easy | Reading changes when pressed |
| 6 | Glass position switches (J6) | Medium | Number changes over a magnet |
| 7 | Post lead (J2), uplight ring and tap sensor, on the bench | Medium | Ring lights, "Tap raw" moves |
| 8 | Amplifier and speaker (J4) | Medium | Sound when the magnet passes the sensor |
| 9 | Glass pad readers (J7-J9) | Medium, many wires | Sticker read on each reader |
| 10 | Slip ring, uplight ring and logos, in the cup | Hard | All 127 LEDs light while the cup turns |
| 11 | Tap sensor through the cup (J3) | Hard | "Tap raw" moves through the slip ring |
| 12 | Everything together | | Full white for a minute |

## Stage 1: power

Battery holder, charger module and toggle switch. Nothing else connected yet.

| From | To | Wire | Joint |
|---|---|---|---|
| Battery holder + | Charger B+ (or BAT+) | Red 22 AWG, 15 cm | Soldered to the pads |
| Battery holder − | Charger B− (or BAT−) | Black 22 AWG, 15 cm | Soldered |
| Charger OUT+ (5V+) | Toggle switch **middle** pin | Red 22 AWG, 10 cm | Soldered, heat-shrink over the switch pin |
| Toggle switch **outer** pin (either one) | 5V bus splice | Red 22 AWG, 20 cm | Leave the end free for now |
| Charger OUT− (5V−) | GND bus splice | Black 22 AWG, 20 cm | Leave the end free for now |

The holder's leads come out of its ends: red is +. Double-check against the + marks moulded in the holder. The
charger and the switch sit in the column wall, so leave these leads long enough (15-20 cm) to reach the post with the
column lifted off.

**Check:**

1. Cells out. Beep between the two free ends (5V and GND): no beep. A beep means a short.
2. Cells in, switch **off**. Battery holder + to −: 3.0-4.2 V. Free red end to free black end: 0 V.
3. Switch **on**: 4.9-5.3 V, red probe on red. If it reads 0, some boost modules only start with a load or a press of
   their button: hang a 100 Ω resistor across the ends for a moment, or carry on and check it at stage 2.
4. Plug a USB-C charger into the module: its charge light comes on. Switch off.

## Stage 2: ESP32

Flash WLED first, with the board alone on the USB cable: [ESP32 setup](10-esp32-setup.md) steps 1 to 3. Then unplug
the USB cable and leave it unplugged.

| From | To | Wire | Joint |
|---|---|---|---|
| 5V bus (switch wire) | ESP32 VIN | Red 22 AWG | Make the 5V bus splice: switch wire, a short red to the ESP32 VIN hole, and spare tails for later (amp, J1, J6). Or add the tails as you go. |
| GND bus (charger wire) | ESP32 GND | Black 22 AWG | Same, for the GND bus |
| ESP32 3V3 | 3V3 splice | Orange | A short tail for now |
| ESP32 GND (another one) | Signal GND splice | Black, thin | A short tail for now |

**Check:**

1. Switch off. Beep VIN to GND on the ESP32's holes: no beep (a short beep that fades is the board's capacitors
   charging, that's fine).
2. Switch on. The board's LED comes on, and the **WLED-AP** network shows up, or the board joins your Wi-Fi if
   you've set it up.
3. ESP32 3V3 hole to GND: 3.25-3.35 V.

## Stage 3: halo strip (J1)

The first LEDs in the chain, in the halo ring on top of the column. They don't turn.

The halo lead goes down through the Ø6 hole in the column top, so thread it **before** the J1 male pigtail is
soldered on: put the four bare wires through the hole from above, then splice the pigtail on below.

**ESP32 side (female J1):**

| From | To | Wire | Joint |
|---|---|---|---|
| ESP32 GPIO4 | 330 Ω resistor | Yellow, 2-3 cm | Resistor right at the ESP32, soldered in line, 2.5 mm heat-shrink over the whole resistor |
| 330 Ω resistor | J1 female pin 3 (DIN) | Yellow 22 AWG, 20 cm | Spliced to the pigtail wire |
| 5V bus | J1 female pin 1 (5V) | Red 22 AWG | Spliced |
| GND bus | J1 female pin 2 (GND) | Black 22 AWG | Spliced |
| 1000 µF capacitor | Across J1 female pins 1 and 2, at the plug | Its legs | Long leg (+) to pin 1's wire, striped leg (−) to pin 2's wire. Solder each leg into the pigtail splice, heat-shrink each leg, then a 4 mm sleeve over the capacitor and both splices. |
| J1 female pin 4 (DOUT) | J2 female pin 1 (LED data) | Yellow 22 AWG, 25 cm | Leave the end free until stage 7 |
| J1 female pin 1 and 2, at the splice | J2 female pins 2 and 3 (LED 5V, LED GND) | Red, black 22 AWG, 25 cm | Join them in the same splices as the capacitor. Leave the ends free until stage 7. |

**Halo side (male J1):**

| From | To | Wire | Joint |
|---|---|---|---|
| Strip input end: 5V, DIN, GND pads | J1 male pins 1, 3, 2 | Red, yellow, black, about 30 cm | Soldered to the pads, then threaded through the Ø6 hole, then spliced to the pigtail |
| Strip output end: DO pad | J1 male pin 4 | Yellow or white, about 30 cm | Soldered to the pad, same route |

The input end is the one the arrows on the strip point **away** from. Cut the strip to go once round the slot (on the built tower: 88 LEDs of a dense 5 mm strip; 26 on a 60/m strip), across the middle of a set of
copper pads. Tin the pads first, then the wire, then join them; 2020 strip pads are small, so keep the iron quick.
If the strip came with factory leads and JST plugs on its ends, cut them off and desolder the stubs: they are too
bulky for the 2.2 mm slot. Leave the output end's 5V and GND pads empty (tape over them). If 22 AWG is too fat at
the pads, DIN and DO can be thin 28 AWG; keep 5V and GND at 22 AWG (24 AWG at the thinnest).

**Check:**

1. With J1 apart, beep J1 female pin 1 to pin 2: no lasting beep (the capacitor charging gives a short one).
2. J1 male: beep pin 3 to the strip's DIN pad and pin 4 to its DO pad: both beep. Pin 1 to pin 2: no beep.
3. Plug J1 together. In WLED, **Config → LED Preferences**: length = the number of LEDs on your halo strip (88 on the built tower), GPIO 4, WS281x, GRB, current limit 700 mA. Save. Segment 0 must stop at the same number: if only part of the ring lights, the length is too short.
4. Switch on. All halo LEDs light. Pick red on the colour wheel: all red. If red and green are swapped, the colour
   order is wrong. If the first LED flickers, check the resistor and the capacitor.

## Stage 4: microphone (J5)

| From | To | Wire | Joint |
|---|---|---|---|
| 3V3 splice | J5 female pin 1 | Orange | Spliced |
| Signal GND splice | J5 female pin 2 | Black, thin | Spliced |
| ESP32 GPIO15 | J5 female pin 3 | Green | Into the hole, spliced to the pigtail |
| ESP32 GPIO16 | J5 female pin 4 | Green | Same |
| ESP32 GPIO17 | J5 female pin 5 | Green | Same |
| J5 male pins 1-5 | Mic VDD, GND, SCK, WS, SD | The pigtail's own wires, about 10 cm | Soldered into the mic's holes |
| Mic L/R | Mic GND | A short wire bridge on the mic board | Soldered |

**Check:**

1. Switch on, J5 apart: female pin 1 to pin 2 is 3.3 V.
2. Plug in. Pick an audio-reactive effect (for example "Gravimeter") on the halo and clap or play music:
   the light follows. The AudioReactive line on the **Info** page shows a level that rises with sound.

## Stage 5: load cells and HX711

All on the foot and the post, so no plug. The cells' leads come up the slot past each cell's fixed (M5) end and run
along the seat floor to the HX711. Keep them under the load ring, not touching it.

| From | To | Wire | Joint |
|---|---|---|---|
| All three cells' red | HX711 E+ | The cells' own leads | Twist the three together, solder into the hole |
| All three cells' black | HX711 E− | Same | Same |
| All three cells' white | HX711 A− | Same | Same |
| All three cells' green | HX711 A+ | Same | Same |
| 3V3 splice | HX711 VCC (and VDD, if the board has both) | Orange, 15 cm | Soldered |
| Signal GND splice | HX711 GND | Black, thin | Soldered |
| ESP32 GPIO39 | HX711 DT (DOUT) | White, 15 cm | Soldered |
| ESP32 GPIO40 | HX711 SCK | Grey, 15 cm | Soldered |

**Check:**

1. Switch on. HX711 E+ to E−: a few volts, not 0.
2. **Info** page: the scale reading changes when you press on a cell and comes back when you let go. If it goes
   **down** when you press, swap the A+ and A− wires. Taring and calibration come later
   ([beer level](13-beer-level.md#setup)).

## Stage 6: glass position switches (J6)

Three A3144 hall switches in the halo, on 5 V.

**A3144 pins:** marked face toward you, legs down: left **Vcc**, middle **GND**, right **Out**.

| From | To | Wire | Joint |
|---|---|---|---|
| 5V bus | J6 female pin 1 | Red | Spliced |
| GND bus | J6 female pin 2 | Black | Spliced |
| ESP32 GPIO1 | J6 female pin 3 | Blue | Into the hole, spliced |
| ESP32 GPIO2 | J6 female pin 4 | Blue | Same |
| ESP32 GPIO8 | J6 female pin 5 | Blue | Same |
| J6 male pin 1 | Vcc of all three switches | Thin 5-core, about 25 cm to the first switch, 15 cm between them | Daisy-chained leg to leg |
| J6 male pin 2 | GND of all three switches | Same | Same |
| J6 male pins 3, 4, 5 | Out of switch 1, 2, 3 | One core each | Soldered to the leg |

No resistors: the ESP32's own pull-ups hold the outputs at 3.3 V. Bend the legs 90° so each switch lies flat, marked
face up, and heat-shrink every leg.

**Check:**

1. Switch on, J6 apart: female pin 1 to pin 2 is 5 V. Female pins 3, 4, 5 to pin 2: 3.3 V each (the pull-ups).
2. Plug in. **Info** page, "Glass position": hold the marker magnet's south face over each switch in turn and the
   number changes. If none react, flip the magnet.

## Stage 7: post lead (J2), uplight ring and tap sensor on the bench

J2 joins the ESP32 to the slip ring. Its female half is a lead that runs up the inside of the post and out of the
hole in the post cap. The SH pigtail wires are thin and 10 cm, so extend them with kit wire to reach the ESP32
(about 25 cm in all), spliced inside the post.

| From | To | Wire | Joint |
|---|---|---|---|
| J1 DOUT wire (stage 3) | J2 female pin 1 (LED data) | Yellow | Spliced |
| J1 5V wire (stage 3) | J2 female pin 2 (LED 5V) | Red | Spliced |
| J1 GND wire (stage 3) | J2 female pin 3 (LED GND) | Black | Spliced |
| 3V3 splice | J2 female pin 4 (sensor 3V3) | Orange, thin | Spliced |
| Signal GND splice | J2 female pin 5 (sensor GND) | Black, thin | Spliced |
| ESP32 GPIO3 | J2 female pin 6 (sensor out) | Blue, thin | Into the GPIO3 hole, spliced to the pigtail |

**Your uplight ring:** its pigtail has red 5V, white GND and green data, ending in a female JST SM 3-pin. Look at
where the green wire is soldered on the ring's back: the pad next to it is labelled **DI** (or DIN) or **DO** (or
DOUT).

- **DI:** the pigtail is the ring's input. Cut the plug off about 3 cm from the ring; the three wires are the ring's
  input leads.
- **DO:** the pigtail is the ring's output, and you'll need it for the logos (stage 10). Find the other three pads,
  labelled DI, 5V (or VCC) and GND, and solder three new wires there (yellow, red, black, about 10 cm) as the input.

Data only goes in at DI. Wired to DO, the ring stays dark and nothing breaks.

**Bench test:** solder the ring's input (DI, 5V, GND) to the J2 **male** pigtail pins 1, 2 and 3. This is the male
half that later goes on the slip ring's rotor leads, so you'll unsolder the ring again after the test. Leave pins 4-6
free.

**Check:**

1. Before plugging in, switch on and measure on the J2 female socket: pin 2 to pin 3 is 5 V; pin 4 to pin 5 is 3.3 V;
   pin 2 to pin 4 is about 1.7 V, not 0 (so 5 V and 3V3 aren't swapped).
2. Switch off, plug J2 together, WLED length 112 (88 halo + 24 ring). Switch on: the halo and the ring light. The ring
   lighting proves the halo's DOUT reaches J2.

**Tap sensor, bench test:** the sensor's own wiring (the tower half of J3) is final, so do it now:

| From | To | Wire | Joint |
|---|---|---|---|
| J3 male pin 1 | SS49E pin 1 (Vcc) | Thin 3-core, long enough to run down the tower body from the arm to just above the cup rim (about 40 cm; cut it to length at stage 11) | Soldered to the leg, 1.5 mm heat-shrink |
| J3 male pin 2 | SS49E pin 2 (GND) | Same | Same |
| J3 male pin 3 | SS49E pin 3 (Out) | Same | Same |

**SS49E pins:** hold it with the flat, marked face toward you and the legs down. Left is **1 Vcc**, middle **2 GND**,
right **3 Out**.

Then splice the J3 **female** pigtail's three wires to the J2 male pigtail's pins 4, 5 and 6 (pin 1 to 4, 2 to 5,
3 to 6), for the test only.

**Check:**

4. With J2 plugged in and J3 apart, switch on. On the J3 female: pin 1 to pin 2 reads 3.3 V.
5. Switch off, plug J3 together, switch on. Sensor pin 3 to pin 2: about 1.6 V with no magnet near. Bring a magnet close: it moves up or down by a volt or more.
6. WLED **Info** page: "Tap raw" moves when you wave the magnet past.
7. Unsolder the ring and the J3 female pigtail from the J2 male pigtail. The J2 male goes on the slip ring at stage
   10, the J3 female into the cup at stage 11.

## Stage 8: amplifier and speaker (J4)

All on the fixed side. The amp sits on the post, the speaker in the column wall.

| From | To | Wire | Joint |
|---|---|---|---|
| 5V bus | Amp Vin | Red 22 AWG | Spliced on the bus, soldered into the amp's Vin hole |
| GND bus | Amp GND | Black 22 AWG | Same |
| ESP32 GPIO5 | Amp BCLK | Purple, 10 cm | Soldered both ends |
| ESP32 GPIO6 | Amp LRC | Purple | Same |
| ESP32 GPIO7 | Amp DIN | Purple | Same |
| Amp GAIN, SD | Nothing | | Leave free (9 dB gain, mono mix) |
| Amp speaker + | J4 female pin 1 | Red, 20 cm | Screw terminal or pad |
| Amp speaker − | J4 female pin 3 | Black | Same |
| Speaker red (+) | J4 male pin 1 | Its own lead | Cut off its PH 2.0 plug and splice |
| Speaker black (−) | J4 male pin 3 | Its own lead | Same |

Leave J4 pin 2 empty. (If you'd rather keep the speaker's own PH 2.0 plug, put its mating PH 2.0 socket on the amp
lead instead of J4.)

**Check:**

1. Beep amp Vin to GND: no lasting beep.
2. Switch on. Amp Vin to GND: about 5 V.
3. WLED **Info** page, line "Tap sounds (pull / close)": two numbers (the sound files found, `0 / 0` before any are
   uploaded). The firmware can't tell whether an amp is connected (the I2S data only goes one way), so "no
   amplifier, check the pins" only shows if GPIO5-7 couldn't be set up, never because the amp is missing.
4. The real test needs the tap sensor: after stage 7, upload a sound ([ESP32 setup](10-esp32-setup.md#7-sounds)) and
   wave the magnet past the sensor: a pull sound plays.

## Stage 9: glass pad readers (J7, J8, J9)

One RC522 mini under each glass plate. Do them one at a time.

**On each reader:** bridge **RST** to **3.3V** with a blob of solder or a short wire. Leave **IRQ** free.

| From | To | Wire | Joint |
|---|---|---|---|
| 3V3 splice | J7/J8/J9 female pin 1 | Orange | Chain the three through one or two splices |
| Signal GND splice | Each female pin 2 | Black, thin | Same |
| ESP32 GPIO12 | Each female pin 3 (SCK) | White | One wire from the pin to a splice, then one to each socket |
| ESP32 GPIO11 | Each female pin 4 (MOSI) | Grey | Same |
| ESP32 GPIO13 | Each female pin 5 (MISO) | Brown | Same |
| ESP32 GPIO9 / GPIO10 / GPIO14 | J7 / J8 / J9 female pin 6 (SDA) | One each | Into the hole, spliced to its socket |
| Reader male pins 1-6 | Reader 3.3V, GND, SCK, MOSI, MISO, SDA | 28 AWG, about 20 cm | Soldered to the pads, down the plate groove |

Label J7, J8 and J9 with the plate they belong to (plate 1, 2, 3). Swapping two only swaps which plate is which.

**Check (per reader):**

1. Switch on, socket apart: pin 1 to pin 2 is 3.3 V.
2. Plug in and restart. **Info** page, "Glass pads": the reader is listed, not "no reader". Hold a sticker over it:
   its ID or name shows.

## Mount the harness

Stages 1 to 9 are done on the bench. Now mount everything on the post and put the column on:
[assembly steps 4 to 6](08-assembly.md#4-electronics-on-the-post). Plug J1, J4, J5, J6 and J7-J9 together before
the column comes down over the post; leave J2 lying on the post cap. Stages 10 and 11 happen during assembly steps 7
to 9, and stage 12 at step 10.

## Stage 10: slip ring, uplight ring and logos (in the cup)

Do this at [assembly step 7](08-assembly.md#7-halo-slip-ring-and-bearing-on-the-cup), with the cup on the bench and
the base next to it: J2 lies on the post cap and plugs in for the tests.

**First, the slip ring's leads.** Beep each rotor lead to each housing lead and write down which colour on one side
goes to which colour on the other (usually the same colour). Turn the housing while beeping: the beep stays on.
Check that no two rotor leads beep to each other. Then glue the flange under the cup floor and thread the six
housing leads up through the Ø6 hole, as in the assembly step.

**Rotor leads (fixed side, J2 male):** cut them to about 6 cm and splice them to the J2 male pigtail:

| Rotor lead | J2 male pin |
|---|---|
| Choose one for LED data | 1 |
| Choose one for LED 5V | 2 |
| Choose one for LED GND | 3 |
| Choose one for sensor 3V3 | 4 |
| Choose one for sensor GND | 5 |
| Choose one for sensor out | 6 |

Use 1.5 mm heat-shrink on each splice and stagger them so the bundle stays thin enough for the Ø10.6 cap hole.
Write the colour list on a label round the leads.

**Housing leads (turning side):** the three matching LED leads go to the uplight ring's input; the three sensor leads
wait for stage 11.

| Housing lead | To | Joint |
|---|---|---|
| LED data | Ring **DI** | Soldered to the pad, or spliced to the input lead from stage 7 |
| LED 5V | Ring 5V | Same |
| LED GND | Ring GND | Same |
| Ring DO, 5V, GND (the output pads, or the green/red/white pigtail if it's on DO) | First logo strip piece DIN, 5V, GND | 10 cm wires down the slot under the ring and along the deep groove to the first light box |
| Logo piece 1 output DO, 5V, GND | Logo piece 2 input DIN, 5V, GND | Short wires in the groove round the underside |
| Logo piece 2 output | Logo piece 3 input | Same |

Keep every joint inside the ring's middle opening or in the grooves, flat, so nothing stands above the pocket: the
tower collar sits on top. The logo strip from the IP67 roll comes out of its silicone sleeve; cut off the plugs at
its ends. Each piece's arrows point away from the groove it is fed from.

**Check:**

1. Housing LED 5V to LED GND, at the ring: no beep.
2. Plug the rotor plug into J2. WLED length 127 (88 + 24 + 15). Switch on: halo, ring and all 15 logo LEDs light.
3. Hold the slip ring's key still and turn the cup slowly through a full turn: nothing flickers.
4. Make the three segments (halo 0-88, uplight 88-112, logos 112-127) as in
   [ESP32 setup](10-esp32-setup.md#4-led-settings) and give each its own colour, to see each part lights where it
   should.

## Stage 11: tap sensor through the cup (J3)

The sensor is on the tower, so it crosses the slip ring and unplugs at the cup rim. Do this at
[assembly step 9](08-assembly.md#9-tower-and-tap-sensor), once the cup is wired.

**Cup half (female J3):** the SM pigtail's wires are too thick for the 3.5 × 2.5 mm channel, so cut them about 3 cm
from the plug and splice on thin 28 AWG wire for the run down the channel.

| From | To | Wire | Joint |
|---|---|---|---|
| Housing lead: sensor 3V3 | J3 female pin 1 | Orange 28 AWG, down the cup channel | Spliced in the floor channel near the Ø6 hole |
| Housing lead: sensor GND | J3 female pin 2 | Black 28 AWG | Same |
| Housing lead: sensor out | J3 female pin 3 | Blue 28 AWG | Same |

**Tower half (male J3):** already wired at stage 7. Run it down the tower body under clear tape so the plug ends just
above the rim. If there's a lot of spare wire, shorten it at the plug end and solder the plug back on.

**Check:**

1. Switch on, J3 apart. On the cup half: pin 1 to pin 2 is 3.3 V, never 5 V. If it reads 5 V, a slip ring circuit is
   swapped: stop and recheck stage 10.
2. Plug J3 together. Sensor pin 3 to pin 2: about 1.6 V with no magnet near. Bring a magnet close: it goes up or down
   by a volt or more.
3. WLED **Info** page: "Tap raw" moves when you wave the magnet past. Calibration comes later
   ([ESP32 setup](10-esp32-setup.md#5-calibrate-the-tap-sensor)).

## Stage 12: everything together

1. All plugs in. **Config → LED Preferences**: length 127, current limit 700 mA, then the segments and presets from
   [ESP32 setup](10-esp32-setup.md#4-led-settings).
2. Set all three segments to full white for a minute: nothing turns off or resets. If the ESP32 restarts, a 5 V or
   GND joint is weak; feel the splices for one that gets warm.
3. Calibrate the tap sensor, tare the scale and name the glass positions: [assembly step 10](08-assembly.md#10-switch-on).

## What to buy for the wiring

Already bought: 5 × JST SH 6-pin **female** pigtails (enough for J2, J5, J7, J8, J9) and 10 × JST SM 3-pin
**female** (J3, J4 and spares), the capacitors and the 22 AWG wire. Still to buy:

| Part | For | Qty | Search for |
|---|---|---|---|
| JST SM 3-pin **male** pigtails | J3 tower half, J4 speaker half, a bench test lead | 3 (a 10-pack, or male + female pairs) | "JST SM 3 pin male pigtail" |
| JST SM 4-pin pair | J1 halo | 1 pair | "JST SM 4 pin male female pigtail" |
| JST SM 5-pin pair | J6 glass switches | 1 pair | "JST SM 5 pin male female pigtail" (sold for RGBW strips) |
| JST SH 6-pin **male** pigtails, 1.0 mm | J2, J5, J7, J8, J9 | 5 (buy 10 pairs, 20 cm) | "JST SH 1.0 6 pin male female cable 20cm" |
| 28 AWG silicone wire, several colours | Tap sensor run, mic, readers | about 5 m | "28AWG silicone wire" |
| 330 Ω resistor | GPIO4 data line | 1 | The resistor kit on the [buy list](aliexpress-parts.md) (the one you have is borrowed) |
| Heat-shrink assortment | Every joint | 1 box | "heat shrink tube assortment" |

Check before ordering: the SM 3-pin bag (variant "sm-3p-F") may have come with males too. Buy each type from one
listing so the halves mate: SM and SH halves from different brands sometimes don't latch.
