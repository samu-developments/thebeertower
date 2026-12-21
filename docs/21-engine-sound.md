# Engine sound on the tap

Pull the tap lever and the tower revs like a car. The lever is the throttle: pull a little and it idles up, pull
hard and it screams to the rev limiter, let go and it falls back to idle with a few exhaust crackles. A few
seconds after the tap closes, the engine switches off.

Nothing is a recording. The sound is made live from a model of the engine, so it follows the lever smoothly at
any position and never sounds like a loop. It plays on the column speaker (made on the ESP32) and on the
Raspberry Pi Wi-Fi speaker (made on the Pi), with the same model on both.

Sample clips (made by the same code, `python3 firmware/pi-speaker/engine.py --demo out.wav`): the project's
`engine-sound/` folder holds a rev demo and an ordinary pour for each engine.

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
   real firing order. The pulse is stronger with more load (throttle), and varies a little from cycle to cycle
   and cylinder to cylinder. That variation is what makes an idle lumpy and alive instead of a buzz.
3. **Exhaust pipes.** Each pulse runs down a pipe and part of it bounces back off the open end, inverted and
   duller (a delay line with a filter in the loop). The pipe's length sets the notes it rings at. A V8's two banks
   each get uneven pulses into their own pipe, which is where the burble comes from.
4. **Muffler and tailpipe.** A low-pass filter that opens up with load (muffled when cruising, raw when pulling
   hard), then one more pipe resonance.
5. **Intake roar.** Noise shaped by the intake strokes, louder with throttle.
6. **Valve train.** A little high ticking noise that rises with rpm.
7. **Engine behaviour.** The rpm climbs like an engine with a flywheel (fast at first, slower near the target,
   less torque near the top) and falls back more slowly. The idle hunts slightly. Pulled all the way, it bounces
   on the rev limiter (the fuel is cut and comes back), then after a moment eases off just below it, so a long
   pour doesn't buzz on the limiter the whole time. Let go at high revs and the overrun pops and crackles. Starting
   from off, a starter motor cranks for 0.3 s first.
8. **Loudness.** Soft saturation, louder with load and rpm: idle is about a third as loud as full revs.

## Where it runs

- **Column speaker:** `firmware/usermods/tap_pour/engine_synth.h`, run in the speaker task at 22050 Hz. On a PC
  it makes sound about 300 times faster than real time, so it uses only a small part of the ESP32-S3. Other sounds
  (drinking games, low-beer, beeps) are mixed on top while it runs.
- **Raspberry Pi:** `firmware/pi-speaker/engine.py` (numpy + scipy), at 32000 Hz. About 20 times faster than real
  time on a PC. A Pi 3, 4 or 5 or a Zero 2 W should keep up; on an old single-core Pi Zero, use
  `--engine-rate 22050`. Without numpy and scipy the Pi plays the WAVs as before.
- The tower sends the lever to the Pi up to 25 times a second, as `{"lever":57,"e":"v8"}`. The `e` is the tower's
  `engine` setting, so the Pi plays the same engine as the column.

## Settings (Config → Usermods → TapPour)

| Setting | Default | What it does |
|---|---|---|
| `engine` | `v8` | `v8`, `i4`, `i6`, `flat6`, or `off` for the pull/close WAVs. |
| `engineIdle` | 4 | Seconds it idles after the tap closes, before it switches off. |
| `engineCrank` | on | Starter-motor crank when it starts from off. |
| `engineGain` | 100 | Engine loudness in % next to the other sounds (up to 200). `volume` still sets the overall level. |

`volFollow`/`volMin` don't apply to the engine: its loudness already follows the lever. The lever must be
calibrated (stats page → Sensors) so that fully open reads 100 %, or the engine won't reach the top revs.

On the Pi, `--engine-gain`, `--engine-idle`, `--no-crank` and `--engine-rate` do the same for the Pi's engine.
`--engine off` on the Pi plays the WAVs whatever the tower says.

## Try it without the tower

```
cd firmware/pi-speaker
python3 engine.py                                   # lists the engines
python3 engine.py --demo revs.wav --preset v8       # start, blips, a held pull, limiter, crackles, idle, off
python3 engine.py --demo pour.wav --pour            # an ordinary pour: pull fully, hold, close
python3 tower_sound.py --test engine                # on the Pi: the rev demo, live, out of its speaker
```

## Tuning

Each engine is one entry in `PRESETS` (Python) and `PRESETS[]` (C++); keep the two the same. The useful knobs:

| Field | Effect |
|---|---|
| `idle`, `limiter` | Idle rpm and where the limiter cuts in. |
| `pipes_m` / `pipe` | Exhaust pipe lengths (m): longer = deeper notes. Two different lengths give more character. |
| `muffler_hz` / `mufDark`, `mufBright` | Muffler low-pass when cruising and when pulling hard: lower = more muffled. |
| `lope` | Cycle-to-cycle variation at idle: higher = lumpier, like a big cam. |
| `intake`, `mech` | Intake roar and valve ticking levels. |
| `rise`, `fall`, `max_accel`, `max_decel` | How fast the revs climb and fall. |
| `crackle` | Overrun pops when the lever is let go (0 = none). |
| `drive`, `gain` | Saturation and overall level. |
