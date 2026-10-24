# AliExpress parts

What to search for on AliExpress for each part on the [buy list](08-assembly.md) that is not printed, with the
spec that fits the macro. Updated **2026-10-24**.

**Why there are no product links or prices yet.** AliExpress blocks automated access from the cloud machine this
was researched on, so no listing could be checked as live, in stock, or well rated. Rather than link products that
may be gone, each row links a live AliExpress search sorted by orders. Verified listings (link, price, rating,
orders) get added once the lookup has run in a normal browser.

**How to pick from a search:** rating 4.7★ or higher, 1000+ sold for cheap electronics (fewer is fine for the
bearing and cork), a store 2+ years old with 95%+ positive feedback, and the right variant in the dropdown (the
headline price is often the smallest size).

## Mechanical

| Part | Need | Spec to buy | Search (sorted by orders) | Fit with the macro |
|---|---|---|---|---|
| Turntable bearing | 1 | Round aluminium lazy susan, Ø≈100 mm (4"), ~8 mm thick | [lazy susan bearing round aluminum](https://www.aliexpress.com/w/wholesale-lazy-susan-bearing-round-aluminum.html?SortType=total_tranpro_desc) | **The critical part.** OD must be ≤ ~122 mm to clear the halo (`HALO_RI` 63), and the bore ≥ ~46 mm so the cup window stays open. 5" bearings (~125 mm) are too big. Square ones don't fit (4" square is 144 mm across the corners). Measure it and set `BEARING_*` and both hole PCDs before printing. |
| M3 heat-set inserts | 8 | M3, for a Ø4.0 mm hole, ≤5.5 mm long (CNC Kitchen / Ruthex size, or Voron M3×5×4) | [M3 heat set insert](https://www.aliexpress.com/w/wholesale-m3-heat-set-insert.html?SortType=total_tranpro_desc) | `INSERT_M3_D` 4.0, depth 5.5. |
| M5 heat-set inserts | 9 | M5, for a Ø6.4 mm hole, ≤10 mm long (e.g. M5×9.5×7) | [M5 heat set insert](https://www.aliexpress.com/w/wholesale-m5-heat-set-insert.html?SortType=total_tranpro_desc) | `INSERT_M5_D` 6.4, depth 10. |
| Screws | 8× M3×10 socket head, 9× M5×12 button head | 304 stainless, DIN912 (socket) and ISO7380 (button). Only two sizes. | [M3x10 DIN912](https://www.aliexpress.com/w/wholesale-m3x10-din912.html?SortType=total_tranpro_desc) · [M5x12 button head ISO7380](https://www.aliexpress.com/w/wholesale-m5x12-button-head-iso7380.html?SortType=total_tranpro_desc) | All nine M5s are the same: the column bolts sit in 18 mm deep counterbores so 12 mm reaches. Button heads must be ≤3.5 mm tall to sit flush under the plates (`GLASS_PLATE_CBORE_DEPTH`). |
| M3 washers | 8 | 304 stainless, DIN125 | [M3 washer DIN125](https://www.aliexpress.com/w/wholesale-m3-washer-din125.html?SortType=total_tranpro_desc) | Standard M3 DIN125 washers are **0.5 mm**, but `WASHER_T` is 1.0. Use two per screw, or set `WASHER_T` 0.5. |
| Detent magnets | 6 (buy 20+) | 6×3 mm N52 disc | [neodymium 6x3](https://www.aliexpress.com/w/wholesale-neodymium-magnet-6x3.html?SortType=total_tranpro_desc) | Pockets are Ø6.2 × 3 mm (`MAGNET_D/H/FIT`). Pick 6×3, not 6×2. |
| Ballast | ~1.5 kg | Lead shot | [lead shot](https://www.aliexpress.com/w/wholesale-lead-shot.html?SortType=total_tranpro_desc) | Better bought locally (fishing or hunting shop). AliExpress sells small packs that are costly per kg and heavy to ship. Steel shot gives only ~1 kg in the ~230 cm³ of pockets. |
| Cork or rubber sheet | ≥ 300×300 mm | 2 mm, self-adhesive | [cork roll 2mm self adhesive](https://www.aliexpress.com/w/wholesale-cork-roll-2mm-self-adhesive.html?SortType=total_tranpro_desc) | The foot is 240 mm across, so 6"×6" squares are too small for one piece. |

## Electronics and lighting

| Part | Need | Spec to buy | Search (sorted by orders) | Fit with the macro |
|---|---|---|---|---|
| ESP32-C3 Super Mini | 1 (buy 2) | ESP32-C3 SuperMini, or SuperMini Plus (external antenna) | [ESP32-C3 SuperMini](https://www.aliexpress.com/w/wholesale-esp32-c3-supermini.html?SortType=total_tranpro_desc) | 22.5×18 mm, zip-ties to the post. TENSTAR is the best-known seller. The Plus has better WiFi inside the column. |
| Charge/boost module | 1 (buy 2) | IP5306, USB-C, 5 V 2.1 A | [IP5306 type-c module](https://www.aliexpress.com/w/wholesale-ip5306-type-c-module.html?SortType=total_tranpro_desc) | USB-C fits the 9.5×3.6 mm slot (`USB_W/H`). The IP5306 turns its output off under ~50 mA load after 32 s; an ESP32 on WiFi draws more, so it should stay on. |
| 18650 cells | 2 | Protected, 3000-3400 mAh, same batch | [LiitoKala 18650 protected](https://www.aliexpress.com/w/wholesale-liitokala-18650-protected.html?SortType=total_tranpro_desc) | Better bought locally (e.g. NKON in the EU): many countries can't receive cells from AliExpress, and fake capacity is common. Protected cells are ~69 mm long. |
| 18650 holder | 1 | 2-slot, wired **parallel** | [18650 holder 2 slot parallel](https://www.aliexpress.com/w/wholesale-18650-battery-holder-2-slot-parallel.html?SortType=total_tranpro_desc) | The IP5306 takes one cell, so a series holder (7.4 V) would kill it. About 78×42×20 mm; check it fits beside the post. |
| Uplight ring | 1 | WS2812B 12-LED ring | [WS2812B 12 bit ring](https://www.aliexpress.com/w/wholesale-ws2812b-12-bit-ring.html?SortType=total_tranpro_desc) | Most are Ø37 × Ø21.5 mm, some Ø50 × Ø36. Both fit the Ø54 post cap (`CAP_R` 27) and the Ø46 window. LEDs plus PCB are ~3.2 mm, under `LED_RING_H` 3.5. |
| Halo light | 1 | **A:** WS2812B 45-LED ring (Ø102 ID, Ø120 OD) · **B:** S-shape bendable WS2812B strip, 60/m | [WS2812B 45 LED ring](https://www.aliexpress.com/w/wholesale-ws2812b-45-led-ring.html?SortType=total_tranpro_desc) · [WS2812B S shape strip](https://www.aliexpress.com/w/wholesale-ws2812b-s-shape-strip.html?SortType=total_tranpro_desc) | A normal strip can't lie flat in a circle because it doesn't bend sideways. **A** sits on the column top between the bearing (Ø100) and the halo (Ø126), over the wire hole at r57; that's 57 LEDs in total, so update the count in WLED (the 1.2 A cap still holds). **B** bends flat; cut about 0.36 m. |
| Toggle switch | 1 | MTS-101 (ON-OFF) or MTS-102 (ON-ON), 6 mm thread | [MTS-101 toggle switch](https://www.aliexpress.com/w/wholesale-mts-101-toggle-switch.html?SortType=total_tranpro_desc) | Fits the Ø6.2 hole (`SWITCH_D`). The wall must be thin enough at the switch for the nut to catch. |
| Capacitor | 1 | 1000 µF, 10-16 V electrolytic | [1000uF 16V capacitor](https://www.aliexpress.com/w/wholesale-1000uf-16v-capacitor.html?SortType=total_tranpro_desc) | Across 5 V and GND at the LED input, about Ø10×17 mm. |
| Resistor | 1 | 330 Ω, ¼ W | [resistor assortment kit](https://www.aliexpress.com/w/wholesale-resistor-assortment-kit.html?SortType=total_tranpro_desc) | In the data line, next to the first LED. |
| Wire | ~2 m | 22-24 AWG silicone, 3 colours | [22awg silicone wire](https://www.aliexpress.com/w/wholesale-22awg-silicone-wire.html?SortType=total_tranpro_desc) | 3 wires fit the Ø5 wire hole (`LED_WIRE_D`) and the Ø12 cap hole. |

## Before you print

The bearing is the only part that changes the macro, so order it first. Measure it when it arrives, then set the
`BEARING_*` and `*_HOLE_PCD` parameters.
