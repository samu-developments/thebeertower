# 15. Mood camera (plan)

**Status: plan.** The goat head and the new cover are modelled in `beer_tower_cover.FCMacro` (see
[the goat cam](#where-it-goes-a-goat-head-on-the-cover)), but not printed or tested yet. Nothing is in the firmware
yet. Prices are estimates from memory, not checked live.

The idea: a camera on the tower sees the whole room, 360° round. The stats page shows that picture as one long
strip, next to how loud the room is, and turns both into a "mood" score: quiet, cosy, good mood or party.

## Recommendation

**One fisheye camera, pointing straight up, in the top cover: the "goat cam".**

- A XIAO ESP32-S3 Sense board with a 220° fisheye OV5640 camera, a small LiPo cell and a switch, all inside a
  goat head standing on the [top cover](06-top-cover.md). The lens looks up from the goat's crown, and its eyes glow
  red while the camera is on.
- A 220° lens pointing up sees the ceiling and the whole ring round the tower, down to about 20° below level. The
  top of the tower is the highest point on the table (about 580 mm above it), so nothing on the tower blocks the
  view, and the faces round the table sit just below level, inside the picture.
- **No stitching.** One fisheye picture already holds all 360°. The phone's browser "unrolls" the round picture
  into a strip, which is a fixed pixel lookup, done in a few tens of milliseconds.
- The cover has its own battery, so nothing crosses the slip ring (all 6 circuits are taken) and the tower still
  lifts out for cleaning. The tower's own ESP32 never handles a picture: the phone fetches it straight from the
  camera.
- The noise level comes from the microphone that's already in the column ([music mode](12-music.md)), through a
  small addition to `tap_pour`.

Build it in three steps, each useful on its own:

1. **Noise and pours only.** Firmware and page change, no new parts. Mood from noise level and how fast glasses are
   being filled.
2. **Goat cam.** New cover, camera board and camera firmware. Adds the 360° strip, motion and brightness.
3. **Faces and smiles (optional).** Runs in the phone's browser, nothing new on the tower.

## Options compared

| Option | What it is | For | Against | Cost |
|---|---|---|---|---|
| **Fisheye up, in the cover** (pick) | 1 board, 220° lens looking up | One camera, no seams, no moving parts, sees over everything on the table, own battery | Less sharp at the edges, where the faces are. The tower gets about 100 mm taller with the head. | ~350-400 kr |
| 3-4 cameras round the cover | 3-4 camera boards with 120-160° lenses facing out | Sharper faces | 3-4 boards, batteries and Wi-Fi clients. Seams to line up. Cover gets crowded. | ~550-700 kr |
| One camera that turns | 1 board on a small stepper or servo in the cover, 5-6 shots per round | Sharp, cheap | Moving parts and noise in a push-fit cover. A round takes ~10 s, so people move between shots and the seams tear. | ~300 kr |
| Cameras on the column | Boards on the column, powered from the base battery | No extra battery | The tower blocks a wide wedge behind it, the glasses block the rest, and it looks at stomachs, not faces. | ~400-600 kr |
| Use the S3 Pro itself | | No extra board | Not possible: it has no camera connector, and a camera needs about 16 pins that are already used for sound, mic, scale and switches. | |
| Raspberry Pi Zero 2 W + fisheye Pi camera | A small Linux computer in the cover | Sharper, could score smiles itself and keep a mood history | 0.3-0.5 A at 5 V, so 4-5 hours on a cell that fits. More to set up. | ~700-900 kr |

The tower can't turn a camera for us either: it only turns by hand between the three glasses, and a motor was ruled
out.

## The goat cam

### Parts (estimates, not checked live)

| Part | Why | Need | Price |
|---|---|---|---|
| Seeed XIAO ESP32-S3 Sense | Small ESP32-S3 with 8 MB PSRAM (holds a 5 MP picture), a 24-pin camera connector and a LiPo charger on board | 1 | ~170 kr |
| OV5640 fisheye camera, 200-220°, 24-pin, 100-150 mm FPC | 5 MP with a lens that sees the whole ring. Swap it in for the camera the XIAO comes with. The long cable reaches from the board to the lens. | 1 | ~90-130 kr |
| LiPo cell 3.7 V, ~1500 mAh, flat (about 50 × 34 × 10 mm) with JST plug | Runs the cover for a night | 1 | ~60-90 kr |
| Mini toggle switch, 6 mm bushing | Hard off: no power, no camera | 1 | ~10 kr |
| 3 mm red LED + 1 kΩ | The goat's eyes: lit while the camera is on | 2 | ~5 kr |

About **350-400 kr** in all. Check the fisheye module's pinout says "for ESP32" (some OV5640 modules are wired for
other boards), and check the XIAO version: newer Sense boards ship an OV3660, which also works but has a narrower
lens.

### Where it goes: a goat head on the cover

![Goat cam, modelled](img/goat-cam-3q.png)

The camera sits in a 3D goat head standing on the cover, with the lens on its crown. It's modelled in
`beer_tower_cover.FCMacro`, from the outlines of the [concept drawing](img/goat-cam-concept.png).

- **Head:** shaped after a real goat in profile, low-poly like the logo, facing the tap (the pry notch side, where
  "GOAT" reads). 52 mm from nose to the back of the skull, 72 mm across the ears. A long, straight face from the
  forehead to the nose, level, with a dark nose pad and only a small goatee under the chin. The muzzle is narrower
  than the skull.
- **Horns:** they arc up and back, then curve down behind the head. Their highest point is 7 mm below the lens.
- **Ears:** point out and back, from behind the eyes.
- **Lens:** a 220° fisheye in a Ø14 bore on a Ø18 stem on the crown, pointing up, with a dark bezel round it. The
  bezel top is 58 mm above the cover and 88 mm above the top of the tower. Nothing on the head is higher.
- **Eyes:** the privacy light. A 3 mm red LED behind each eye shines through a 1 mm clear window, lit whenever the
  camera is on.
- **Neck:** short, slanting back from the head to the cover like a real goat's, 26 mm wide. It only carries the
  camera cable and the LED wires, in a 13 × 4 mm channel from the box up to the lens. The fisheye module needs a
  100-150 mm cable.
- **Cover:** 30 mm tall (`COVER_H`, was 22) and now the box for everything else: the LiPo cell in the front half,
  and the XIAO board lying flat at the back with its USB-C socket through the skirt for charging. The on/off switch
  sits in the front of the skirt. A floor plate, held by 4 M3×10 screws, seals it from the cold beer below, so
  condensation stays out, and comes off to reach the inside. The flat goat logo on top gives way to the head;
  "GOAT" stays on top, in front of the neck.

![Goat cam from the side](img/goat-cam-side.png)

![Inside the goat cam](img/goat-cam-inside.png)

#### Parts

| Part | Colour | How it prints |
|---|---|---|
| `cover_body` + `cover_inlay` | green + white | Upside down, top on the bed, like the old cover. No supports. |
| `cover_floor` | green | Flat, fences up. |
| `goat_head_left` + `goat_eye_left`, `goat_head_right` + `goat_eye_right` | white + clear | Each half lying on its flat middle face, eye window as a second filament. The hollow inside has 45° walls, so no supports. |
| `goat_horn_left`, `goat_horn_right` | horn colour | On their flat inner face. Glued into pockets in the head. |
| `goat_nose` | dark | Front face down. Glued on, with a peg into the muzzle. |
| `goat_bezel` | dark | Top down. Slides over the stem and holds the two halves together at the top. |

The head is split down the middle so each half prints flat with no supports, and so the cable, LEDs and lens can be
laid in before closing it. The only bridges are the cable channel (4 mm) and the USB-C slot.

#### Screws and inserts

| What | Screws | Inserts (M3, Ø4.2 holes 5.5 deep) |
|---|---|---|
| Floor plate to the cover | 4 × M3×10 button head, from below | 4, in bosses under the top plate |
| Head halves to each other | 2 × M3×10 socket head, from the left side (neck and muzzle) | 2, in the right half |
| Neck to the cover | 4 × M3×8, up through the top plate from inside the box | 4, 2 in the bottom of each half |

The floor screw heads sit inside the glass tube, so they clear its wall.

#### Putting it together

1. Press the inserts in. Glue the horns into the head halves.
2. Push the LEDs into their sleeves behind the eyes. Lay the camera cable and the LED wires in the channel of one
   half, with the lens module at the top.
3. Close the halves with the two M3×10 screws, and push the bezel down over the lens and the stem. Glue on the nose.
4. Feed the cable through the slot in the cover top and screw the neck down from inside the box.
5. Fit the switch, the XIAO (USB-C into its slot) and the cell, then the floor plate.

#### Not checked yet

- The fisheye module's size: the lens bore (`LENS_D` 14, `LENS_DEPTH` 12) is a guess until it's bought.
- The width of its cable: the channel is 13 mm (`CABLE_W`).
- The height of the USB-C socket above the floor plate (`XIAO_USB_Z` 6.5): measure the XIAO with its camera board
  fitted, and shim it if needed.
- Wall round the cable channel is about 1.8 mm at the throat. Fine in PETG, but check the first print.

What the camera can see:

| What | Hides the view below | Where |
|---|---|---|
| The lens itself | 20° below level | All round |
| Horns | About 18° below level | Behind the head, to the back left and back right |
| Ears | About 26° below level | Left and right |
| Cover edge | About 40° below level | All round |
| Muzzle | About 38° below level | Front |

Seated heads are about 100 mm below the top of the tower: 11° below level at 0.5 m away, 6° at 1 m, 3° at 2 m.
With the lens this high, they're all in view, all the way round. The horns only cut off someone leaning in close
behind the head. A lens straight on the cover would have been worse: the cover's own edge would hide everything
below about 12°.

The cover still turns with the tower, and the page just needs to know where the middle of the picture is once (see
[setting it up](#setting-it-up)).

### Power

The XIAO with Wi-Fi on uses about 80-100 mA, and the OV5640 another 100-150 mA while it takes a picture. With the
camera powered down between pictures and one picture every 10 seconds, that averages about 120 mA, so 1500 mAh
lasts some 10-12 hours. One picture every 30 seconds gets closer to 24 hours. Charge it over USB-C between parties,
or leave it plugged in. Battery level goes on the page.

### Wi-Fi load

A 5 MP JPEG is about 300-400 KB. The camera only sends one when someone has the page open, at most once every
10 seconds: under 0.5 Mbit/s, nothing for a home network. The camera works out motion and brightness itself from a
small, scaled-down copy of each picture, so the mood score keeps running with nobody watching. The tower's ESP32 has
no extra load besides one small JSON call.

### Camera firmware

Not WLED: a small sketch of its own (Arduino, `esp32-camera` library), in `firmware/goatcam/` when built.

| Call | What it does |
|---|---|
| `GET /capture.jpg` | Takes a picture now and sends it. Nothing is saved. Refused while the camera is off. |
| `GET /api/cam` | `on`, `motion` (0-100, how much changed since the last picture), `bright` (0-100), `battery` (%), `minutesLeft` before auto-off. |
| `POST /api/cam` `on=1` / `on=0` | Turns the camera on or off. Needs the same PIN as the tower's settings. |

Both answer with `Access-Control-Allow-Origin: *`, because the page comes from the tower and the browser must be
allowed to read the camera's pixels to unroll the picture.

## Noise level

The INMP441 is already listening for [music mode](12-music.md). `tap_pour` can read AudioReactive's numbers and
serve them:

- Use the raw level, before AudioReactive's automatic gain (AGC). AGC is there to make the light move the same at a
  quiet party and a loud one, which is the opposite of what a noise meter needs.
- Turn it into rough decibels: the INMP441 gives a known digital level for a known loudness, so the result is close
  to a real dB reading. Fine-tune it once against a sound meter app on a phone (`dbOffset` setting).
- Skip the moments the tower plays its own pull sound, so a pour doesn't count as a shout.
- `GET /api/sound`: `db` now, `avg` over the last 2 minutes, `peak` tonight, and one value per minute for the last
  hour for the graph. Each night in `/pours.json` also gets its average and loudest minute, so the Nights table can
  show the loudest party.
- Only levels are kept. Nothing is recorded, and nothing could be: AudioReactive never stores sound.

## Mood score

Worked out in the page, 0-100:

| Part | Points | From | Scale |
|---|---|---|---|
| Noise | 40 | `/api/sound` `avg` | 45 dB = 0, 75 dB = 40. Talk and music are the strongest sign of a good evening. |
| Pours | 20 | `/api/pours` `recent` | Glasses filled in the last 30 minutes, 6 or more = 20. |
| Motion | 20 | `/api/cam` `motion` | People moving about. Averaged over a few minutes so one walk past doesn't count. |
| Faces | 20 | Step 3, in the browser | Faces seen, and how many are smiling. |

If the camera is off or step 3 isn't on, the remaining parts are scaled up to 100. The page shows a label (0-25
quiet, 25-50 cosy, 50-75 good mood, 75+ party), the parts that make it up, and the last hour as a line.

Brightness isn't scored on its own (lights down could be a party or bedtime), but it helps: in a dark room motion
and faces are less reliable, so their weight drops.

### Faces and smiles (step 3)

The browser runs a face detector (MediaPipe Face Landmarker, which also gives a smile value per face) on the
unrolled strip. It runs on the phone that has the page open, and the picture never leaves the phone and the camera.
The phone loads the detector code from the internet the first time; that's code coming in, no picture going out.
It could instead be stored on the XIAO's microSD card.

Expect it to work for people round the table (faces about 60-80 pixels wide at 1.5 m) and to miss most people
across the room (about 40 pixels at 3 m). Because it only runs while the page is open, faces only count when
someone is watching. For a mood history that includes smiles, it would need the Raspberry Pi option above.

## On the page

A **Mood** section at the top of [`stats.htm`](../firmware/web/stats.htm), added as entries in `SECTIONS`:

- The mood label and score, big, with its parts as small bars.
- The noise level in dB, with a bar and the last hour as a graph.
- The 360° strip, refreshed every 10 seconds, scrolling sideways on a phone. By default it's pixelated (blocks of
  about 12 pixels) so it shows the room and the light, not who's there. A "Sharp" button shows it clearly for 30
  seconds.
- Camera on/off button, battery and time to auto-off.

The strip is kept steady while the tower turns: the cover turns with the tower, and `/api/pours` already says which
of the three glasses the tap is at, so the page turns the strip back by 120° per position.

## Privacy

People in the room are being photographed, so:

- **Off by default.** Turned on from the page (with the PIN), and it turns itself off after 4 hours, or at
  `nightStart` the next day, whichever comes first.
- **You can see it's on.** The goat's eyes glow red while the camera is on. The firmware turns them on before it starts
  the camera.
- **Hard off.** The switch cuts the power. Or just lift the cover off.
- **Nothing is stored.** Pictures live in the camera's memory until the next one replaces them. No SD card, no
  cloud, no history. Only numbers (motion, brightness, noise) are kept.
- **Home network only.** The camera has no internet service and nothing is sent outside. Don't forward its port on
  the router.
- **Pixelated by default** on the page. Face detection works on the sharp picture in the phone's memory and throws
  it away.
- **Tell your guests.** A small "goat cam" note by the tower is enough. Photographing your own guests at home is
  private use, which data protection rules generally leave alone, but posting the pictures anywhere is not.
  (General information, not legal advice.)

## Setting it up

Once built: join the camera to the home Wi-Fi from its own setup hotspot, give it a fixed address on the router, and
type that address into a new `tap_pour` setting, `camHost`, which `/api/sound` passes to the page. Then on the page,
press **Line up**: it shows the round picture once, you drag a circle to its edge, and turn the strip so position 1
faces the right way. That's saved on the tower.

## Still to decide

- Fisheye listing: the lens size sets the bore and bezel on the crown.
- The update rate (10 s gives a lively page, 30 s a full day of battery).
- Whether the mood should also drive the lights, for example the logos turning from amber to party colours as the
  score climbs.
