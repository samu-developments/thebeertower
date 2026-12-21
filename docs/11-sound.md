# 11. Sound

A small speaker in the column plays a sound when someone pulls the tap lever, and another when the pour ends. It
uses the [tap sensor](09-tap-sensor.md) that already drives the light, so there's nothing extra on the tower. Made
by `beer_tower_base.FCMacro` (the speaker seat and grille in the column) and the `tap_pour` WLED usermod in
[`firmware/usermods/tap_pour`](../firmware/usermods/tap_pour).

**Prints:** nothing extra. The seat and grille are part of `column_body`.
**Buy:** a MAX98357A I2S amplifier board and a 40 mm 4 Ω 3 W speaker. See [AliExpress parts](aliexpress-parts.md#sound).

![Speaker in the column](img/assembly/speaker.png)

## How it works

- The ESP32 streams the sound over I2S (three wires) to a MAX98357A board. That's a small class-D amplifier with
  its own DAC, so there's nothing else to add. It runs from the same switched 5 V as the ESP32 and the LEDs.
- The sounds are WAV files in WLED's own file system, uploaded over Wi-Fi from a browser. The S3 Pro's microSD
  slot isn't used for them: it can't be reached once the column is on, and WLED's upload page only writes to the
  internal flash.
- Since 2026-12-21 the tap revs a car engine by default instead (`engine` = `v8`, see
  [21-engine-sound.md](21-engine-sound.md)); set `engine` to `off` for the WAVs below.
- When the tap opens, the usermod plays one of `pull1.wav`, `pull2.wav` ... at random, never the same one twice in a
  row. When the pour ends (the light goes back after `closeDelay`), it plays one of `close1.wav`, `close2.wav` ...
- The pull sound gets louder the further the lever is pulled: at `volMin` (30 %) of the volume when the tap is just
  open, rising to the full volume when it's fully open (the same "full" as the light, half-way on the lever). It
  follows the lever live while the sound plays, so pulling it further mid-sound turns it up. The close sound plays
  at the normal volume.
- A new sound cuts off one that is still playing, and pulls closer together than `soundGap` (3 s) don't start a new
  pull sound, so pumping the lever doesn't make a racket.
- Switching the tower on plays `startup.wav` once (setting `startSound`, empty = none; a ding if the file is missing),
  with a 5 second welcome light show (`welcome`, `welcomeMs`): a gold comet spins round the halo faster and faster,
  the uplight glows up, the three logos light one by one, then the halo fills, flashes white and fades back to the
  normal effect. It uses segments 0, 1 and 2 (halo, uplight, logos).
- Other usermods use the same speaker: the [beer level](13-beer-level.md) warns when it runs low and beeps while it's
  refilled, and the [drinking games](19-drinking-games.md) play their own sounds. They call `tapPlaySound(path)` or
  `tapPlayTone(hz, ms, bell)`, a generated beep or ding that needs no file.
- Playback runs in its own task, so the light keeps following the tap while a sound plays.

Why not a DFPlayer Mini (MP3 player with a microSD card): the card would be sealed inside the column, so changing a
sound would mean taking the base apart. It's also known for hiss through a small speaker.

## Speaker seat and grille

| Where | What | Parameters |
|---|---|---|
| Column wall, over the third lobe gap (300°), at the waist | A pad on the inside of the wall with a flat face and a 2 mm recess the speaker's rim drops into. An opening in front of the cone, and 73 Ø2 mm holes through the wall in a hex pattern (3.2 mm pitch). The pad comes to a 45° point at the top, so it prints upside down without supports. | `SPEAKER_*`, `GRILLE_*` |

- The grille faces out over the third glass plate, between the battery side (180°) and the USB slot (0°). Nothing
  else on the post is in that direction.
- The column is closed apart from the grille, so it works as the speaker's back box.
- The macro places the pad as far out as the curved bore allows (seat 40.8 mm from the axis), which leaves 2.8 mm
  between a 20 mm deep speaker and the post. It stops with an error if `SPEAKER_DEPTH` doesn't fit. Check the depth
  of the speaker you buy, front rim to the back of the magnet, and set `SPEAKER_DEPTH`.
- The holes are 3.5-9.5 mm long because the flutes make the wall thicker on the ridges. That takes a little off the
  treble, which a 40 mm speaker hardly has anyway.

## Wiring

| From | To | Wire |
|---|---|---|
| Switched 5 V (same as the ESP32 VIN pin) | Amp Vin | Red |
| GND | Amp GND | Black |
| ESP32 GPIO5 | Amp BCLK | Thin, about 10 cm |
| ESP32 GPIO6 | Amp LRC | Thin |
| ESP32 GPIO7 | Amp DIN | Thin |
| Amp + / − (screw terminal) | Speaker, through a 2-pin plug | Red / black, about 20 cm |

Find GPIO5-7 by the labels on the S3 Pro's pin header. Leave the amp's GAIN and SD pins
unconnected: that gives 9 dB gain and the average of left and right, which is what the usermod sends.

Everything is on the fixed side of the bearing, so the slip ring isn't involved.

## Power

At full volume a 4 Ω 3 W speaker can pull about 0.75 A from 5 V in peaks. With the LEDs capped at 0.7 A and the
ESP32 at about 0.1-0.35 A, the worst case is about 1.8 A, under the charger module's 2.1 A. The default volume (70 %)
is about half the peak power. If the light flickers or the ESP32 resets on loud sounds, turn the volume down.

## Sound files

Format: WAV, plain PCM, 8 or 16 bit, mono or stereo, 8-48 kHz. 16 bit mono at 22,050 Hz is a good choice. Convert
anything else with [ffmpeg](https://ffmpeg.org):

```
ffmpeg -i cheers.mp3 -ac 1 -ar 22050 -sample_fmt s16 pull1.wav
```

Names: `pull1.wav`, `pull2.wav` ... up to 20, numbered without gaps (a missing `pull2.wav` hides `pull3.wav`). The
same for `close1.wav` ... Leave out the close files for silence at the end of a pour.

Space: the 16 MB build in [ESP32 setup](10-esp32-setup.md) leaves about 10 MB for files, shared with the presets and
settings. At 22 kHz 16 bit mono (44 kB a second) that's nearly 4 minutes of sound in all, and about 5 minutes at
16 kHz. Short sounds still feel best for a pull: one to three seconds.

To upload:

1. Open `http://<tower address>/edit` in a browser (the address is the one from [ESP32 setup](10-esp32-setup.md#3-wi-fi)).
2. Choose the file and press **Upload**. Delete old ones from the list there.
3. The Info page shows how many pull and close sounds it found. The next pull uses them, no restart needed.

Starter sounds made for this project are in [`firmware/sounds`](../firmware/sounds): `pull1.wav` (a bottle-cap
"pssht"), `pull2.wav` (a glug) and `close1.wav` (a glass clink). Replace them with your own.

## Wi-Fi speaker on a Raspberry Pi

The same sounds can play on a Raspberry Pi on the Wi-Fi, through its own speaker (3.5 mm, HDMI, USB or Bluetooth),
for example when the column speaker has stopped working and the tower shouldn't be opened. The tower sends each
sound as a small UDP message, the Pi fetches the WAV from the tower and plays it, with the volume following the
lever. Setup and settings (`piSound`, `piHost`, `piPort`, `localAmp`): [`firmware/pi-speaker`](../firmware/pi-speaker/README.md).

## Usermod settings

Under **Config → Usermods → TapPour**, next to the tap sensor settings in [ESP32 setup](10-esp32-setup.md#usermod-settings-config--usermods--tappour):

| Setting | Default | What it does |
|---|---|---|
| `sound` | on | All sounds on or off. |
| `volume` | 70 | 0-100 %. |
| `volFollow` | on | Pull sound volume follows how far the tap is open. Off plays every sound at `volume`. |
| `volMin` | 30 | With `volFollow`: percent of `volume` when the tap is barely open. |
| `soundGap` | 3000 | Milliseconds after a pull sound before another pull can start one. |
| `closeSound` | on | Play a `close` sound when the pour ends. |
| `bclkPin` / `lrcPin` / `doutPin` | 5 / 6 / 7 | The amp's BCLK, LRC and DIN. Reboot after changing them. |
| `localAmp` | on | The amp in the column. Off = sounds play on the [Pi](../firmware/pi-speaker/README.md) only. Reboot after changing. |
| `piSound` / `piHost` / `piPort` | on / empty / 21330 | Also play on a Raspberry Pi; see [`firmware/pi-speaker`](../firmware/pi-speaker/README.md). |

## Troubleshooting

| Problem | Check |
|---|---|
| Info page says "no amplifier" | A pin is taken by something else (LEDs, sensor) or set to −1. Check the three pins and reboot. |
| Info page shows 0 sounds | The files aren't named `pull1.wav` ... or are in a folder. They must be at the top level. |
| Silent, but sounds are found | The file isn't plain PCM WAV (convert it as above), or a wire from GPIO5-7 is off. |
| Crackles or gaps | Usually a weak 5 V supply. Turn the volume down, and check the 22 AWG wires to the amp. |
| Buzz with the tap closed | The amp's GND isn't at the same point as the ESP32's. Run both from the same GND wire. |

## Testing the speaker and volume

On the stats page, open the drinking games editor and use **Test the speaker**: pick any WAV on the tower (or Beep) and press Play. Or `curl -d action=play -d file=/startup.wav http://<tower>/api/pours`.

The test plays at the set volume without the tap's volume follow. To make it louder:

1. Config → Usermods → TapPour → **volume** 100 (default 70; the scale is squared, so 70 is about half the signal).
   **volMin** sets how quiet the pull sound starts with the tap barely open.
2. The starter WAVs are normalised to full scale; make your own loud too (normalise to about -0.5 dB).
3. Hardware: the MAX98357A's **GAIN** pin. Unconnected is 9 dB, a wire to GND is 12 dB, and 100 kΩ to GND is 15 dB
   (the loudest). The amp is also louder on a full battery than an empty one.
