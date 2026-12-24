# Engine sound on the tap

Pull the tap lever and the tower revs like a car. The lever is the throttle: pull a little and it idles up, pull it
all the way and it hits the rev limiter, let go and the revs fall with a few exhaust crackles. When the tap closes, the
engine cuts out at once and the closing sound (`close1.wav`, `close2.wav` ...) plays.

Nothing is a recording. The sound is made live on the ESP32 from a model of the engine, so it follows the lever at any
position. It plays on the column speaker.

Sample clips are in the project's `engine-sound/` folder: `revs_*` is blips, a held half pull and a full pull;
`pour_*` is one ordinary pour with the closing sound at the end.

## Engines

| `engine` | Sounds like |
|---|---|
| `v8` (default) | Muscle car: cross-plane V8, firing order 1-8-4-3-6-5-7-2, dual exhaust. Lumpy idle, deep burble. |
| `i4` | Hot hatch: inline-4 with a 4-2-1 header. Raspy, high-revving, more intake noise. |
| `i6` | Straight-6 sports saloon. Smooth, creamy. |
| `flat6` | Rear-engined sports car flat-6. Short pipes, revs to 8400, the brightest of the four. |
| `off` | No engine: the pull and close WAVs play as before. |

## How it's made

This follows the way driving games and simulators make engine sound from physics ("procedural" or "physically
informed" engine synthesis). The sources it's based on:

- Baldwin, Brunton, Rizzo, "Physically informed car engine sound synthesis for virtual and augmented
  environments" (2015): pulses from each cylinder, pipes as delay lines, muffler and intake.
- [enginesound](https://github.com/DasEtwas/enginesound) (Rust, open source): a generator built on that paper,
  with cylinders, intake/exhaust pipes and resonance damping.
- [Procedural engine audio](https://gamedev.net/forums/topic/713424-procedural-engine-audio/5453166) (gamedev.net
  thread): most of an engine's sound is the sudden release of exhaust gas; quick firing plus echoes blends into a
  roar; low-pass filtering stands in for the body and exhaust.
- [Car engine approximation in Max](https://designingsound.org/2014/07/car-engine-approximation-in-max/)
  (Designing Sound): every part of the sound (pulse rate, shape, loudness) moves with the rpm together.
- [Model engine noise](https://de.mathworks.com/help/audio/ug/model-engine-noise.html) (MathWorks): smooth the rpm
  so the sound ramps up like a real engine instead of jumping.

What the model does, step by step:

1. **Crankshaft.** It turns at the current rpm. In a 4-stroke engine each cylinder fires once every two turns.
2. **Exhaust pulses.** Each cylinder lets out a sharp pressure pulse when its exhaust valve opens, in the engine's
   real firing order, a little different from cylinder to cylinder and from cycle to cycle.
3. **Breath noise.** Noise that rides on the pulses, so it's part of the note and not a hiss on top.
4. **Exhaust pipes.** Part of each pulse bounces back off the pipe's open end, inverted and duller (a delay line with a
   filter in the loop). The length sets the notes it rings at. A V8's two banks each get uneven pulses into their
   own pipe, which is where the burble comes from.
5. **Muffler, rasp and tailpipe.** A low-pass filter and a resonance that open with the throttle, then one more pipe.
6. **Engine behaviour.** The rpm climbs and falls like an engine with a flywheel and is never perfectly steady. Pulled
   all the way, it bounces on the rev limiter about 8 times a second for a second or so, then holds just below it, so a
   long pour doesn't stutter the whole time. Let go at high revs and it crackles.
7. **Small speaker.** A 40 mm speaker gives almost nothing below about 250 Hz. The sound is saturated first and the
   lows are cut after, so the overtones of the low notes stay and it still sounds deep.

## Where it runs

`firmware/usermods/tap_pour/engine_synth.h`, in the speaker task at 22050 Hz. Other sounds (games, beeps) are mixed on top
while the tap is open.

The Raspberry Pi speaker isn't used any more. Its engine (`firmware/pi-speaker/engine.py`) is the first version of this
model and hasn't had the changes above.

## Settings (Config → Usermods → TapPour)

| Setting | Default | What it does |
|---|---|---|
| `engine` | `v8` | `v8`, `i4`, `i6`, `flat6`, or `off` for the pull and close WAVs. |
| `engineGain` | 100 | Engine loudness in % next to the other sounds (up to 200). `volume` sets the overall level. |
| `closeSound` | on | Play a closing sound when the tap closes. |

`volFollow`/`volMin` don't apply to the engine: its loudness already follows the lever. Calibrate the lever (stats page →
Sensors) so that fully open reads 100 %, or the engine won't reach the top revs.

## Lights

While the engine runs, the whole tower (halo, uplight and logos) flashes with it. The colour follows the lever: green
barely open, yellow half open, red fully open. The light gets stronger with the revs and flashes about 2 times a second
at idle and 5-6 times at full revs. A real engine fires 50-400 times a second, which would look like steady light.
On the rev limiter the light stutters with the sound. When the tap closes, the normal lights come back at once.

| Setting | Default | What it does |
|---|---|---|
| `engineLight` | on | The lights rev along. Off = the pour preset, as before. |
| `engineFlash` | 80 | How much the light drops between flashes, in %. 0 = steady colour without flashing. |

Flashing light, red above all, can trigger seizures in people with photosensitive epilepsy. Set `engineFlash` to 0 if
a guest is sensitive to it. The flashes are kept just under WLED's current limit (700 mA), because the limiter would
otherwise even them out. The lights only rev when `engine` is on and the column's amplifier is running.

## Try it on a PC

```
g++ -O2 -o /tmp/engine tools/engine-sound/render.cpp
/tmp/engine v8 revs revs.wav
/tmp/engine v8 pour pour.wav
```

This uses the same code as the tower.

## Tuning

Each engine is one entry in `PRESETS[]` in `engine_synth.h`:

| Field | Effect |
|---|---|
| `idle`, `limiter` | Idle rpm and where the limiter cuts in. |
| `pipe`, `tail` | Pipe lengths (m): longer = deeper notes. Two different `pipe` lengths give more character. |
| `mufDark`, `mufBright` | Muffler low-pass with the throttle closed and open: lower = more muffled. |
| `biteHz`, `bite` | Where the rasp sits and how strong it is. |
| `pulse` | How fast each pulse dies away: shorter = sharper and brighter. |
| `lope`, `cylSpread` | Variation from cycle to cycle and between cylinders: higher = lumpier. |
| `breath` | Noise in the exhaust. Too much sounds like hiss. |
| `rise`, `fall`, `maxAccel`, `maxDecel` | How fast the revs climb and fall. |
| `crackle` | Pops when the lever is let go (0 = none). |
| `drive`, `gain` | Saturation and overall level. |
