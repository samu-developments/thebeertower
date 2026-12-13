# 17. Glass pads (pours per person)

Everyone gets their own pad: a thin printed disc with their name and a goat on top and an NFC sticker underneath.
Put your pad in the recess of a glass plate and stand your glass on it. A small RFID reader under each plate reads
the pad, so every pour from that position is booked to you. The stats page then shows who has poured what tonight
and in total, and the halo flashes your colour when your pad goes down.

## Without the readers: pick your spot on the page (how the tower runs now)

The RC522 readers are not fitted (2026-12-13), so `useReaders` is off (Config → Usermods → GlassPads, the default)
and people tell the tower where they stand instead:

1. Open `http://<tower>/stats.htm` on your phone. The first time it asks **Who are you?**: type your name and pick a
   colour, or tap your name if you've been here before. The phone remembers you (a cookie, kept a year), so next
   time you skip this.
2. Tap **Front**, **Left** or **Right** (the glass position names) for the spot you're at. Pours from that spot are
   now booked to you, and the halo flashes your colour. A spot someone else has shows their name: tapping it takes
   it over. Taking a spot frees the one you were on.
3. **Leave** frees your spot. **Not you?** forgets the name on this phone, so someone else can use it.

People are kept by name, so the same name on another phone is the same person with the same counts. A spot stays
taken until someone else takes it or its person leaves; a reboot frees all spots. API:
`POST /api/pads action=claim&plate=1..3&name=..&color=%23rrggbb` and `action=leave&plate=..`, no PIN needed. Fitting
the readers later: turn `useReaders` on and reboot; a pad read on a plate takes over from a claimed spot.

![Glass pad](img/rfid-pads/pad.png)

![Pad in a glass plate](img/rfid-pads/plate_pad.png)

## How it works

- **The pad** (`beer_tower_pad.scad`) is Ø61.7 × 1.6 mm. Its top has the goat and the name inlaid flush in other
  colours, so the glass stands flat on it. A 25 mm round NTAG213 or NTAG215 sticker goes in a Ø26 × 0.4 mm pocket
  in the underside.
- **The plate** has a pocket for the pad under its glass recess (`GLASS_PAD_T`). The glass stands on the pad at the same
  height as before, so the raise and the 10 mm spout gap don't change, and the 2 mm recess wall above the pad still
  holds the glass.
- **Lifting it out:** a Ø17 finger notch on the outer side of the recess goes down to the pocket floor. Push a
  fingertip into it, under the pad's chamfered edge, and tip the pad up. The pad is round, so it goes back in either way round.
- **The reader** is an RC522 mini board (37.5 × 20 mm measured, 3.3 V, SPI) in a pocket in the plate's underside (38.5 × 20.5 × 3.8 mm), antenna side
  up, right under the pad. There is 1.4 mm of plastic between them, well inside the RC522's 2-3 cm range. The cork
  sheet closes the pocket.
- **No slip ring:** the plates sit on the foot, which doesn't turn, so the readers' wires go straight to the ESP32.
  Each one runs in a groove under the plate to a Ø6 hole through the tongue and the foot, 59 mm from the centre, and
  comes up inside the column next to the post.
- **Who gets the pour:** the hall switches already say which plate the tap is over ([pour stats](14-pour-stats.md)).
  When the tap opens, the pour goes to the pad on that plate. If there's no pad yet, it goes to the first one put
  down before the pour ends. No pad means a guest pour: it still counts for the glass position, just not for anyone.

## Make your own pad

`beer_tower_pad.scad` is a single OpenSCAD file built for the Customizer, so it can be shared as is (on MakerWorld
with the Parametric Model Maker, on Printables or Thingiverse, or just the file). Open it in
[OpenSCAD](https://openscad.org), open **Window → Customizer**, and change:

| Setting | Default | What it does |
|---|---|---|
| `name` | GOAT | Your name. 6 letters fit at full size; longer names shrink to keep a 2 mm margin (the console says so). |
| `logo` | goat | `goat` (the tower's goat head), `none`, or `svg` to use your own logo from `logo_file`. |
| `base_color`, `logo_color`, `text_color` | | Colours for the preview, and a reminder of which filament goes where. |
| `part` | all | `base`, `logo` or `text` exports just that colour as its own STL. |
| `layout`, `text_size`, `logo_size`, offsets, rotation | | Layout: goat above name, name above goat, or your own. |

For each colour, set `part`, render with F6, and export an STL. In Bambu Studio, select the STLs together, choose
**Load as single object with multiple parts** and give each part its filament.

**Printing:** 0.2 mm layers, PETG or PLA, **face down** (`orientation`): the design goes on the bed, so it comes out
smooth, and the sticker pocket ends up on top with nothing to bridge. With an AMS, load the parts and give each its
filament. With one nozzle and no AMS, set `print_style = "swap"`: the top 0.4 mm then holds only the goat, the name
and a 2 mm rim the glass stands on, so you change filament once at 0.4 mm. Goat, name and rim share that colour.
The default design files are in the project's print folder: `glass_pad_GOAT_base.stl`, `_logo.stl`, `_text.stl`
(face down), and `glass_pad_GOAT.3mf` with all three as one object. Default colours: tower green `#1A3826`, goat
cream `#F4EEDC`, name white. With two filaments, goat and name can both be white.

**The tag:** stick a 25 mm round NTAG213/215 sticker into the pocket underneath. Any NFC sticker works, since only
its ID is read. A phone with NFC can check it reads before it goes in.

## Naming pads

1. Put the new pad on any plate.
2. Open `http://<tower>/stats.htm`. Under **Pads** it shows up as "New pad" with the last 4 characters of its ID.
3. Type the name, pick a colour and press **Save**. (Unlock WLED's settings PIN first if you've set one.)

A pad that pours before it's named is added as "Pad XXXX" and keeps its counts once you name it. **Forget**
removes a pad and its counts. **Clear all stats** at the bottom clears everyone's counts but keeps the names.

## Firmware

The `glass_pads` usermod in [`firmware/usermods/glass_pads`](../firmware/usermods/glass_pads) reads the three
readers, keeps the people in `/pads.json`, flashes the halo, and serves `GET/POST /api/pads`. `tap_pour` tells it
when a pour starts and when it's counted, and stores the name with each recent pour. Each builds without the other.
Add it to the build in [ESP32 setup](10-esp32-setup.md#1-get-the-firmware) (`custom_usermods = tap_pour beer_level
glass_pads audioreactive_v1`). It pulls in the MFRC522 library by itself.

| Call | What it does |
|---|---|
| `GET /api/pads` | `plates` (index 1-3: the pad on each plate, or null), `readers` (which readers answered at boot), and `people`, with each person's `uid`, `name`, `color`, `pours`, `ml`, and `nightPours`/`nightMl` for `night`. |
| `POST /api/pads` `action=save&uid=..&name=..&color=%23rrggbb` | Names a pad or changes its colour. |
| `POST /api/pads` `action=forget&uid=..` | Removes a pad. |
| `POST /api/pads` `action=reset` | Clears everyone's counts. |

### Settings (Config → Usermods → GlassPads)

| Setting | Default | What it does |
|---|---|---|
| `sckPin`, `misoPin`, `mosiPin` | 12, 13, 11 | Shared SPI bus. These are the microSD slot's pins: the readers share the bus with it. Reboot after changing. |
| `csPins` | 9, 10, 14 | Chip select of the readers under plates 1, 2 and 3, in the same order as the glass position switches. |
| `pollMs` | 60 | One reader is read per poll, so each one every 180 ms. |
| `holdMs` | 800 | A pad still counts as there this long after its last read. |
| `greet`, `greetMs` | on, 1500 | Flash the halo in the pad's colour when it goes down. |
| `maxGain` | off | Turn the reader gain up, if a pad reads badly. |

The WLED **Info** page shows "Glass pads" live: what's on each plate, or "no reader" when one didn't answer at boot.

## Wiring

Each reader has 8 pads. Wire 6 of them and bridge one:

| Reader pad | To |
|---|---|
| 3.3V | ESP32 3V3 |
| GND | GND |
| SCK, MOSI, MISO | GPIO12, GPIO11, GPIO13, shared by all three readers |
| SDA (that's the chip select) | GPIO9, GPIO10 or GPIO14, one per reader |
| RST | Bridge to 3.3V on the board itself |
| IRQ | Not used |

Use thin, flexible wire (28 AWG silicone or a ribbon, not the 22 AWG kit wire) and a 6-pin JST SH plug pair just inside the column next to each hole, so the
plates and column can come off. The lead from the 300° plate squeezes through a 5.7 mm gap between two load cells,
so keep that one thin and flat. Leave the leads slack where they cross from the foot to the post, because the
column floats on the load cells and nothing may pull on it. Each reader draws about 30 mA from 3V3.

The microSD slot shares the bus. Its CS (GPIO46) has to stay high, which it does with no card in or with the
board's pull-up. WLED doesn't use the card.

![Reader pocket and lead groove under the plate](img/rfid-pads/underside.png)

## Parts and cuts

| Where | What | Parameters |
|---|---|---|
| `glass_plate` | Pad pocket under the glass recess, finger notch on the outer side, reader pocket and 7 × 2.5 lead groove in the underside, Ø6 lead hole through the tongue. | `GLASS_PAD`, `GLASS_PAD_T`, `GLASS_PAD_NOTCH_*`, `RFID_*` |
| `foot_body` | Ø6 lead hole above each plate tongue, up into the column. | `RFID_HOLE_R`, `RFID_HOLE_D` |
| `beer_tower_pad.scad` | The pad, one STL per colour. | Customizer |

Parts are in the [buy list](aliexpress-parts.md#glass-pads).

## Not tried yet

The firmware hasn't run on hardware. The RC522 mini's size and the height of its parts (`RFID_BOARD_*`,
`RFID_POCKET_DEPTH`) come from a listing, so measure your board before printing the plates. Check that three
readers on 20-30 cm leads read reliably. If not, lower the SPI clock (`-D MFRC522_SPICLOCK=1000000` in
`build_flags`) or turn on `maxGain`.
