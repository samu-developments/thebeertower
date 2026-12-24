# 13. Beer level

The base weighs the tower, so it knows how much beer is left. After each pour the halo shows a fuel gauge for a
few seconds, a red blink warns when it's nearly empty, and the pour stats page can show the
level and measure each pour as the weight that left the tower.

## How it works

![Load cells on the foot, and a section along one (old 55 mm layout, not redrawn yet)](img/assembly/scale.png)

The column doesn't sit on the foot any more. It stands on a printed load ring, which rests on three bar load cells
sunk into the foot, and it floats 0.5 mm clear of the foot (`SCALE_GAP`). Everything above the cells is weighed: column, halo, bearing, cup, tower and beer. Tare it once
with the tower empty, and whatever weight comes on top after that is beer.

Why there, and not in the cup or under the whole base:

- **The glasses don't count.** They stand on the glass plates, which are bolted to the foot, under the cells. Under
  the whole base, the beer would just move from the tower into the glass and the weight wouldn't change.
- **The detent magnets don't count.** Each pair pulls between the halo and the cup, which are both on top of the
  cells, so the pull cancels out. Load cells under the bearing would read the magnets, about 1 kg that changes as
  the cup turns.
- **No wires cross the bearing.** The cells and the HX711 sit on the foot next to the ESP32. In the cup they would
  need two more slip ring circuits, and the cup would have to grow taller.
- **Nothing changes on the outside.** The cells lie in the foot under the column, and the column looks the same.

![80 mm cells in the foot and the load ring](img/scale_80mm_cells.png)

The cells are TAL220-type straight bars, 80 × 12.7 × 12.7 mm and 5 kg each, measured on the bought ones on 2026-12-09.
Each has 2 M5 threads in one end and 2 M4 threads in the other, 5 and 20 mm from the end (`LOAD_CELL_*`). They're
too long to stand inside the column, as the first 55 mm design did. Instead they lie in trenches in the foot, with
their tops at 22.2 mm, just under the seat floor (22.5) and the column rim (23.0). They're laid as chords 42 mm from
the axis, centred over the three lobe gaps (60°, 180° and 300°), clear of the column bolts and the reader lead holes.

- **Clearance:** 1.6 mm all round each cell (`TRENCH_CLEARANCE`, was 0.6, which printed tight enough that the cells
  touched the walls). The free half must not touch the trench anywhere.
- **Glue and lead:** each trench has 1 mm extra on the sides and ends (`CELL_GLUE`) for the glue on the cells' sides
  and their thin lead, which runs along the inner side (toward the post) to the M5 end and up a slot there to the
  seat floor.
- **Fixed end (M5):** it sits on a 2 mm pedestal on the trench floor and is screwed down with 2× M5×12 from under
  the foot.
- **Free end (M4):** it points counter-clockwise. The load ring sits on it, located by 2 printed pegs in the M4
  threads. Nothing is screwed there, because the ring only pushes down.
- **Load ring** (`load_ring`, printed): a flat ring inside the column, r 47 to 53 mm and 29.5 to 37.2 mm high, so it
  passes over the plugs and wires on the seat floor. It has a block down onto each free end, and a boss under each
  of the column's pads. An M5×12 button head screwed into each boss is the dome, and it self-taps into the 4.2 mm
  hole. The domes sit exactly where the printed column's cone seats already are (47.65 mm out, at 76.8°, 226.8° and
  309.3°, tops at 39.95 mm), so the **column is unchanged**.

The ring and the column are both weighed, so they may touch each other. Nothing else may: the ring clears the
battery holder by 1.5 mm, the switch by 1 mm and the trench walls by 2.2 mm.

The trenches take about 43 cm³ out of the ballast pockets, which now hold about 170 cm³ instead of 214 cm³, roughly
0.3 kg less lead.

The three cells are wired in parallel to one HX711 amplifier on the LED post, which the ESP32 reads.

Everything above the cells is about 7.5 kg with a full tower, 2.5 kg a cell, so the 15 kg the three are rated for
leaves room for pulling the lever. If someone pushes the tower hard, the column tips by its 0.5 mm gap and lands on
the foot's seat before the cells are overloaded.

### The column bolts become lift stops

The three M5 bolts from the foot into the column are still there, but they no longer clamp. Each is turned in until
its head just touches, then backed out one turn, so the column floats on the cells with about 0.3 mm of play. They
only catch the column if the base is tipped or lifted by the column, so it can't come off the foot.

### What touches the weighed part

Anything that links the column, cup or tower to the foot takes some of the weight and spoils the reading:

- **Wires** from the column wall (charger, switch, speaker, microphone) to the post: leave them slack, so none pulls
  tight between the column and the post.
- **The slip ring key** hangs 1 mm above the bottom of its slots on the post cap, so it only stops the rotor
  turning and carries no weight. Check that it doesn't sit on the slot bottoms.
- **The column must not touch the seat.** It has 1 mm all round (`SCALE_SEAT_CLEARANCE`) and 0.5 mm underneath.

## Parts

- 3× TAL220-type 5 kg straight bar load cell, 80 × 12.7 × 12.7 mm, 2 M5 threads in one end and 2 M4 in the other
  (bought; a fourth is spare)
- The printed load ring (`load_ring.3mf`)
- HX711 load cell amplifier board
- 6× M5×12 button head for the fixed ends, and 3× M5×12 button head screwed into the load ring as the domes (the same
  screws as the rest of the base)
- 4-core thin wire, about 30 cm, from the HX711 to the ESP32

See [AliExpress parts](aliexpress-parts.md#beer-level).

## Wiring

| From | To |
|---|---|
| All three cells' red wires | HX711 E+ |
| All three cells' black wires | HX711 E− |
| All three cells' white wires | HX711 A− |
| All three cells' green wires | HX711 A+ |
| HX711 VCC (and VDD if it has one), GND | ESP32 3V3, GND |
| HX711 DT (DOUT), SCK | ESP32 GPIO39, GPIO40 |

Twist each colour together, solder and heat-shrink. Colours can differ between makers; if the reading goes down
when you press on the column, swap A+ and A−. Run the HX711 from 3V3, not 5 V, because its data pin then talks at the
ESP32's 3.3 V.

## Low, refill and full

The whole tower (halo, uplight and logos) shows these. They are drawn over the running light program without changing it,
so the program is back as soon as they end. They only show while WLED is switched on, and pause while the lever is open.

- **Flashing red:** less than `warnPercent` (5 %, 165 ml) is left. It flashes until the tower is refilled, and `lowSound`
  (`/low.wav`, a low beep without it) plays once. It starts when the pour that emptied it has been weighed, about 5 seconds
  after the tap closes. Without a refill it stops at 2 % above the mark. `lowBlink` off turns the flashing off.
- **Pulsing yellow:** beer is going in. It starts when `refillStartMl` (150 ml) more has been there for 3 seconds, also when
  the container is lifted off and put back full. A short beep plays every 5 %, higher in pitch the fuller it gets
  (300 Hz empty up to 1200 Hz full). The stats page shows "Refilling… x %".
- **Solid green for `fullMs` (3 s):** the tower is full (`fullPercent`, 97 %), or nothing more has gone in for 8 seconds.
  When full, `fullSound` (`/full.wav`, a ding without it) plays too, and again only after the level has been under
  `fullPercent` - 5 %. If it's still under `warnPercent`, or the weight went away again, there's no green.
- Filters, so pouring or leaning doesn't look like a refill: the level used is the median of the last second (one
  bump doesn't move it); nothing counts while the tap is open, while a pour is being weighed or for 3 s after; the
  rise must hold for 3 s and never fall back more than 20 ml; under 500 ml that lands at once and then stands still is
  ignored unless the tower was flashing red; a reading above 115 % of a full tower is
  taken as someone leaning on it; pulling the lever stops the refill display. Full must hold for 1.5 s, so a
  slosh doesn't ding. The low warning also waits until the tap is closed.
- Sounds go through the `tap_pour` speaker ([sound](11-sound.md)). The starter WAVs are in `firmware/sounds`.

## Firmware

The `beer_level` WLED usermod in [`firmware/usermods/beer_level`](../firmware/usermods/beer_level). Build it in
next to `tap_pour` (see [ESP32 setup](10-esp32-setup.md#1-get-the-firmware)).

- It reads the HX711 ten times a second and only uses a settled reading: the spread over the last second has to be
  under `stableGrams`. Pulling the lever, turning the tower or a hand on it shows up as movement and is skipped.
- **Fuel gauge:** when the level has dropped by more than `gaugeMinMl` and settled, the halo shows how full the tower
  is for `gaugeMs`: it lights round from LED 0, one LED per step of the halo's length, green when full, turning red as it empties. It
  draws on WLED segment 0, which is the halo; the uplight and logos keep their effect.
- **Low beer and refill:** red, yellow and green on the whole tower, see above.
- **Info page:** "Beer left" in ml and %, and the raw scale reading.
- **JSON:** `GET /api/level` returns
  `{"ml": 2140, "pct": 61, "capacityMl": 3300, "raw": 512345, "grams": 2161.4, "stable": true, "tared": true, "low": false}`.
  `ml` and `pct` are `null` until it's tared and while the reading settles. The pour stats page shows it.
- `tap_pour` calls `beerLevelMl()` from this usermod, when it's built in, to measure each pour as the weight drop
  instead of the time the tap was open.

### Setup

Easiest from the stats page, under **Sensors: check and calibrate**: with the tower assembled and empty press **Empty
now**, then pour in a weighed amount of water, type the grams and press **This much water now**. Each waits for a
steady reading by itself and says when it's done. It needs WLED's settings PIN unlocked, if you've set one.

Or under **Config → Usermods → BeerLevel**, with the base assembled:

1. Seat the tower **empty**, with the top cover on if you use it. Wait until the Info page shows "settled". Tick
   `tare` and save.
2. Pour a known amount of water into the tower, for example 1000 g (1 litre) weighed on a kitchen scale. Wait until it
   settles, enter `1000` as `calGrams` and save. That sets `rawPerGram`, and its sign: cells wired the other way round work too.
3. Empty it again. Set `capacityMl` to what the tower holds when full (3300: the tower holds 3.3 l).

Both `tare` and `calGrams` clear themselves after saving. Tare again if you change anything on the weighed part,
like fitting the top cover.

| Setting | Default | What it does |
|---|---|---|
| `doutPin` / `sckPin` | 39 / 40 | HX711 DT and SCK. |
| `tare` | off | Tick and save with the tower empty to set the zero. |
| `calGrams` | 0 | Grams of water in the tower; save to set `rawPerGram`. |
| `tareRaw` | 0 | The zero reading. 0 means not tared. |
| `rawPerGram` | 143 | Set by `calGrams`. 143 is a rough figure for three 5 kg cells at 3.3 V. |
| `density` | 1.01 | g per ml. Beer is about 1.01; water 1.00. |
| `capacityMl` | 3300 | A full tower, for the percentage. |
| `warnPercent` | 5 | Below this the tower flashes red. Replaces `lowPercent` (15); a saved `lowPercent` is ignored. |
| `stableGrams` | 8 | How much the reading may wobble over one second and still count as settled. |
| `gauge` / `gaugeMs` / `gaugeMinMl` | on / 4000 / 30 | The fuel gauge after a pour: on or off, how long, and the smallest pour that shows it. |
| `lowBlink` | on | The red flashing. |

## How accurate

Reading noise is about a gram, so a pour reads to within about 10 ml. The zero drifts with temperature and time by
some tens of grams, which doesn't matter for the level. Foam weighs almost nothing, so the level is the liquid
beer. Tare now and then if the empty tower doesn't read 0.

## Still to check

- The ring's pegs (Ø3.4) should drop loosely into the M4 threads. If they bind, sand them; they only locate the ring.
- The real mass of the empty tower: if the whole weighed part ever goes above about 12 kg, use 10 kg cells.

## Trend filter (2026-12-21)

The level follows a straight line fitted to the last 2 seconds of readings (each the median of 3, so a single spike
is gone), and the stats page fetches it twice a second:

- **Steady change shows at once.** While the readings sit on the line (scatter under `jitterGrams`, 3 g), the level
  follows it, so a pour draining 30 ml/s shows as a smooth fall.
- **Jitter doesn't.** A level that isn't trending (under 2 g/s) only moves by `deadbandMl` (3 ml) or more.
- **Jumps are skipped.** A knock, a hand on the tower or the lever's push throws the readings off the line. Those
  moments don't move the level; when the readings are back on a line, the time in between is bridged at the
  line's rate (the beer kept draining meanwhile). While the lever is open, its push on the tower is worked out and
  taken off, so holding it down never looks like more beer. With the lever closed, the level goes back to the real
  weight as soon as the readings are on a line.
- **A noisy scale still works.** If the readings never get under `jitterGrams` for 3 s with the lever closed, the
  2-second average is used instead, so the level gets slower rather than missing.
- **Unknown is not empty.** Until there is a trustworthy reading the level is unknown (`null`), so there's no false low-beer alarm
  when the tower is switched on. No samples for 3 s (`"fault": "no signal"`) or a reading stuck at its limit
  (`"out of range"`) does the same, and the page says which wires to check.

`/api/level` adds `trend` (ml/s, negative while draining) and `scatter` (g). If the level freezes while pouring,
raise `jitterGrams` (to 5-6); if it wanders by itself, lower it or raise `deadbandMl`.

`POST /api/level` with `action=tare` or `action=calibrate&grams=1000` does the setup (PIN), and `setup` in the JSON says
how it went. `firmware/test` runs this filter on a PC against a simulated scale.
