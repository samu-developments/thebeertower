# Beer tower firmware for the Lolin S3 Pro

Built 2026-12-17 from WLED `main` (commit a8e6cdf, reports itself as 17.0.0-dev) with the beer tower usermods:
tap_pour (tap sensor, sounds, glass position switches, welcome show), beer_level (HX711 load cells, low/refill/full),
glass_pads (RC522 readers), drink_games (drinking games), tower_status (battery %, mood level) and AudioReactive
(INMP441 mic on GPIO15/16/17). Since 2026-12-17 tap_pour also sends every sound to a Raspberry Pi Wi-Fi speaker
(setup: `firmware/pi-speaker/README.md` in the repository). Rebuilt 2026-12-17 with a false-trigger filter on the tap
sensor (median of 5, `smoothing`, `hysteresis`, `openMs`, `trackRest`; see docs/10-esp32-setup.md). Rebuilt 2026-12-24 (bd685b6, lights that rev with the engine, low-beer and refill lights) with the engine sound: the tap lever revs a car engine on the column speaker (`engine` setting, default `v8`; docs/21-engine-sound.md). Build settings: [`firmware/platformio_override.ini`](../platformio_override.ini).

| File | Use it for |
|---|---|
| `beer_tower_s3_full.bin` | First flash over USB. Bootloader, partition table and WLED in one file, written at address **0x0**. |
| `beer_tower_s3_update.bin` | Later updates over Wi-Fi (Config → Security & Updates → Manual OTA update). |

It compiles cleanly, but it has not run on a real board yet. If something misbehaves, the usermod pages under
Config → Usermods and the Info page are the first place to look.

## Before you start

- Battery toggle switch **off**. Power the board from USB only while flashing.
- Use a USB-C **data** cable (some cables only charge).
- Chrome or Edge on a computer (the web flasher needs Web Serial).

## Put the board in download mode (BOOT/RST trick)

1. Hold **BOOT** (the button marked 0 / BOOT).
2. Tap **RST** while still holding BOOT.
3. Let go of BOOT. The board now waits for new firmware and shows up as a serial port.

## Option A: web flasher (easiest)

1. Open https://espressif.github.io/esptool-js/ in Chrome or Edge.
2. Baud rate 460800, click **Connect**, pick the board's port (e.g. "USB JTAG/serial debug unit" or a COM/tty port).
3. Click **Erase Flash** and wait (first time only: it wipes stock WLED and its settings).
4. Under Flash Address enter **0x0**, choose `beer_tower_s3_full.bin`, click **Program**.
5. When it says done, press **RST** once. The board starts WLED.

## Option B: esptool on the command line

```
pip install esptool
esptool --chip esp32s3 --port COM5 erase-flash
esptool --chip esp32s3 --port COM5 --baud 460800 write-flash 0x0 beer_tower_s3_full.bin
```

Use your own port name (`/dev/ttyACM0` on Linux, `/dev/cu.usbmodem…` on a Mac). Older esptool versions spell the
commands `erase_flash` and `write_flash`. Press **RST** when it finishes.

## After flashing

1. Join the Wi-Fi network **WLED-AP** (password `wled1234`) and set up your home Wi-Fi at `http://4.3.2.1`.
2. Then follow docs/10-esp32-setup.md from step 4 (LED settings: 127 LEDs on GPIO4 (88 halo + 24 uplight + 15 logos), 700 mA) onwards.
3. Check the usermods are there: Config → Usermods should list TapPour, BeerLevel, GlassPads, DrinkGames, TowerStatus and AudioReactive.
4. Upload everything in `upload-to-tower/` (the sounds, `stats.htm`, `tower.glb` and `three3d.js.gz`, all flat in `/`) at `http://<tower>/edit`, then open
   `http://<tower>/stats.htm`.

## If it doesn't work

- **Port not found / "Failed to connect":** do the BOOT/RST trick again and reconnect. Try another cable.
- **Port disappears after flashing:** normal. The S3 uses its own USB port, which reconnects as a new device once
  WLED runs.
- **No WLED-AP network after RST:** flash again with Erase Flash first.

### Linux (Arch)

```
sudo pacman -S esptool
sudo systemctl stop ModemManager   # it can grab /dev/ttyACM0
sudo esptool --chip esp32s3 --port /dev/ttyACM0 erase-flash
sudo esptool --chip esp32s3 --port /dev/ttyACM0 --baud 460800 write-flash 0x0 beer_tower_s3_full.bin
```
