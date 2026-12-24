# 10. ESP32 setup

The Lolin S3 Pro (ESP32-S3, 16 MB flash, 8 MB PSRAM) runs [WLED](https://kno.wled.ge) with the beer tower usermods from
[`firmware/usermods`](../firmware/usermods). WLED drives the halo strip, the uplight ring and the logo LEDs and gives you an app
and a web page for colours and effects. The usermod reads the tap sensor, makes the light follow the pour and plays
a sound through the speaker when the lever is pulled. WLED's AudioReactive usermod, built in as well, reads the
microphone so the light can follow music ([music mode](12-music.md)).
See [tap sensor](09-tap-sensor.md) for how the sensor works and [assembly](08-assembly.md#3-wiring) for the fitting, and the [wiring guide](18-wiring-guide.md) for every wire and pin.

Do steps 1 to 4 on the bench, before the ESP32 goes into the column. After that, updates go over Wi-Fi.

| Pin | Use |
|---|---|
| 5V, GND | Power from the switch and the charger module. Leave the board's battery socket empty. |
| GPIO4 | LED data, through a 330 Ω resistor: halo strip first, then the uplight ring and logos via the slip ring |
| 3V3 | Hall sensor supply (never 5 V) |
| GPIO3 | Hall sensor output (ADC1). It's also a boot-setup pin on the S3, which does nothing on a stock board. |
| GPIO5, GPIO6, GPIO7 | Amplifier BCLK, LRC, DIN. See [sound](11-sound.md). |
| GPIO15, GPIO16, GPIO17 | Microphone SCK, WS, SD. See [music mode](12-music.md). |
| GPIO39, GPIO40 | HX711 DT and SCK, for the load cells. See [beer level](13-beer-level.md). |
| GPIO1, GPIO2, GPIO8 | Glass position switches 1, 2, 3 (A3144, on 5 V, open collector). See [pour stats](14-pour-stats.md). |
| GPIO12, GPIO11, GPIO13 | SCK, MOSI, MISO of the glass pad readers, shared by all three (and by the microSD slot). See [glass pads](17-glass-pads.md). |
| GPIO9, GPIO10, GPIO14 | Chip select (SDA) of the glass pad readers under plates 1, 2, 3. |
| GPIO0 | The BOOT button. Leave it free. |
| GPIO38 | The board's own RGB LED. Leave it free. |
| GPIO46 | The microSD slot's CS. Leave it free; its bus (11, 12, 13) is shared with the pad readers. |
| GPIO21, 45, 47, 48 | The I2C and display ports (9, 10 and 14 are now the pad readers' chip selects). Free if those ports stay empty, but keep them spare. |
| GPIO35, 36, 37 | Used by the PSRAM inside the module. Not on the header. |

## 1. Get the firmware

A ready-made build is in [`firmware/bin`](../firmware/bin): `beer_tower_s3_full.bin` for the first flash over
USB and `beer_tower_s3_update.bin` for updates over Wi-Fi. It was built on 2026-12-01 from WLED `main`
(commit a8e6cdf, 17.0.0-dev) with `tap_pour`, `beer_level`, `glass_pads` and AudioReactive. Skip to step 2 unless
you changed a usermod.

To build it yourself, use PlatformIO (the VS Code extension or the `pio` command line tool):

1. Clone WLED: `git clone https://github.com/wled/WLED`. The usermods use the `custom_usermods` build system in
   current WLED `main`.
2. Copy all the folders in `firmware/usermods` (tap_pour, beer_level, glass_pads, drink_games, tower_status) from this
   repo into WLED's `usermods/` folder.
3. Copy [`firmware/platformio_override.ini`](../firmware/platformio_override.ini) next to WLED's `platformio.ini`.
   It adds the `beer_tower_s3` environment: it extends `esp32s3dev_16MB_opi`, which matches the S3 Pro's module
   (16 MB flash, 8 MB octal PSRAM), has USB serial on the native USB port and leaves about 10 MB for files
   (sounds). Its `build_flags` turn AudioReactive on and point it at the I2S microphone pins, so it needs no setup
   in the web page. The amp and the mic each get one of the S3's two I2S ports. WLED's AudioReactive usermod is
   now called `audioreactive_v1`.
4. Build: `pio run -e beer_tower_s3`. The first build downloads the toolchain and takes a few minutes. The update
   file is `.pio/build/beer_tower_s3/firmware.bin`.

## 2. Flash it

1. Battery switch **off**. Plug the S3 Pro into the computer with a USB-C **data** cable, nothing else connected.
2. Put it in download mode: hold **BOOT**, tap **RST**, let go of BOOT.
3. Flash `beer_tower_s3_full.bin` at address **0x0**, erasing the flash first the first time:
   - in Chrome or Edge with the web flasher at https://espressif.github.io/esptool-js/ (Connect, Erase Flash, then
     Program with Flash Address 0x0), or
   - with esptool: `esptool --chip esp32s3 --port <port> erase-flash`, then
     `esptool --chip esp32s3 --port <port> --baud 460800 write-flash 0x0 beer_tower_s3_full.bin`, or
   - from your own build: `pio run -e beer_tower_s3 -t upload`.
4. Press **RST**. The board starts WLED, and its USB port reconnects as a new device.

The [WLED web installer](https://install.wled.me) can flash stock WLED for a quick LED test, but it has none of
the usermods, so flash the full file over it afterwards.

## 3. Wi-Fi

1. After flashing, the ESP32 opens a Wi-Fi network called **WLED-AP**, password **wled1234**.
2. Join it with your phone. The setup page opens by itself, or go to `http://4.3.2.1`.
3. Under **Wi-Fi Setup**, enter your home network and save. The ESP32 restarts and joins it.
4. Find it with the WLED app (iOS or Android), or open the address your router gives it, or the mDNS address shown
   under Wi-Fi Setup. Give it a name under Config → User Interface, for example "Beer tower".

## 4. LED settings

**Config → LED Preferences**:

| Setting | Value | Why |
|---|---|---|
| LED type | WS281x | The ring is WS2812B. |
| Colour order | GRB | WS2812 standard. If red and green are swapped, this is wrong. |
| Length | 127 | The halo strip (88 on the built tower; count yours), then the uplight ring (24), then the logo strips in the cup (3 × 5). |
| GPIO | 4 | The data pin. |
| Automatic brightness limiter | On | |
| Maximum current | 700 mA | Keeps the 2 A boost module, the cells and the slip ring comfortable. 127 LEDs at full white could draw about 7.6 A. |
| Apply preset at boot | 1 | The "Idle" preset from step 6. Set it once the preset exists. |

Save. The halo, the ring and the logos should light up, and the colour wheel on the main page should change them.

Then split the strip into three segments on the main page, under **Segments**: segment 0 from LED 0 to 88 (the
halo; WLED's stop number is one past the last LED), segment 1 from 88 to 112 (the uplight) and segment 2 from 112 to
127 (the logos). Name them "Halo", "Uplight" and "Logos". Each can now have its own colour, effect and brightness,
and the presets below store all three. Keep the halo as segment 0: the beer level gauge draws on it. A steady warm
white or amber on the logos at about half brightness looks best and leaves the current budget to the uplight.

## 5. Calibrate the tap sensor

Do this with the base assembled, the tower seated and the sensor clamp fitted
(see [assembly](08-assembly.md#9-tower-and-tap-sensor)).

1. Switch on with the tap **closed**. The usermod learns the closed reading in the first second (`restRaw` = −1).
2. Open the WLED **Info** page. It shows "Tap raw (closed / full)" and "Tap open".
3. Hold the tap **a third open** (lever at about 30°) and note the raw number. The lever swings 90°, and past about
   30° the magnet is too far away for the reading to change much, so treat a third open as full.
4. Enter it as `fullRaw` under **Config → Usermods → TapPour**, and save.
5. Check: "Tap open" now goes from 0 % with the tap closed to 100 % at a third open, and stays at 100 % beyond.

**Better: the lever map (2026-12-21).** On the stats page, open **Sensors: check and calibrate**. Hold the lever
closed, ¼, ½, ¾ and fully open in turn, press the matching button each time, then **Save lever map**. The opening is
then read along those 5 points, so it (and the pull sound's volume and the 3D lever) follows the whole lever travel
instead of reaching 100 % early. The panel shows the raw reading live: if it stops changing past some point (the
magnet moves out of the sensor's range), the last point where it still moved counts as fully open, and the page says
which one that was. To cover the rest, move the magnet or sensor closer and make the map again. With a map, it also
doesn't matter if the tower is switched on with the tap open. `leverMap` is kept in the TapPour settings.

If it stays at 0 % whichever way you pull, the magnet is too far away; move the clamp closer. If it jumps to "pour" by
itself, first raise `openMs` (to 300-500) and `openPercent` (to 15-20); lower `smoothing` (to 8-10) if "Tap open"
jitters with the tap closed.

### Usermod settings (Config → Usermods → TapPour)

| Setting | Default | What it does |
|---|---|---|
| `pin` | 3 | ADC pin the sensor output is on. |
| `restRaw` | −1 | Closed reading. −1 learns it in the first second after boot, so keep the tap closed when you switch on. |
| `fullRaw` | 1000 | Reading with the tap a third open (~30°), which counts as full. Set this once, see above. |
| `openPercent` | 10 | How far open counts as pouring. Raise it if the light flickers to "pour" by itself. |
| `smoothing` | 15 | % of each new reading mixed into the average (each reading is already the median of 5, so single spikes never count). Lower is calmer. A real pull or release is followed faster than this (about 0.1 s), so it only affects the jitter. |
| `hysteresis` | 5 | Once open, the tap only counts as closed again when it drops this many % points below `openPercent`, so it can't flicker at the edge. |
| `openMs` | 200 | The tap must stay open this many ms before a pour starts, so a bump or a knock on the lever doesn't count. |
| `trackRest` | on | With `restRaw` at −1, the closed reading slowly follows drift (warm-up, temperature) while the tap is closed. |
| `closeDelay` | 1500 | Milliseconds closed before going back. Stops it flipping between pulls. |
| `pourPreset` | 2 | Preset applied when the tap opens. |
| `idlePreset` | 0 | Preset applied when it closes. 0 goes back to whatever ran before the pour. |
| `briMin` / `briMax` | 60 / 255 | Brightness when barely open and when fully open. |
| `fxMin` / `fxMax` | 60 / 255 | Effect speed and intensity, barely open and fully open. |
| `curve` | 1.0 | Above 1 keeps it calm until the tap is well open. Below 1 makes it jump up sooner. |

With the engine sound on, the lights flash green to yellow to red with the lever instead of showing the pour preset
(`engineLight`, see [21-engine-sound.md](21-engine-sound.md)).

The brightness limit from step 4 (700 mA) still applies at full pour.

The sound settings (`sound`, `volume`, `soundGap`, `closeSound` and the amp pins) are on the same page, described in
[sound](11-sound.md#usermod-settings).

### Beer level

Tare the scale with the tower empty and calibrate it with a litre of water: see
[beer level](13-beer-level.md#setup).

## 6. Presets

Make these on the main page, then save each with **Presets → + Preset**:

1. **Preset 1, "Idle":** what the tower shows normally, for example a slow amber Breathe on the uplight and a steady
   warm white on the logos. Set it as the boot preset (step 4).
2. **Preset 2, "Pour":** an effect whose speed and intensity matter, for example Fire 2012 or Rain with an amber or
   gold palette. The usermod switches to it when the tap opens and scales it with the opening, on every selected
   segment. Leave the logos unselected in this preset if they should stay steady while you pour.

## 7. Sounds

Upload all the WAVs in `firmware/sounds` at `http://<tower address>/edit`: `pull1.wav`, `close1.wav` and so on for
the tap, `startup.wav` for switching on, `low.wav` and `full.wav` for the beer level, and `sip.wav`, `boom.wav`,
`win.wav`, `fail.wav` for the starter [drinking games](19-drinking-games.md). Formats, names and how much fits: [sound](11-sound.md#sound-files).

## 8. Pour stats

1. Upload [`firmware/web/stats.htm`](../firmware/web/stats.htm) `firmware/web/tower.glb` (the 3D model) and `firmware/web/three3d.js.gz` (the 3D library, so the 3D view also works on the tower's own hotspot with no internet; upload it with that name, WLED unpacks it on the fly) at `http://<tower address>/edit`, like the sounds.
2. Turn on **Config → Time & Macros → Get time from NTP server** and pick your time zone, so pours land on the
   right night.
3. Turn the tower to each glass and watch "Glass position" on the **Info** page. Name the three glasses in
   `posNames` under **Config → Usermods → TapPour** to match.
4. Pour a glass and correct the estimate on `http://<tower address>/stats.htm` (**Calibrate**).
5. Optional battery %: a 100k/100k divider from battery + to a free pin (an ADC2 pin like GPIO18 works, with the odd
   read lost to Wi-Fi), then set Config → Usermods → TowerStatus → `batPin` and reboot. Tune `divider` until the
   Info page's Battery voltage matches a multimeter. The mood bar needs nothing: it uses the music mic.

Details and every setting: [pour stats](14-pour-stats.md).

## 9. Updates later

The ESP32 is inside the column, so update it over Wi-Fi: upload `beer_tower_s3_update.bin`
(or your own `.pio/build/beer_tower_s3/firmware.bin`) under **Config → Security & Updates → Manual OTA update**. Settings and
presets stay. Back them up first under **Config → Security & Updates → Backup**.

## Troubleshooting

| Problem | Check |
|---|---|
| No WLED-AP network | The board isn't running WLED. Flash again in download mode (step 2). |
| Weak or dropping Wi-Fi | Keep the module's antenna end up and away from the battery. |
| First LED flickers or wrong colours | The 330 Ω resistor and the 1000 µF capacitor are missing, or colour order isn't GRB. |
| Everything switches off after a while | The boost module turns off when the load drops under about 50 mA. Leave a little light on in the idle preset. |
| "Glass position" says "no sensors" | `posPins` are −1 or taken by something else. |
| "Glass position" stays "between" | Marker magnet the wrong way up (the A3144 only sees south), a switch upside down (marked face to the cup), or a lead off. |
| "Tap open" stuck at 0 % | Magnet too far from the sensor, sensor in the wrong way round (flat face to the magnet), or a slip ring wire swapped. |
| Logos dark, ring fine | Ring DOUT not on the slip ring's data circuit, a strip piece in backwards (the arrows must point away from the feed groove), or Length still less than 127. |
| Tap reading jumps when the logos change | The logo GND shares the sensor's slip ring circuit. Give it its own. |
