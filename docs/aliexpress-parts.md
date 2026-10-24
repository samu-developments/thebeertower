# AliExpress parts

Suggested AliExpress listings for everything on the [buy list](08-assembly.md) that is not printed.
Researched on **2026-10-24**.

**Read this first.** AliExpress blocks automated access, so prices, star ratings and order counts could not be read
off the listings. The prices below are the usual going rate for that kind of part, not a quote. Before you order,
open the link and check:

- **Rating 4.7★ or higher**, with **1000+ sold** for cheap electronics (fewer is fine for the bearing and cork).
- The **store** is 2+ years old with 95%+ positive feedback.
- The **variant** you pick in the dropdown is the size in the "Pick" column. Many listings share one page across
  sizes, and the headline price is the smallest one.
- If a link is dead, use the search link in the same row and apply the same rules.

Prices are in USD for one pack, before shipping.

## Mechanical

| Part | Need | Pick | Option | Typical price | Fit with the macro |
|---|---|---|---|---|---|
| Turntable bearing | 1 | Round, aluminium, Ø≈100 mm, 8 mm thick | [Round aluminium lazy susan, multi-size](https://www.aliexpress.com/item/1005006266625072.html) · [4-type heavy duty](https://www.aliexpress.us/item/3256807198026430.html) · [search "lazy susan bearing round aluminum 4 inch"](https://www.aliexpress.com/w/wholesale-aluminum-lazy-susan-bearings.html) | $3-8 | **The critical part.** It must be ≤ Ø~122 mm OD to clear the halo (`HALO_RI` 63) and have a bore ≥ Ø~46 mm so the cup window stays open. The first listing's smallest size is 5" (≈125 mm), which is **too big** unless `HALO_RI` grows. Look for a 4" / 100 mm round one and measure it before printing: `BEARING_OD/ID/H` and both hole PCDs. Square galvanised ones don't fit (a 4" square is 144 mm across the corners). |
| M3 heat-set inserts | 8 | M3, Ø4.0 mm hole, ≤5.5 mm long | [Brass M3 inserts for 3D printing, 4.6 mm OD](https://www.aliexpress.us/item/3256803999444945.html) · [Voron M3×5×4](https://www.aliexpress.us/item/3256802711669116.html) · [M2-M6 multi-size](https://www.aliexpress.com/item/1005005962679263.html) | $2-4 /100 | The macro uses the CNC Kitchen / Ruthex hole sizes (`INSERT_M3_D` 4.0, depth 5.5). A 4 mm long Voron insert seats with room to spare. |
| M5 heat-set inserts | 9 | M5, Ø6.4 mm hole, ≤10 mm long (e.g. M5×9.5×7) | [M1.4-M8 brass inserts, 100 pcs](https://www.aliexpress.com/item/1005003643703237.html) · [M2-M6 multi-size](https://www.aliexpress.com/item/1005005962679263.html) | $3-5 /50 | `INSERT_M5_D` 6.4 and depth 10 match the common M5×9.5 insert. Check the OD in the listing photo is ~7 mm. |
| Screws and washers | 8× M3×10 socket, 3× M5×25 socket, 6× M5×12 button, 8× M3 washers | 304 stainless | [M3-M5 button head kit, 250 pcs](https://www.aliexpress.us/item/3256807070791128.html) · [M2-M5 socket/button kit, 320-480 pcs](https://www.aliexpress.us/item/3256804900674081.html) · [DIN125 washers, by size](https://www.aliexpress.com/item/32975752411.html) | $8-14 kit, $1-2 washers | Kits rarely have **M5×25**, so add a 10-pack of M5×25 socket head (DIN912). The M5 button heads must be ≤3.5 mm tall to sit flush (`GLASS_PLATE_CBORE_DEPTH`). The washers set the bearing gap: they must be **1.0 mm thick** (`WASHER_T`); standard M3 DIN125 is 0.5 mm, so use two or set `WASHER_T` 0.5. |
| Detent magnets | 6 | 6×3 mm disc, N52 | [N52 6×2 / 6×3 / 6×4 discs](https://www.aliexpress.us/item/3256809490870867.html) · [search "neodymium 6x3"](https://www.aliexpress.com/w/wholesale-neodymium-magnets-6x3.html) | $2-4 /50 | Holes are Ø6.2 × 3 mm (`MAGNET_D/H/FIT`). Pick the 6×3 variant, not 6×2. Buy at least 20: you will lose a few, and you may want to try two per pocket. |
| Ballast | ~1.5 kg | Lead shot or steel shot | [Lead split shot](https://www.aliexpress.com/w/wholesale-lead-split-shot.html) · [lead balls](https://www.aliexpress.com/w/wholesale-lead-balls.html) | $15-30 /kg on AliExpress | **Buy this locally.** AliExpress sells it as small fishing packs, which is costly per kg and heavy to ship. A fishing or hunting shop sells lead shot by the kilo. Steel shot or BBs give only ~1 kg in the ~230 cm³ of pockets. |
| Cork or rubber sheet | 1 sheet, ≥ 300×300 mm | 2 mm, self-adhesive | [Self-adhesive cork roll, 2 mm, 1 m](https://www.aliexpress.us/item/3256812260431138.html) · [20× 6"×6" cork sheets, 2 mm](https://www.aliexpress.com/item/1005007370440172.html) · [silicone rubber sheet 2 mm](https://www.aliexpress.com/w/wholesale-silicone-rubber-sheet-2mm.html) | $4-10 | The foot is 240 mm across, so the 6"×6" squares (152 mm) are too small for one piece. Take the roll, or a 300 mm silicone sheet for more grip. |

## Electronics and lighting

| Part | Need | Pick | Option | Typical price | Fit with the macro |
|---|---|---|---|---|---|
| ESP32-C3 Super Mini | 1 | Plain C3 SuperMini (or the "Plus" with external antenna) | [TENSTAR ESP32-C3 SuperMini](https://www.aliexpress.us/item/3256806413231030.html) · [TENSTAR SuperMini Plus V2.0](https://www.aliexpress.com/item/1005007684522499.html) · [ESP32-C3 SuperMini, store 44](https://www.aliexpress.com/item/1005005319963906.html) | $2-4 | 22.5×18 mm, zip-ties to the post (Ø32). TENSTAR is the best-known seller. The Plus has better WiFi range, which helps inside a PETG column. Some early C3 SuperMini boards have weak WiFi from a badly placed antenna; buy 2, they're cheap. |
| Charge/boost module | 1 | IP5306, USB-C, 5 V 2.1 A | [IP5306 USB-C charging board](https://www.aliexpress.com/item/1005006093042180.html) · [search "IP5306 module"](https://www.aliexpress.com/w/wholesale-ip5306-module.html) | $1-2 | The column slot is 9.5×3.6 mm (`USB_W/H`), which fits a USB-C socket. **The IP5306 turns its output off when the load is under ~50 mA for 32 s.** An ESP32 on WiFi draws ~80 mA, so it should stay on, but if the lights die when dimmed, that's why. Buy a spare; a share of these arrive dead. |
| 18650 cells | 2 | Protected, ~3000-3400 mAh, same batch | [LiitoKala protected NCR18650B](https://www.aliexpress.com/item/32904657107.html) · [LiitoKala Lii-35S protected](https://www.aliexpress.com/item/4001107780879.html) | $4-8 each | **Better bought locally** (e.g. NKON in the EU): many countries can't get cells shipped from AliExpress, and fake capacity is common. LiitoKala is the most trusted AliExpress seller. Protected cells are ~69 mm long, 4 mm longer than bare cells, so check the holder takes them. |
| 18650 holder | 1 | 2-slot, wired **parallel** | [2-slot holder, series/parallel](https://www.aliexpress.us/item/3256811520874662.html) · [search "18650 holder 2 slot parallel"](https://www.aliexpress.com/w/wholesale-18650-battery-holder-2-slot-parallel.html) | $0.5-1.5 | The IP5306 takes one cell (3.7 V), so the two must be parallel. A series holder (7.4 V) will kill it. About 78×42×20 mm. Check it fits beside the post inside the column before buying. |
| Uplight ring | 1 | WS2812B 12-LED ring | [12-bit WS2812 ring](https://www.aliexpress.us/item/2251832486687034.html) · [12-bit ring, 37 mm](https://www.aliexpress.com/item/1005009005326688.html) · [WS2812 ring 8/12/16/64](https://www.aliexpress.us/item/2251832471904028.html) | $1-2 | The buy list says Ø50 mm, but most 12-LED rings are **Ø37 × Ø21.5 mm**. Either fits the Ø54 post cap (`CAP_R` 27) and shines through the Ø46 window (`WINDOW_R`). A Ø37 ring puts the LEDs nearer the middle, which is fine. 1.6 mm PCB plus LEDs is ~3.2 mm, under `LED_RING_H` 3.5. |
| Halo light | ~22 LEDs | See note | **A:** [WS2812B 45-LED ring, Ø102-120 mm](https://www.aliexpress.com/item/1005002287819725.html) (pick 45) · **B:** [S-shape bendable WS2812B strip](https://www.aliexpress.us/item/3256805566661041.html) · **C:** [WS2812B strip 60/m, 5-10 mm](https://www.aliexpress.com/item/4000982748876.html) | A: $3-5, B: $8-12 /m, C: $3-6 /m | **A normal strip can't lie flat in a circle**, since it doesn't bend sideways. **A** is the neatest: the 45-LED ring (Ø120 OD, Ø102 ID) sits on the column top between the bearing (Ø100) and the halo (Ø126), over the wire hole at r57. That makes 57 LEDs in total, so set the count in WLED; the 1.2 A cap still holds. **B** is an S-shaped strip that bends flat (cut ~0.36 m). **C** only works if you stand it on edge against the inside of the halo. |
| Toggle switch | 1 | MTS-102 (SPDT, ON-ON) or MTS-101 (ON-OFF) | [MTS-102 5-pack](https://www.aliexpress.com/i/2255800341090734.html) · [MTS series, single](https://www.aliexpress.us/item/3256804579372875.html) | $1-2 /5 | The MTS series uses a 6 mm thread, which matches the Ø6.2 hole (`SWITCH_D`). The column wall must be ≤~5 mm at the switch, or the nut won't catch. |
| Capacitor | 1 | 1000 µF, 10-16 V | [16 V electrolytic, 10 µF-10000 µF](https://www.aliexpress.us/item/3256803249937258.html) · [assortment kit](https://www.aliexpress.us/item/3256805475169472.html) | $1-2 | Across 5 V and GND at the LED input. 1000 µF 16 V is about Ø10×17 mm. |
| Resistor | 1 | 330 Ω, ¼ W | [search "resistor assortment kit"](https://www.aliexpress.com/w/wholesale-resistor-assortment-kit.html) | $1-3 kit | In the data line, next to the first LED. |
| Wire | ~2 m | 22-24 AWG silicone, 3 colours | [silicone wire, by gauge, 1 m](https://www.aliexpress.us/item/2255800714016653.html) · [22-24-26-28 AWG, 3-5 m](https://www.aliexpress.com/i/3256811762243991.html) · [10-colour kit](https://www.aliexpress.com/item/1005009278163174.html) | $2-5 | 22 AWG for 5 V and GND, 24-26 for data. Three wires fit the Ø5 wire hole (`LED_WIRE_D`) and the Ø12 post cap hole. |

## Rough total

About **$45-80** from AliExpress, plus lead shot and the 18650 cells bought locally (roughly $20-35 together).
Most of the spread comes from the screw kit and the halo light option.

## Before you print

The bearing is the only part that changes the macro. Order it first. When it arrives, measure it and set the
`BEARING_*` and `*_HOLE_PCD` parameters.
