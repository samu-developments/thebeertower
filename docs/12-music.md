# 12. Music mode (microphone)

A small microphone in the column lets the uplight ring move to music in the room. It uses WLED's own
[AudioReactive](https://kno.wled.ge/advanced/audio-reactive/) usermod, which ships with WLED and is built in next to
`tap_pour`. Made by `beer_tower_base.FCMacro` (the mic hole and flat spot in the column) and the build settings in
[ESP32 setup](10-esp32-setup.md#1-build-the-firmware).

**Prints:** nothing extra. The hole is part of `column_body`.
**Buy:** an INMP441 I2S microphone module. See [AliExpress parts](aliexpress-parts.md#sound).

## How it works

- The INMP441 is a digital (I2S) microphone, so it needs no amplifier or analog wiring and picks up little noise
  from the LEDs. The ESP32-S3 has two I2S ports: one plays the sounds to the amp, the other reads the microphone.
- AudioReactive listens all the time and passes the volume and frequencies to the audio-reactive effects in WLED.
  Those are the effects marked with a ♪ (volume) or ♫ (frequency) in the effect list.
- The tap still wins. When the tap opens, `tap_pour` switches to the pour preset, and when the pour ends it goes back
  to whatever ran before. So if a music effect is running, the music comes back after each pour.
- The mic also hears the tower's own pull sound. That doesn't matter, since the pour preset is showing then.

## Where it goes

- The hole is Ø2 mm through the column wall at the waist (82 mm up, `MIC_Z`), over the lobe opposite the speaker
  (`MIC_ANGLE` 120°). That keeps it as far from the speaker as possible, and it's only a quarter turn from the ESP32.
- Inside, the wall has a 16 × 18 mm flat spot round the hole (`MIC_FLAT_W/H`), so the module sits flat on the curved
  bore.
- The module goes on the flat spot with a ring of double-sided foam tape (a 3 mm hole cut in the middle). The foam
  seals the mic to the hole, so it hears the room rather than the inside of the column. Find the tiny sound hole on
  the module (in the board, under the microphone chip) and line it up with the hole in the wall.
- The hole lets a little air out of the speaker's back box. At 2 mm, and covered by the module, that makes no
  audible difference.

## Wiring

| From | To | Wire |
|---|---|---|
| ESP32 3V3 | Mic VDD | Thin, about 15 cm (never 5 V) |
| ESP32 GND | Mic GND and mic L/R | Thin. L/R to GND makes it the left channel, which AudioReactive reads. |
| ESP32 GPIO15 | Mic SCK | Thin |
| ESP32 GPIO16 | Mic WS | Thin |
| ESP32 GPIO17 | Mic SD | Thin |

A 6-core ribbon or 5 strands of thin wire, about 15 cm, reaches from the wall to the ESP32 on the post. The mic is on
the column wall, so put a 5-pin plug in the lead like the speaker's, or solder it before the column goes on.

## Settings

The `beer_tower_s3` build sets the microphone type and pins and turns AudioReactive on, so it should work straight
away. Check under **Config → Usermods → AudioReactive**:

| Setting | Value | Why |
|---|---|---|
| Enabled | On | |
| Digitalmic type | Generic I2S | The INMP441. |
| I2S SD / WS / SCK | 17 / 16 / 15 | The mic pins above. MCLK stays unused (−1). |
| AGC | Normal | Automatic gain, so it works at a quiet party and a loud one. |
| Squelch | 10 | Raise it if the light twitches with no music playing. |
| Gain | 60 | Raise it if the light hardly reacts. |

The **Info** page shows the sound level live, which is the quickest check that the mic works.

## Presets

Make a **Preset 3, "Music"** on the main page: pick an audio-reactive effect that suits 12 LEDs in a ring for the
uplight segment (the logos can pulse along on their own segment), for example
**Gravcenter**, **Puddlepeak** or **Ripple Peak**, with an amber or party palette. Switch to it from the app when the
music starts. To have the tower always follow the music when nobody is pouring, set it as the boot preset instead of
"Idle".

## Troubleshooting

| Problem | Check |
|---|---|
| Info page shows no sound level | SD and WS swapped, L/R not on GND, or the mic on 5 V instead of 3V3. |
| Reacts only to very loud sound | The sound hole isn't lined up with the wall hole, or the foam ring is blocking it. Raise Gain. |
| Light twitches in silence | Raise Squelch. |
| Pull sounds stop working | Both I2S ports are taken. Don't add a second I2S device. |
