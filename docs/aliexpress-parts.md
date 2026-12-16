# AliExpress parts

Verified AliExpress listings for each part on the [buy list](08-assembly.md#what-you-need) that is not printed.
Checked live on **2026-10-25**, shipping to Norway, prices in NOK. Every listing was open and in stock for the
variant shown.

How the picks were made: if something costs under 50 NOK, the best-rated and best-selling listing wins, not the
cheapest. Price only counts above that. The first row of each part is the pick.

**Prices:** many listings show **10,58 kr**. That's AliExpress's new-shopper price, and it only applies to a first
order. The list price is in brackets, and the normal price falls somewhere between the two. "Stone's Store" is the
name AliExpress gives some multi-seller listings, so the sold count is the total across sellers.

## Bought

Ordered on **2026-10-27**, all awaiting delivery. Paid is the order total (25 % VAT, and shipping where charged).
Each part is also marked in its table below.

| Part | Store | Variant | Qty | Paid | Note |
|---|---|---|---|---|---|
| Turntable bearing | AYX Garden Supplier | 4inch | 1 | 85,61 kr | Measured 2026-11-13: Ø119.5 × Ø70 × 8.5, 4 countersunk holes per ring. In the macro. Needs M3×14 **countersunk** screws (below). |
| M3×10 socket head | Hundred Years | M3×10, 50 pcs, black 12.9 steel | 1 | 32,31 kr | |
| M5×12 button head | ScrewMax Supply | M5×12, 10 pcs | 2 | ≈40,70 kr | 16,29 kr each before VAT; no total in the order list. |
| Heat-set inserts | HUI JI Official | not shown in the order list | | 55,27 kr | Confirmed inserts. The M3s that came were 9 mm long (too long for the 5.5 mm holes); M3 × 4 with OD 4.0 bought separately 2026-11-13 (`INSERT_M3_D` 3.7). |
| I2S amplifier | (not in the order list) | MAX98357A (Adafruit 3006 clone), headers unsoldered | 2 | 8,17 kr each before VAT | |
| Capacitor | CXE Store (ZLH Rubycon) | 16 V 1000 µF 10×16, 10 pcs | 1 | 46,59 kr | |
| Wire | SKT Hardware | 22 AWG, 10 colours × 3 m | 1 | 80,15 kr | |
| WS2812B strip | ANTVLED8 | 1 m, 60/m, black PCB, **IP67** | 1 | 50,36 kr | For the logos: take it out of the sleeve. **Doesn't fit the halo** (10 mm, slot is 5.5). |
| Slip ring | Senring | SNM012, 6 wires, flange A | 1 | 123,95 kr | Measure flange, length and stub for `SLIP_*`. |
| SS49E linear hall | TZT-Five-Star | 10 pcs | 1 | 20,25 kr | |
| A3144 hall switch | GUXINWAY | 10 pcs | 1 | 22,64 kr | |
| VHB tape | Happy Home Decor | 3M 4910, 15 mm × 3 m | 1 | 53,18 kr | |
| Speaker | KY WIN ROBOT | Ø40, 4 Ω 3 W, 5 mm thick, 2 pcs | 1 | 36,25 kr | |
| Microphone | VoltSteed Pro | INMP441, 1 pc | 1 | 26,52 kr | |
| Load cells | Hi sensor | 5 kg, 2 pcs | 2 | 265,07 kr | Measured 2026-12-09: **80 × 12.7 × 12.7**, M5 threads one end, M4 the other, 5 and 20 mm from the ends. The base was redesigned for them (cells in the foot, printed load ring), so no 55 mm cells are needed. |
| HX711 | MindSpark | 1 pc | 1 | 36,70 kr | |
| JST SH 6-pin female | LCdatalink | 6 pin, 5 pcs, 28 AWG 10 cm | 1 | 22,19 kr | Female only; buy the male halves. |
| JST SM 3-pin | Shop1104914607 | sm-3p-F-10PCS | 1 | 23,99 kr | Variant reads as female only; check whether males came too. |
| **Total** | | | | **≈1 042 kr** | |

**Still to buy:** M3 washers, detent magnets, cork, charge/boost module, 18650 cells and holder, 24-LED uplight ring,
toggle switch (the 330 Ω resistor is borrowed), 5 mm halo strip and its 4-pin plug pair, aluminium tape, the
plug halves for the wiring (JST SM 3-pin males, SM 4-pin and 5-pin pairs, SH 6-pin males: see the
[wiring guide](18-wiring-guide.md#what-to-buy-for-the-wiring)), the glass pad parts (RC522 readers, NFC stickers, 28 AWG wire), the goat
cam parts.

## Mechanical

| Part | Why you need it | Need | Listing | Variant | Price | Rating | Sold | Fit with the macro |
|---|---|---|---|---|---|---|---|---|
| Turntable bearing | Lets the cup and tower turn on the column between the three tap positions. | 1 | [Aluminum Ball Bearing Turntable 4-16"](https://www.aliexpress.com/item/1005010572758428.html) | 4inch | 39,6 kr | 4.9 (74) | 900+ | **Bought 2026-10-27** (85,61 kr). AYX Garden Supplier Store, 4inch. **Not yet in the macro:** listed as **OD ≈120, ID ≈70, 8.5 mm tall**, with 3 countersunk holes per ring. The seller warns of 5-10 mm size error, and no hole PCD is given. See [Bearing size](#bearing-size). |
| | | | [Aluminum Ball Bearing Turntable 4-16"](https://www.aliexpress.com/item/1005008132825370.html) | 4inch | 48,98 kr (166) | 4.7 (78) | 900+ | Same bearing, second store. |
| M3 heat-set inserts | Brass threads melted into the print, so the bearing screws hold in PETG and can come out again. The top cover and goat head use them too. | 18 (8 base, 10 cover) | [HUI JI brass hot melt insert](https://www.aliexpress.com/item/1005003582355741.html) | M3 (OD 4.5) × 4 mm, 50 pcs | 10,58 kr | 4.9 (2471) | 50,000+ | **Bought 2026-10-27** (HUI JI order, 55,27 kr with the M5s). The holes are now Ø3.7 (`INSERT_M3_D`) for the OD 4.0 × 4 inserts bought 2026-11-13; set 4.2 for OD 4.5 ones, and 4 mm is shorter than the 5.5 mm depth. |
| | | | [CHANSEAL knurled brass insert](https://www.aliexpress.com/item/1005008318533389.html) | M3 (OD 4.5) × 4 mm, 50 pcs | 10,58 kr | 4.9 (674) | 10,000+ | Same size. |
| M5 heat-set inserts | Threads for bolting the column and the glass plates to the foot. | 9 | [HUI JI brass hot melt insert](https://www.aliexpress.com/item/1005003582355741.html) | M5 (OD 7) × 8 mm, 30 pcs | 12,85 kr | 4.9 (2471) | 50,000+ | OD 7 mm suits the Ø6.4 hole (`INSERT_M5_D`), and 8 mm is shorter than the 10 mm depth. |
| | | | [CHANSEAL knurled brass insert](https://www.aliexpress.com/item/1005008318533389.html) | M5 (OD 7) × 8 mm, 20 pcs | 10,58 kr | 4.9 | 10,000+ | Same size. One order covers both M3 and M5. |
| M3×10 socket head | Screw the bearing's inner ring to the column and its outer ring to the cup, plus the top cover floor and goat head halves. | 14 (8 base, 6 cover) | [DIN912 304 A2-70 stainless](https://www.aliexpress.com/item/1005007169667706.html) | M3×10, 50 pcs, 304 | 10,58 kr (57,75) | 4.9 (4977) | 50,000+ | **Bought 2026-10-27** (32,31 kr). Hundred Years Store, M3×10, 50 pcs, **black grade 12.9 steel** (not stainless; fine indoors). The bearing turned out to need countersunk screws instead (see Still to buy); these do the cover. |
| | | | [HZYUEGOU black 304 DIN912](https://www.aliexpress.com/item/1005001785690381.html) | M3×10, 50 pcs, black | 10,58 kr (33) | 4.9 (616) | 10,000+ | Black, if you'd rather they didn't show. |
| M5×12 button head | Column lift stops (3), glass plates under the foot (6), load cells to the foot (6) and the domes the column stands on (3). | 18 | [LIYA ISO7380 304 A2](https://www.aliexpress.com/item/32810852732.html) | M5×12, 10 pcs | 10,58 kr (22) | 4.9 (2156) | 10,000+ | Column, glass plates and load cells. Get two packs (20). |
| | | | [ScrewMax ISO7380 304 A2-70](https://www.aliexpress.com/item/1005011894181640.html) | M5×12, 10 pcs | 10,58 kr (17,6) | 4.9 (595) | 5,000+ | **Bought 2026-10-27** (16,29 × 2 before VAT kr). Two packs (20), so the 18 are covered. |
| M3 washers | Spacers under the bearing rings, so each ring only touches its own part and turns freely. | 8 | [HZYUEGOU DIN125 A2-70 304](https://www.aliexpress.com/item/32975752411.html) | M3×7×0.5, 50 pcs | 10,58 kr | 4.9 (117) | 1,000+ | **0.5 mm thick**, but `WASHER_T` is 1.0. Use two per screw, or set `WASHER_T` 0.5. |
| | | | [ScrewMax DIN125 304](https://www.aliexpress.com/item/1005011840506400.html) | M3×7×0.5, 100 pcs | 10,58 kr | 4.9 (199) | 1,000+ | Same. |
| Detent magnets | Pairs in the halo and cup that click the tower into each of the three tap positions, plus the glass position marker. | 7 | [YDJK N52 disc magnets](https://www.aliexpress.com/item/1005010805205054.html) | D6×3, 10 pcs | 18,84 kr | 5.0 (9) | 228 | Fits the Ø6.2 × 3 mm pockets (`MAGNET_*`). No 6×3 N52 listing has 1000+ sold. Buy 2 packs. |
| Cork sheet | Glued under the foot and plates. It closes the ballast pockets and stops the base sliding. | 1 | [2 mm adhesive cork roll 12×24"](https://www.aliexpress.com/item/1005008108065039.html) | 305×610 mm | 22,93 kr | 4.9 (15) | 204 | The foot and plates outline is 309 × 350 mm, so one plate tip needs a separate patch from the offcut. Check the photos for the variant; the 24 cm one is too narrow. |
| | | | [1 m self-adhesive cork roll 2 mm](https://www.aliexpress.com/item/1005012096712186.html) | 40 cm × 1 m | 60,7 kr | 5.0 (3) | 43 | More cork than you need, but covers the 309 × 350 mm outline in one piece. |
| Ballast | Weight in the foot pockets, so the base doesn't tip when you pull the tap. | ~1.1 kg | Buy locally | | | | | AliExpress only has small fishing split-shot packs, not bulk shot. Try a fishing or hunting shop. |

## Electronics and lighting

| Part | Why you need it | Need | Listing | Variant | Price | Rating | Sold | Fit with the macro |
|---|---|---|---|---|---|---|---|---|
| Lolin S3 Pro (ESP32-S3) | Runs WLED, which drives the LEDs, plays the sounds and lets you set colours and effects from your phone. | 1 | Already owned, don't buy | 16 MB flash, 8 MB PSRAM, microSD | 0 kr | | | 65.3×25.4 mm, upright on the post. 16 MB holds about 4 minutes of sound. See [electronics](07-electronics.md). |
| Charge/boost module | Charges the cells over USB-C and boosts their 3.7 V to the 5 V the LEDs and ESP32 need. | 1 (buy 2) | [Type-C USB 5V 2A charge/discharge module](https://www.aliexpress.com/item/1005006042308018.html) | single | 10,58 kr (56,67) | 4.9 (179) | 1,000+ | USB-C in, 5 V 2 A out, 2.4 A charge, so it does the IP5306's job. The listing doesn't name the chip. It's the only charger to buy; the second one is a spare. USB-C fits the 12×7.2 mm slot (`USB_W/H`); the board front edge sits in a 21 mm wide pocket in the column wall. |
| 18650 cells | The battery, so the tower needs no cable while you pour. | 2 | [LiitoKala 34B-PCB NCR18650B](https://www.aliexpress.com/item/32855314823.html) | 2 pcs, protected | 57,38 kr | 4.8 (788) | 3,000+ | Protected, about 69 mm long. Most LiitoKala listings (HG2, 34B, 34B-JT, Lii-35A) are **unprotected**, so make sure the variant says PCB. |
| | | | [LiitoKala NCR18650B F1L](https://www.aliexpress.com/item/32855382122.html) | NCR18650B-PCB | 10,58 kr (65) | 4.7 (28) | 500+ | Same cell. Not every country accepts cells from AliExpress; if yours doesn't, buy locally. |
| 18650 holder | Holds the two cells and wires them in parallel. | 1 | [JKEE 18650 parallel holder](https://www.aliexpress.com/item/1005005449039449.html) | 2×18650 parallel 3.7 V | 10,58 kr | 4.8 (1639) | 10,000+ | Wired parallel, as the charger needs. About 78×42×20 mm; check it fits beside the post. |
| | | | [18650 parallel battery box](https://www.aliexpress.com/item/1005003099547301.html) | 2× parallel | 2,04 kr | 4.8 (35) | 2,000+ | Same. |
| Uplight ring | Lies in the cup floor and shines up into the beer. | 1 | [YX WS2812 5050 ring](https://www.aliexpress.com/item/1005007580679026.html) | **24 bit** | not re-checked | 4.9 (163) | 4,000+ | **24-LED, Ø72 × Ø54, 9 mm board** (sizes from the listing picked 2026-10-29; check this store's 24-bit option matches, or buy from that listing). The cup pocket is made for it (`UPLIGHT_D`, `UPLIGHT_ID`). The 35-LED Ø96 ring doesn't fit: its pocket would cut into the bearing inserts. |
| Toggle switch | Turns the lights on and off, so the battery doesn't drain in storage. | 1 | [DQLZV MTS-102 toggle switch](https://www.aliexpress.com/item/1005008322436920.html) | MTS-102, 3 pcs (MTS-101 also listed) | 10,58 kr | 4.8 (158) | 1,000+ | 6 mm thread fits the Ø6.2 hole (`SWITCH_D`). MTS-101 is ON-OFF, which is all you need. |
| | | | [MTS-102 toggle switch 5 pcs](https://www.aliexpress.com/item/1005002461701337.html) | MTS-102, 5 pcs | 10,58 kr (28) | 4.8 (102) | 1,000+ | Same. |
| Capacitor | Smooths the 5 V supply at the LEDs. Without it the first LED can be damaged at switch-on. | 1 | [ZLH (Rubycon) electrolytic, 10 pcs](https://www.aliexpress.com/item/1005010683427820.html) | 16 V 1000 µF, 10×16 mm | 12,26 kr | 5.0 (75) | 600+ | **Bought 2026-10-27** (46,59 kr). Across 5 V and GND at the LED input. |
| | | | [16 V 1000 µF low ESR, 20 pcs](https://www.aliexpress.com/item/1005003012636265.html) | 8×16 mm | 10,58 kr | 4.9 (64) | 442 | Smaller. |
| Resistor | 330 Ω in the data line from the ESP32, which protects the first LED and stops flicker. | 1 | [600 pcs 1/4 W 1% metal film kit](https://www.aliexpress.com/item/1005006186890215.html) | 600 pcs, 30 values | 10,58 kr (59) | 4.9 (2459) | 10,000+ | Includes 330 Ω, for the data line. |
| | | | [300/600 pcs 1% resistor set](https://www.aliexpress.com/item/1005007714306585.html) | 300 pcs with box | 10,58 kr | 4.8 (2615) | 10,000+ | Same. |
| Wire | Connects the battery, charger, switch, ESP32 and LEDs. Silicone stays flexible inside the column, and 22 AWG easily carries the ~0.7 A LED current. One colour each for 5 V, GND and data keeps it readable. | ~2 m | [10-colour silicone wire](https://www.aliexpress.com/item/1005009278379044.html) | 22 AWG, 3 m each | 35,23 kr | 4.9 (2261) | 10,000+ | **Bought 2026-10-27** (80,15 kr). SKT Hardware store, 10 colours × 3 m. Three wires fit the Ø5 wire hole (`LED_WIRE_D`), and they share the Ø10.6 cap hole with the slip ring leads. |
| | | | [22 AWG silicone wire, 5 colours](https://www.aliexpress.com/item/1005007206094421.html) | 5 m each | 55,05 kr | 4.8 (1683) | 10,000+ | More wire. |

## Tap sensor

For the [tap sensor](09-tap-sensor.md). **Not live-checked yet:** AliExpress couldn't be opened from this session, so
these are what to search for and what to check, with the links a web search found. Pick by the same rule as above.

| Part | Why you need it | Need | Search for | What to check | Leads |
|---|---|---|---|---|---|
| Linear hall sensor | Measures how close the lever magnet is, so the light can follow how far the tap is open. | 1 (buy a 10-pack) | "SS49E" or "49E linear hall" | **Bought 2026-10-27** (20,25 kr). TZT-Five-Star, 10 pcs. Check they're **TO-92S through-hole** (4 × 3 × 1.5 mm body, three legs), not the SOT-23 SMD version. Linear (analog), not a hall *switch* like the A3144 or KY-003. | [eBay 10-pack, for the look of the part](https://www.ebay.com/itm/263552492471) |
| Capsule slip ring | Carries the sensor's 3 wires from the turning cup to the ESP32, so the tower can still turn all the way round. | 1 | "capsule slip ring 12.5mm 6 wires" (also sold as SNM012) | **Bought 2026-10-27** (123,95 with shipping kr). Senring SNM012, 6 wires, flange A. 12.5 mm body, 6 circuits, flange on the housing and a short rotor stub. Note the flange diameter, length and stub size and set `SLIP_*`. Prefer the longest lead option (≥200 mm). | [12.5 mm 6-wire capsule ring](https://www.aliexpress.us/item/2255800988142187.html), [SNM012 capsule ring](https://www.aliexpress.us/item/2251832789418552.html), [2-18 channel capsule rings](https://www.aliexpress.us/item/3256802536205352.html) |
| VHB tape | Was for the sensor arm on the tower body; the sensor now clamps round the tap shank (2026-12-16), so it is spare. | ~10 cm | "3M VHB 4910" | **Bought 2026-10-27** (53,18 kr). 15 mm × 3 m, 4910. Clear, about 1 mm thick, 10 mm or wider. Genuine 3M sells well; cheap no-name foam tape lets go. | |
| Magnet | Glued to the lever; the sensor reads its distance. | 1 | None | Use a spare 6×3 mm N52 from the detent magnet packs (2 packs give 20, the base needs 7). | |

## Pour stats

For [pour stats](14-pour-stats.md). **Not live-checked:** AliExpress was blocked from this session too, so these are
what to search for and what to check. All well under 50 NOK, so take the best-rated listing.

| Part | Why you need it | Need | Search for | What to check |
|---|---|---|---|---|
| Hall switch | Three in the halo tell the ESP32 which glass the tap is over, so each pour is counted for the right glass. | 3 (buy a 10-pack) | "A3144 hall sensor TO-92" (also sold as 3144E or OH3144E) | **Bought 2026-10-27** (22,64 kr). GUXINWAY, 10 pcs A3144. Bare **TO-92S** parts with three legs (4 × 3 × 1.5 mm body), not KY-003 modules: those have a pull-up to 5 V on the board, which would put 5 V on the ESP32 pin. Unipolar switch, 4.5-24 V. Usually 5-15 NOK for 10. |
| Magnet | The marker in the cup that the switches see. | 1 | None | Use a spare 6×3 mm N52 from the detent magnet packs (2 packs give 20; the base now uses 7, plus 1 on the tap lever). |
| 5-core wire and plug | Switch lead down the column to the ESP32, with a plug so the column can come off. | ~1 m, 1 pair | Reuse thin wire and a 5-pin Dupont or JST pair, like the microphone's | |

## Glass pads

For the [glass pads](17-glass-pads.md) (pours per person). **Not live-checked:** AliExpress still can't be opened
from the cloud sessions, so these are search terms, what to check and listings elsewhere that show the right part.
All well under 50 NOK, so take the best-rated listing.

| Part | Why you need it | Need | Search for | What to check | Leads |
|---|---|---|---|---|---|
| RFID reader | One under each glass plate reads the pad under the glass, so the pour is booked to that person. | 3 (buy 4, one spare) | "RC522 mini RFID module" or "MFRC522 mini 13.56MHz SPI" (HW-868) | The small one, about **37 × 25 mm** (the one bought measures 37.5 × 20, and the plate pocket is sized for it), not the 60 × 40 mm blue board (too long for the plate). **SPI** with 8 pads (SDA, SCK, MOSI, MISO, IRQ, GND, RST, 3.3V), not the I2C-only mini version. 3.3 V. Antenna on one side, chip and parts on the other. Measure the board and the height of its parts when it comes and set `RFID_BOARD_*` and `RFID_POCKET_DEPTH`. Usually 10-25 NOK each. | [RC522 mini, 37 × 25 mm](https://scccltd.com/en-tw/products/rc522-mini-rfid-nfc-reader-writer-module), [MFRC522 mini SPI (HW-868)](https://makerselectronics.com/product/rfid-mini-module-13-56mhz-read-write-card-chip-mf-rc522-hw-868/) |
| NFC stickers | The tag in each pad. Only its ID is read, so any NTAG works. | 1 per person (buy 20-50) | "NTAG213 sticker 25mm round" (NTAG215 is fine too) | **25 mm round**, thin paper or PET sticker (wet inlay) under 0.4 mm. Not the "anti-metal" ones, which are thick. Usually 15-40 NOK for 20-50. | [NTAG213 25 mm wet inlay](https://makerselectronics.com/product/nfc-round-wet-inlay-sticker-13-56-mhz-ntag213-25mm-5-pcs) |
| 6-pin plug pairs | Reader leads (3) and the slip ring (1) unplug inside the column, so plates, column and cup can come off. | 4 pairs (buy 10) | "JST SH 1.0 6 pin male female pair cable" | **Matched male + female pigtails**, JST SH 1.0 mm pitch, 28 AWG. Two female plugs can't mate, and SH pitch doesn't fit perfboard, so buy pairs. Already bought (2026-10-27, LCdatalink, 22,19 kr): 5 single **female** SH 6-pin pigtails (28 AWG, 10 cm), so the **male** halves are still to buy; they mate with the male halves of a pair from the same SH series. Usually 20-45 NOK for 10 pairs. | |
| Thin wire | **Not needed with 20 cm SH pairs** (measured 2026-11-04: reader to plug 8.5-10 cm, plug to ESP32 5-11 cm, so each pigtail half reaches on its own). Only buy it for shorter pairs. Extends the reader leads from the plate pocket to the plug inside the column (~50 cm each). The 22 AWG kit wire is too thick: 6 of them don't fit the 2.5 mm groove under the plate or the 5.7 mm gap between two load cells. | ~10 m total | "28AWG silicone wire" (or 26 AWG), several colours | Soft silicone, 26-28 AWG, about 1.0-1.2 mm outside. A 6-colour or 10-colour kit keeps the 6 cores readable. A 6-wire flat ribbon works too. Usually 25-50 NOK. | |
| 3-pin plugs | Bought 2026-10-27 (Shop1104914607, 23,99 kr, variant **sm-3p-F-10PCS**). The doc assumed male/female pairs, but the variant name reads as **10 female** only: check what came, and buy the male halves if so. Use them for the tap sensor plug at the cup rim and the uplight ring lead. Too big and too few pins for the readers. | | | | |

## Sound

For the [speaker](11-sound.md) and the [microphone](12-music.md). **Not live-checked yet:** AliExpress can't be opened from this session, so these are
what to search for and what to check. Pick by the same rule as above; both are well under 50 NOK, so take the
best-rated listing.

| Part | Why you need it | Need | Search for | What to check |
|---|---|---|---|---|
| I2S amplifier | Turns the ESP32's digital audio into power for the speaker. Amplifier and DAC on one small board, so nothing else is needed. | 1 (buy 2) | "MAX98357A I2S amplifier" | **Bought 2026-10-27** (2 × 8,17 kr before VAT, headers unsoldered). MAX98357**A** (the B has a different input format), 5 V, pins BCLK, LRC, DIN, GAIN, SD, GND, Vin, and a 2-pin screw terminal or pads for the speaker. About 18 × 19 mm. |
| Speaker | Plays the sounds through the grille in the column. | 1 | "40mm speaker 4 ohm 3W" | **Bought 2026-10-27** (36,25 kr). KY WIN ROBOT, 2 pcs, Ø40 mm, 4 Ω 3 W, **5 mm thick**, PH2.0 plug: well inside the 20 mm seat. **Ø40 mm**, 4 Ω (8 Ω also works, quieter), 3 W, with leads. Note the depth from the front rim to the back of the magnet: the seat allows up to 20 mm (`SPEAKER_DEPTH`). A flat front rim seats best. |
| Speaker plug | Lets the column come off without cutting the speaker wires. | 1 pair | Use a spare 2-pin Dupont or JST pair | |
| Microphone | Lets the light follow music in the room ([music mode](12-music.md)). Digital I2S, so no amplifier or noise from the LEDs. | 1 (buy 2) | "INMP441 I2S microphone module" | **Bought 2026-10-27** (26,52 kr). VoltSteed Pro, **1 pc** (the list suggests 2; one is enough unless you want a spare). INMP441 (not the analog MAX4466/MAX9814), pins SCK, WS, SD, L/R, VDD, GND, 3.3 V. About 14 mm across; the wall's flat spot is 16 × 18 mm. Usually 15-30 NOK. |

## Glowing logos

For the [light boxes behind the CAPRA logos](05-cup.md#glowing-logos). **Not live-checked yet**, like the two
sections above. Both are under 50 NOK, so take the best-rated listing.

| Part | Why you need it | Need | Search for | What to check |
|---|---|---|---|---|
| LED strip | 5 LEDs behind each of the three logos, so they light up. On the same data line as the uplight ring. | 25 cm (buy 1 m) | "WS2812B LED strip 60 LEDs/m 5V IP30" | **Bought 2026-10-27** (50,36 kr). ANTVLED8, 1 m, 60/m, black PCB, but **IP67**, not IP30. IP67 is the strip inside a silicone sleeve, about 12-13 mm wide. Slide the strip out of the sleeve and it's the bare 10 mm strip the boxes are made for (VHB doesn't hold on silicone). **WS2812B, 5 V, 60 LEDs/m, 10 mm wide, IP30** (bare, no silicone: thinner and it sticks better). Black or white PCB both work. Not WS2811 (12 V, 3 LEDs per chip) or SK6812 RGBW (WLED needs a different LED type for it). |
| 6-pin plug and socket | Joins the slip ring's six rotor leads to the post: three for the sensor, three for the logos. Replaces the 3-pin pair at the post. | 1 pair | "JST SH 1.0 6 pin" or a 6-pin Dupont housing | Small enough to push down through the post cap hole (Ø10.6 with the other wires). |
| Aluminium tape | Closes the open bottom of each light box, so the light stays in and doesn't shine onto the column. | ~30 cm | "aluminium foil tape 20mm" | Any self-adhesive foil tape 15-25 mm wide. Often already in a toolbox. |

`cup_glow` is clear PETG. The halo is best in translucent white (natural) PETG, which spreads the halo light.

## Halo light

For the [strip inside the halo ring](04-halo-and-bearing.md#halo-light). **Not live-checked yet**, like the sections
above. It's under 50 NOK, so take the best-rated listing.

| Part | Why you need it | Need | Search for | What to check |
|---|---|---|---|---|
| Narrow LED strip | Stands on its edge in a slot inside the clear halo ring, so the ring round the bearing glows. 5 mm is the widest that fits the 5.5 mm slot. | 26 LEDs, about 45 cm (buy 1 m) | "WS2812B 5mm LED strip 60 LEDs/m 5V" (often sold as 2020 or "ECO" narrow strip) | **Still to buy.** The 1 m strip bought 2026-10-27 is 10 mm wide (12-13 mm in its IP67 sleeve), so it can't go in the 5.5 mm halo slot; it's for the logos. **WS2812B, 5 V, 60 LEDs/m, 5 mm wide PCB, IP30** (bare). The LED with PCB must be under 2.2 mm thick (2020 LEDs are). Not the usual 10 mm strip: that won't fit. Not 144/m: more LEDs than the current budget wants. Usually 15-40 NOK per metre. |
| 4-pin plug and socket | Joins the halo lead to the ESP32's lead, so the column can come off. | 1 pair | "JST SM 4 pin" or a 4-pin Dupont housing | Any small 4-pin pair. The plug stays inside the column; only the bare wires go up through the Ø5 hole, so solder the strip after threading them. |

## Beer level

For the [beer level](13-beer-level.md) scale. **Not live-checked yet:** AliExpress can't be opened from this session,
so these are what to search for and what to check. Both are well under 50 NOK, so take the best-rated listing.

| Part | Why you need it | Need | Search for | What to check |
|---|---|---|---|---|
| Bar load cells | The column stands on them, so the base can weigh how much beer is left in the tower. | 3 (buy 4) | "TAL220B load cell 5kg" or "load cell 5kg 55mm" | **Bought 2026-10-27** (265,07 kr). Hi sensor, 5 kg, 2 pcs × 2 = 4 cells. They turned out to be **80 × 12.7 × 12.7 mm** TAL220s (M5 threads one end, M4 the other, 5 and 20 mm from the ends), and the base now takes 80 mm cells: they lie in trenches in the foot under a printed load ring. 4-wire full bridge (red, black, green, white). Not the flat 50 kg half-bridge body-scale cells (too coarse). |
| HX711 board | Amplifies the cells' tiny signal and turns it into a number the ESP32 reads. One board for all three cells. | 1 (buy 2) | "HX711 load cell amplifier module" | **Bought 2026-10-27** (36,70 kr). MindSpark, 1 pc (the list suggests 2 for a spare). 24-bit HX711, pins E+, E−, A−, A+ and VCC, GND, DT, SCK. The red board with a metal shield and separate VCC and VDD pins is the better one; the plain green one also works at 3.3 V. Often sold in a kit with cells, but check the kit's cells are the 55 mm ones. |

## Goat cam

For the [mood camera](15-mood-camera.md) in the goat head on the top cover. **Not live-checked yet:** AliExpress
can't be opened from this session, so these are what to search for and what to check. The cover has its own
battery, so none of this connects to the base.

| Part | Why you need it | Need | Search for | What to check |
|---|---|---|---|---|
| Seeed XIAO ESP32-S3 Sense | Takes the pictures and sends them over Wi-Fi. It has 8 MB PSRAM, a 24-pin camera connector and a LiPo charger on board. | 1 | "Seeed XIAO ESP32S3 Sense" | The **Sense** version (with the camera board), from the Seeed Studio store. Newer boards ship an OV3660 camera, which is fine since it's swapped for the fisheye. About 170 kr. |
| Fisheye camera | Looks straight up from the goat's crown and sees the whole room round the tower. | 1 | "OV5640 fisheye 220 24pin ESP32" | OV5640, 200-220°, 24-pin, **100-150 mm FPC** (it has to reach from the box up to the crown), listed "for ESP32". Note the lens module's diameter and length for `LENS_D` / `LENS_DEPTH` (14 × 12 mm in the macro). About 90-130 kr. |
| LiPo cell | Runs the cover for a night. | 1 | "LiPo 3.7V 1500mAh 503450" | Flat, about 50 × 34 × 10 mm, with a protection board and a JST-PH 2.0 plug (check its polarity against the XIAO's battery pads). About 60-90 kr. |
| Eye LEDs | Light the goat's eyes red while the camera is on. | 2 | "3mm red LED diffused" | 3 mm through-hole, red. The 1 kΩ resistors come from the resistor kit. |
| On/off switch | Hard off for the cover. | 1 | None | Use a spare from the MTS-102 3-pack. |
| M3×8 screws | Neck to the cover, up from inside the box. | 4 | "DIN912 M3x8 304" | The only M3×8 in the build. The other 6 cover screws are the base's M3×10. |

The cover's 10 M3 inserts are counted in the [mechanical](#mechanical) table.

## Total price

The first pick of each part, one pack each, comes to about **305 NOK** at the prices above. The 10,58 kr
new-shopper prices only apply to a first order, so at list price it's closer to **580 NOK**. The real total falls
between the two. Add AliExpress shipping, plus lead shot bought locally (~1.1 kg).

| Part | Pick | Price |
|---|---|---|
| Bearing | 4inch | 39,60 kr |
| M3 inserts | 50 pcs | 10,58 kr |
| M5 inserts | 30 pcs | 12,85 kr |
| M3×10 socket head | 50 pcs | 10,58 kr (57,75) |
| M5×12 button head | 10 pcs | 10,58 kr (22) |
| M3 washers | 50 pcs | 10,58 kr |
| Magnets | 10 pcs | 18,84 kr |
| Cork | 305×610 mm | 22,93 kr |
| Lolin S3 Pro | 1 | already owned |
| Charge/boost module | 1 | 10,58 kr (56,67) |
| 18650 cells | 2 pcs | 57,38 kr |
| 18650 holder | 1 | 10,58 kr |
| Uplight ring | 24 LEDs | not re-checked |
| Toggle switch | 3 pcs | 10,58 kr |
| Capacitor | 10 pcs | 12,26 kr |
| Resistor kit | 600 pcs | 10,58 kr (59) |
| Wire | 10 colours × 3 m | 35,23 kr |
| **Total** | | **≈294 kr (≈485 kr at list price)** |

Spares (a second charger and magnet pack, and another M5×12 pack) add about 50-170 NOK. The
[tap sensor](#tap-sensor), [pour stats](#pour-stats) and [sound](#sound) parts aren't in this total yet, since their
listings haven't been checked live; they add roughly 40-80 NOK, 5-15 NOK and 30-60 NOK. The [glowing logos](#glowing-logos) add about 30-60 NOK, the [halo light](#halo-light) about 20-50 NOK,
and the [beer level](#beer-level) parts (3-4 load cells, an HX711 and a second M5×12 pack) roughly 60-120 NOK. The
[glass pads](#glass-pads) add about 100-230 NOK (4 readers, stickers, SH plug pairs and thin wire). The
[goat cam](#goat-cam) adds about 350-400 NOK.

## Integrated options

None of these beats the separate parts, so the tables above don't use them.

| Option | Listing | Price | Rating | Sold | Why not |
|---|---|---|---|---|---|
| ESP32-S3 + charger + 1×18650 | [LILYGO T-Energy-S3](https://www.aliexpress.com/item/1005007242909221.html) | 135,74 kr | 4.8 (16) | 373 | 32×91.5×20 mm would fit, but it has no 5 V boost, so it can't drive the LEDs from the battery. |
| ESP32 + 18650 holder | [ESP32 with 18650 battery holder](https://www.aliexpress.com/item/1005008881707615.html) | 34,23 kr | 4.5 (53) | 1,000+ | Micro-USB and 3.3 V only, with no 5 V for the LEDs. |
| Charger + 5 V boost + 2×18650 | [diymore Dual 18650 Shield V8](https://www.aliexpress.com/item/32966657059.html) | 27,48 kr | 5.0 (2) | 600+ | 5 V 2.2 A and replaces the holder and charger, but it's about 100×60 mm, too wide for the column around the post, and it only charges at 0.6-0.8 A. |

No LED ring or strip comes with a connector, resistor and capacitor on board. A JST-SM 3-pin pigtail such as
[this one](https://www.aliexpress.com/item/1005009696690444.html) makes the ring easy to unplug.

## Couldn't verify

- **Bulk lead shot:** not sold on AliExpress. Buy it locally.
- **M3×14 countersunk** (flat head, DIN 7991 / ISO 10642), 8 for the bearing: the bearing's holes are countersunk,
  so flat heads end flush and the column and cup need no grooves for the heads. Not bought yet. The socket heads
  already bought still do the cover.
- The **24-LED ring's** real size: measure it on arrival.

## Bearing size

The bought 4" bearing measures Ø119.5 × Ø70 × 8.5 mm (2026-11-13), with 4 countersunk holes per ring about 6 mm in
from each ring's edge. It is in the macro (`BEARING_*`). It clears the halo (Ø126) by about 3.25 mm all round. The halo
LEDs sit in a slot inside the halo itself, outside the magnets, so nothing else competes for that space.

## Leads to check

These turned up in a web search but haven't been checked live, so they aren't in the tables yet.


- **Thin-section ball bearing instead of a lazy susan:** a 61814-2RS (70 × 90 × 10 mm) from SKF or FAG has exact,
  known dimensions and runs smoother. 61812-2RS (60 × 78 × 10) and 61813-2RS (65 × 85 × 10) are the same idea. They
  press-fit instead of screwing on, so the macro would need a printed seat on the column and a bore in the cup.
- **Not a fit:** the Triangle 4" bearing (101.6 × 56.7 × 7.9 mm) is the size the macro assumes, but it's square, and
  a 4" square is too wide across the corners.

## Lighting

The halo glows from 26 LEDs of 5 mm strip in a slot inside it (see [Halo light](#halo-light)). The uplight is the
24-LED ring in the cup floor, and 15 LEDs light the logos. 65 LEDs in all, under the same 0.7 A cap.
