# 13. Beer level

The base weighs the tower, so it knows how much beer is left. After each pour the halo shows a fuel gauge for a
few seconds, a red blink warns when it's nearly empty, and the pour stats page can show the
level and measure each pour as the weight that left the tower.

## How it works

![Load cells on the foot, and a section along one](img/assembly/scale.png)

The column doesn't sit on the foot any more. It stands on three small bar load cells inside it, 0.5 mm clear of the
foot (`SCALE_GAP`). Everything above the cells is weighed: column, halo, bearing, cup, tower and beer. Tare it once
with the tower empty, and whatever weight comes on top after that is beer.

Why there, and not in the cup or under the whole base:

- **The glasses don't count.** They stand on the glass plates, which are bolted to the foot, under the cells. Under
  the whole base, the beer would just move from the tower into the glass and the weight wouldn't change.
- **The detent magnets don't count.** Each pair pulls between the halo and the cup, which are both on top of the
  cells, so the pull cancels out. Load cells under the bearing would read the magnets, about 1 kg that changes as
  the cup turns.
- **No wires cross the bearing.** The cells and the HX711 sit on the foot next to the ESP32. In the cup they would
  need two more slip ring circuits, and the cup would have to grow taller.
- **Nothing changes on the outside.** The cells fit under the column's waist, and the column looks the same.

The cells are TAL220B-type straight bars (55 × 12.7 × 12.7 mm, 5 kg each), laid as chords of the column bore, 42 mm
from the axis (`LOAD_CELL_*`). Each one is screwed down to a small pedestal on the foot at one end. An M5×12
button screw is screwed into its other end, dome up, and the column rests on the three domes in 120° cone seats in
pads on its wall, so it centres itself. Three points can't rock. The cells sit at 105°, 255° and 337.5°, clear of
the battery holder, the switch and the charger, and spread round the axis so the column can't tip off them.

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

- 3× TAL220B-type 5 kg straight bar load cell, 55 × 12.7 × 12.7 mm, 2 M5 threads in each end
- HX711 load cell amplifier board
- 6× M5×12 button head for the fixed ends, 3× M5×12 button head for the domes (the same screws as the rest of the
  base)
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

## Firmware

The `beer_level` WLED usermod in [`firmware/usermods/beer_level`](../firmware/usermods/beer_level). Build it in
next to `tap_pour` (see [ESP32 setup](10-esp32-setup.md#1-build-the-firmware)).

- It reads the HX711 ten times a second and only uses a settled reading: the spread over the last second has to be
  under `stableGrams`. Pulling the lever, turning the tower or a hand on it shows up as movement and is skipped.
- **Fuel gauge:** when the level has dropped by more than `gaugeMinMl` and settled, the halo shows how full the tower
  is for `gaugeMs`: it lights round from LED 0, one LED per 1/26, green when full, turning red as it empties. It
  draws on WLED segment 0, which is the halo; the uplight and logos keep their effect.
- **Low beer:** under `lowPercent`, the first halo LED gives a short red blink every 3 seconds.
- **Info page:** "Beer left" in ml and %, and the raw scale reading.
- **JSON:** `GET /api/level` returns
  `{"ml": 2140, "pct": 61, "capacityMl": 3500, "raw": 512345, "grams": 2161.4, "stable": true, "tared": true, "low": false}`.
  `ml` and `pct` are `null` until it's tared and while the reading settles. The pour stats page shows it.
- `tap_pour` calls `beerLevelMl()` from this usermod, when it's built in, to measure each pour as the weight drop
  instead of the time the tap was open.

### Setup

Under **Config → Usermods → BeerLevel**, with the base assembled:

1. Seat the tower **empty**, with the top cover on if you use it. Wait until the Info page shows "settled". Tick
   `tare` and save.
2. Pour a known amount of water into the tower, for example 1000 g (1 litre) weighed on a kitchen scale. Wait until it
   settles, enter `1000` as `calGrams` and save. That sets `rawPerGram`.
3. Empty it again. Set `capacityMl` to what the tower holds when full (3500 for this tower; filled to the top it
   takes about 4800).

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
| `capacityMl` | 3500 | A full tower, for the percentage. |
| `lowPercent` | 15 | Below this the low-beer blink starts. |
| `stableGrams` | 8 | How much the reading may wobble over one second and still count as settled. |
| `gauge` / `gaugeMs` / `gaugeMinMl` | on / 4000 / 30 | The fuel gauge after a pour: on or off, how long, and the smallest pour that shows it. |
| `lowBlink` | on | The low-beer blink. |

## How accurate

Reading noise is about a gram, so a pour reads to within about 10 ml. The zero drifts with temperature and time by
some tens of grams, which doesn't matter for the level. Foam weighs almost nothing, so the level is the liquid
beer. Tare now and then if the empty tower doesn't read 0.

## Still to check

- The TAL220B's thread positions (`LOAD_CELL_HOLES`, 5 and 15 mm from each end assumed) and length. Measure the real
  cells before printing the foot and column.
- The real mass of the empty tower: if the whole weighed part ever goes above about 12 kg, use 10 kg cells.
