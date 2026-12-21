# 14. Pour stats

The tower counts every pour, works out roughly how much went into the glass, and keeps it per glass position and
per night. Open `http://<tower address>/stats.htm` on a phone to see tonight's score for each of the three glasses,
the last pours, every night so far and, once the [beer level sensor](#beer-level) is in, how much beer is left.

<img src="img/stats-page.png" alt="Stats page on a phone (made-up numbers)" width="300">

![Glass position switches](img/assembly/positions.png)

## How it knows the glass

- The cup has one extra magnet in its underside (`POS_MARKER_DEG`), 12° round from one of the detent magnets. It
  can't go further: the logo light boxes take the underside from 20° either side of each detent magnet.
- The halo ring has three **A3144 hall switches** in pockets in its underside, one under each place that marker
  magnet stops (the macro prints the angles: 48°, 168° and 288°, each 12° short of its glass plate). Only the switch
  under the tap's position sees the magnet, so the ESP32 reads 1, 2 or 3, and "between" while the tower is turning.
- The switches sit on the column side, which doesn't turn, so their wires go straight down the inside of the column
  to the ESP32. Only the tap sensor has to cross the slip ring.
- The switch only reacts to the **south** pole, so the marker goes in south face down. That's also the face the halo
  magnets show upward, so where it passes over one, 12° into a turn, it pushes a little instead of adding a false
  click. The cup's three detent magnets face north down, so they pass over the switches without setting them off.
- Each switch is 14 mm from a halo magnet. Seen from the switch, that magnet's field points the wrong way to trigger
  it, but check during the dry fit that "Glass position" says "between" halfway through a turn.
- The magnet is 1.4 mm above the switch face (0.8 mm of halo plastic and the 0.6 mm gap, `POS_SKIN`,
  `HALO_CLEARANCE`), well inside the A3144's range.

A3144s need 4.5 V or more, so they run on the 5 V rail. Their output is open collector (it only pulls down), and the
ESP32's own pull-ups hold the pins at 3.3 V, so nothing above 3.3 V reaches a pin. Buy the bare 3-leg parts, not
the KY-003 modules: those have a pull-up to the 5 V supply on the board.

### If it always says "between"

Open **Sensors: check and calibrate** on the stats page and turn the cup slowly one whole round. It lists each switch as
"on", "works" (seen since switching on) or "not seen yet":

- **None is ever seen:** they share a cause. Check 5 V and GND to the switches, then the cup's marker magnet: it has to
  be there, south face down. Hold a loose magnet's south face to a switch to tell which of the two it is.
- **One or two are missing:** that switch's signal wire, or it sits the wrong way up.
- **Two at once:** their signal wires touch each other or GND. This also counts as "between".

Until it works, a pour with the position unknown goes to the person on the plate if only one plate is taken.

## How it measures a pour

- A pour starts when the tap opens and ends when it has been closed for `closeDelay` (1.5 s), the same as the light.
  It's put on the position the tap was at when it opened.
- **Volume from the tap:** `flowRate` (ml per second with the tap fully open, 30 to start with) × how far it's open
  × how long. The opening is the tap sensor's 0-100 % before the light's curve, so it saturates at about a third open, the
  same as the [calibration](10-esp32-setup.md#5-calibrate-the-tap-sensor).
- **Volume from the weight:** with the [beer level sensor](#beer-level) built in, the pour is the drop in beer
  weight instead, read `weighDelay` (4 s) after the tap closes so the scale has settled. Each weighed pour also
  nudges `flowRate` 20 % of the way towards what it measured, so the timer estimate stays honest for the moments the
  weight isn't readable. A drop that makes no sense (negative, or way over the estimate, say someone lifted the tower)
  is ignored and the estimate is used. If the weight didn't change (under 10 ml), no beer came out, so playing with the
  lever for the engine sound isn't counted. A scale that is still wobbling gets up to 8 s more to settle.
- Pours under `minPourMl` (15 ml) aren't counted, so bumping the lever does nothing.
- The flow slows as the tower empties, since less beer is pushing. The timer estimate can't see that, so expect it
  to read a little high on the last litre unless the weight sensor is in.

### Calibrating the flow

1. Pour one glass the normal way, fully open, into a measuring jug or a glass you know the size of.
2. On the stats page, type what you measured under **Calibrate** and press **Correct**. Or enter it as `calMl` under
   **Config → Usermods → TapPour** and save.
3. That scales `flowRate` by measured ÷ estimated and fixes the last pour's number. Do it two or three times with
   different pours and it settles.

## Nights

A night runs from `nightStart` (12:00) to 12:00 the next day, so a party that goes past midnight stays one night. It
needs the right time: turn on **Config → Time & Macros → Get time from NTP server** and set your time zone. Without
it, pours still count, but under "unknown" instead of a date. The last 60 nights and 30 pours are kept.

## Where it's stored

`/pours.json` in the ESP32's flash, written after each pour (a few hundred bytes, so the flash won't wear out). It
survives power-off and firmware updates over Wi-Fi. To keep a copy, download it from `http://<tower>/edit`.

## Web page and API

The page is a single file, [`firmware/web/stats.htm`](../firmware/web/stats.htm). Upload it at
`http://<tower>/edit` like the sounds, then open `http://<tower>/stats.htm`. It refreshes every 2 seconds and shows,
top to bottom:

- **The tower in 3D, live**: the real CAD parts (`firmware/web/tower.glb`, upload it next to `stats.htm`) with the
  halo and logos glowing in their live LED colours, the uplight lighting the beer, the beer in the tower at its
  measured level (3.3 l = full), the cup turning to the tap position, the beer stream while it pours and a glass on
  each plate that has a pad, ringed in the person's colour. Drag to look around. It loads three.js from
  `three3d.js.gz` on the tower (upload it next to `stats.htm`; works on the hotspot with no internet), else from
  cdn.jsdelivr.net; without either, or without `tower.glb`, the flat drawing below is shown instead.
  The goat on the top cap comes from `goat.glb` (your own downloaded figure, not in the repo, see
  `tools/live-view/README.md`); without it the statue shows without the goat. The mouse wheel scrolls the page;
  hold Ctrl (or pinch) to zoom the tower.
  `tower.glb` is made from the FreeCAD macros by `tools/live-view` (`export_live.py`, then `make_glb.py`); run
  them again after changing the parts.
- **The flat drawing (fallback), seen from above**: the halo, uplight and logo LEDs in the colours they glow right now (from
  WLED's live feed on its websocket, up to 25 times a second; WLED serves that to one page at a time, so other phones
  read `/json/live` 3 times a second, which needs `WLED_ENABLE_JSONLIVE` in the build; split by the segments named Halo, Uplight and Logos from `/json/state`), the cup
  turned so the tap points at the glass position it is at, a gold spout while it pours, and each plate ringed in the
  colour of the pad on it with the person's name. `HALO_START_DEG` and `PLATE_DEG` at the top of the drawing code set
  where halo LED 0 and the three plates are drawn; check them against the real tower once it is wired.
- **Battery %** in the header and a **mood bar** under the tower: how loud the room is, averaged over a minute
  (bar) with a tick for right now (`/api/status`, `tower_status` usermod; battery needs a divider, see docs/10).
- **Drinking games**: pick, make and edit games ([drinking games](19-drinking-games.md)).
- **Where are you?** at the top: your name (remembered on the phone) and a button per glass spot to say where you
  stand, so pours are booked to you without the NFC pads ([details](17-glass-pads.md)).
- A **New pad on ...** banner (only with the NFC readers fitted) when an unknown pad is put down, with a button that opens the naming form.
- **Beer left** as a filling glass (from `/api/level`, hidden without the scale), and **tonight's litres** with a
  card per glass position. While the tap is open a gold bar shows the live pour and how far the lever is open.
- **Who's drinking tonight**: a league table of the pads (from `/api/pads`) in their own colours, ranked by tonight's
  litres, or the all-time table before anyone has poured tonight.
- **Nights**: a bar chart of litres per night (last 21; hover or tap a bar for the split), with the full table
  folded under it, and the **last pours** with who poured them ("Guest" without a pad).
- Folded at the bottom: naming pads and picking their colours, **Calibrate** and **Reset**.

Open it with `?demo` (`stats.htm?demo`, also works straight from the repo on a laptop) to see it with sample data;
nothing is sent to the tower in demo mode.

| Call | What it does |
|---|---|
| `GET /api/pours` | Everything as JSON: the tap's position `pos` (0 = between, 1-3), `names`, `pouring`, `open` (%), `pourMl` so far, `flowRate`, `tonight`, `total`, `nights` and `recent`. Arrays of 4 are indexed by position, with 0 for "between". |
| `POST /api/pours` `action=calibrate&ml=330` | Calibrates on the last pour, as above. |
| `POST /api/pours` `action=reset` | Clears every count. |
| `GET /api/tap` | Small, for the live lever (the page polls it 4 times a second): `open`, `level`, `raw`, `rest`, `full`, `map`, `pouring`, `pos`, `pourMl`, `vol`, and the position switches as bits (1, 2, 4): `switches` on now (-1 = none set up), `switchesSeen` since boot. |
| `POST /api/pours` `action=lever&map=r0,r25,r50,r75,r100` | Saves the lever map (empty clears it). The page's Sensors panel does it. |
| `POST /api/pours` `action=play&file=/sip.wav` | Plays a sound now to test the speaker (no file: a beep). No PIN. The stats page has it under Drinking games → Test the speaker. |
| `GET /api/level` | From the beer level usermod, if built in. The page shows it when it answers. |

The POST calls answer `{"ok":true}` and the tower applies them on its next loop. They are refused while WLED's
settings PIN is locked.

The page is built from a list of sections, each with the URL it reads and the function that draws it (`SECTIONS` at
the bottom of the file), so the planned page for sounds and lights can be added as more sections in the same file,
or as its own page next to it.

## Beer level

The [beer level](13-beer-level.md) scale (load cells under the column, `beer_level` usermod) serves `GET /api/level`,
which the page shows at the top, and a `beerLevelMl()` function that `tap_pour` uses automatically for weighed
pours when both usermods are built in. Nothing to set up here.

## Settings (Config → Usermods → TapPour)

| Setting | Default | What it does |
|---|---|---|
| `stats` | on | Count pours. |
| `posPins` | 1, 2, 8 | GPIOs of the switches for positions 1, 2 and 3. −1 turns one off. |
| `posNames` | 1,2,3 | What the page calls the three glasses, comma separated, for example `Ola,Kari,Guest`. |
| `flowRate` | 30 | ml per second fully open. Set by calibrating. |
| `calMl` | 0 | Type the measured ml of the last pour and save to calibrate. Goes back to 0. |
| `minPourMl` | 15 | Smaller pours aren't counted. |
| `nightStart` | 12 | Hour a new night starts. |
| `weighDelay` | 4000 | ms after a pour before the weight is read. Only used with the beer level sensor. |

Which switch is position 1 depends on how the tower sits; the WLED **Info** page shows "Glass position" live, so turn
the tower to each glass and name them to match.

## Parts and cuts

| Where | What | Parameters |
|---|---|---|
| `halo_ring` | Three pockets in the underside, 4.4 mm wide, running from 64 mm out to under the magnet path and up to 0.8 mm below the top. The switch lies flat at the top of its pocket, marked face up, legs bent down toward the axis. | `POS_*`, `HALL_*` |
| `column_body` | Under each pocket, a 4.4 mm wide, 2 mm deep groove in the column top running in to a Ø5 hole through the top plate, 57.5 mm out (under the plate the bore is only about 60 mm out). The switch passes through the hole edgeways and parks flat in the groove until the halo goes on. | `POS_GROOVE_DEPTH`, `POS_HOLE_*` |
| `cup_body` | A fourth magnet pocket in the underside, 12° from the first detent magnet, clear of the logo light boxes. | `POS_MARKER_DEG` |

Wiring is in [assembly](08-assembly.md#3-wiring) and parts in the [buy list](aliexpress-parts.md#pour-stats).

To count pours per person as well, add the [glass pads](17-glass-pads.md): an RFID reader under each plate reads
the pad under the glass, and the page gets a "People tonight" table and a list of pads to name.

Not built or tried yet: the firmware hasn't been compiled (building WLED was blocked in the session that wrote it),
and the switch distance and the Lolin S3 Pro's GPIO8 on its header should be checked on the real parts.
