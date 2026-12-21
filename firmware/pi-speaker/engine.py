#!/usr/bin/env python3
"""Car engine sound for the beer tower: revs follow the tap lever, made live on the Raspberry Pi.

Nothing is a recording: the sound is built from the engine's working, the way game and simulator engines do it
(physically informed synthesis, after Baldwin et al., "Physically informed car engine sound synthesis",
and the open-source `enginesound` generator):

  1. A crankshaft turns at the current rpm. Each cylinder opens its exhaust valve once every two turns
     (4-stroke), in the engine's real firing order, and lets out a sharp pressure pulse. How hard each pulse is
     depends on the engine load (how far the "throttle" is open) and varies a little from cycle to cycle, which
     is what makes an idle sound lumpy and alive instead of buzzing.
  2. The pulses run into exhaust pipes. Each pipe is a delay line that reflects the pulse back off its open end
     (a comb filter), so it rings at the pipe's own notes. A V8 has two banks with their own pipes and uneven
     pulses in each bank: that is the burble.
  3. A muffler (low-pass filter) that opens up with load, and a tailpipe resonance.
  4. Intake roar: noise shaped by the intake strokes, louder with throttle.
  5. Small extras: valve-train ticks, idle hunting, a rev limiter that bounces when the lever is pulled all the
     way, crackles and pops when the lever is let go at high revs, and a starter crank when the engine starts.

The rpm doesn't jump to the lever: it climbs like an engine with a flywheel (fast at first, slower near the
target) and falls back more slowly.

Needs numpy and scipy (sudo apt install python3-numpy python3-scipy).

Try it without a tower:
  python3 engine.py --demo demo.wav               # a scripted pull: start, blips, limiter, crackles, idle, off
  python3 engine.py --demo demo.wav --preset i4   # other engines: v8 (default), i4, i6, flat6
  python3 engine.py --play                        # the same demo, out of the speaker (aplay)

The tower's own speaker runs the same model in C++: firmware/usermods/tap_pour/engine_synth.h. Keep the two in step.
"""

import argparse
import math
import subprocess
import sys
import threading
import time
import wave

import numpy as np
from scipy.signal import butter, lfilter, lfilter_zi

SPEED_OF_SOUND = 343.0

# slot_bank: which exhaust bank each cylinder lets into, in firing order.
PRESETS = {
    "v8": dict(
        label="V8 muscle car (cross-plane, firing order 1-8-4-3-6-5-7-2, dual exhaust)",
        cyl=8, slot_bank=[0, 1, 1, 0, 1, 0, 0, 1],
        idle=720, limiter=6400, pipes_m=[0.95, 1.12], pipe_g=-0.6, tail_m=2.6, tail_g=-0.35,
        muffler_hz=(380, 1700), pulse=0.20, lope=0.30, cyl_spread=0.07, intake=0.18, mech=0.035,
        rise=6.5, fall=2.6, max_accel=11000, max_decel=6000, crackle=1.0, drive=1.8, gain=0.9,
    ),
    "i4": dict(
        label="Inline-4 hot hatch (1-3-4-2, 4-2-1 header)",
        cyl=4, slot_bank=[0, 1, 0, 1],
        idle=880, limiter=7300, pipes_m=[0.75, 0.80], pipe_g=-0.55, tail_m=2.2, tail_g=-0.4,
        muffler_hz=(650, 2800), pulse=0.16, lope=0.12, cyl_spread=0.05, intake=0.32, mech=0.05,
        rise=8.0, fall=3.2, max_accel=15000, max_decel=7000, crackle=0.8, drive=2.2, gain=0.85,
    ),
    "i6": dict(
        label="Straight-6 sports saloon (1-5-3-6-2-4, two 3-into-1 headers)",
        cyl=6, slot_bank=[0, 1, 0, 1, 0, 1],
        idle=800, limiter=7000, pipes_m=[0.85, 0.85], pipe_g=-0.5, tail_m=2.4, tail_g=-0.35,
        muffler_hz=(550, 2600), pulse=0.17, lope=0.10, cyl_spread=0.04, intake=0.25, mech=0.04,
        rise=7.0, fall=2.9, max_accel=13000, max_decel=6500, crackle=0.6, drive=2.0, gain=0.85,
    ),
    "flat6": dict(
        label="Flat-6 rear-engine sports car (1-6-2-4-3-5, two banks)",
        cyl=6, slot_bank=[0, 1, 0, 1, 0, 1],
        idle=900, limiter=8400, pipes_m=[0.55, 0.62], pipe_g=-0.6, tail_m=1.6, tail_g=-0.45,
        muffler_hz=(800, 3600), pulse=0.15, lope=0.10, cyl_spread=0.05, intake=0.38, mech=0.06,
        rise=8.5, fall=3.4, max_accel=16000, max_decel=7500, crackle=0.7, drive=2.4, gain=0.8,
    ),
}


class Filter:
    """An lfilter that keeps its state from block to block."""

    def __init__(self, b, a):
        self.b, self.a = np.asarray(b, float), np.asarray(a, float)
        self.zi = lfilter_zi(self.b, self.a) * 0.0

    def __call__(self, x):
        y, self.zi = lfilter(self.b, self.a, x, zi=self.zi)
        return y


def pipe(length_m, g, rate, damp=0.35):
    """A pipe with an open end: the pulse comes back after 2L/c, inverted and duller (comb with a low-pass in the loop)."""
    d = max(2, int(round(2.0 * length_m / SPEED_OF_SOUND * rate)))
    a = np.zeros(d + 1)
    a[0], a[1], a[d] = 1.0, -damp, -g * (1.0 - damp)
    return Filter([1.0, -damp], a)


class Engine:
    """Makes the engine sound one block at a time. Set .lever (0..1) from any thread; call .block()."""

    def __init__(self, preset="v8", rate=32000, seed=1):
        p = PRESETS[preset]
        self.p, self.rate = p, rate
        self.rng = np.random.default_rng(seed)
        n = p["cyl"]
        self.n = n
        self.offsets = np.arange(n) / n + self.rng.normal(0, 0.003, n)  # tiny timing differences per cylinder
        self.cyl_gain = 1.0 + self.rng.normal(0, p["cyl_spread"], n)
        self.banks = np.array(p["slot_bank"])
        self.jitter = self.rng.normal(0, 1, (n, 97))                     # per-cycle combustion variation
        self.bank_pipes = [pipe(L, p["pipe_g"], rate) for L in p["pipes_m"]]
        self.tail = pipe(p["tail_m"], p["tail_g"], rate, damp=0.5)
        nyq = rate / 2
        self.muf_dark = Filter(*butter(2, p["muffler_hz"][0] / nyq))
        self.muf_bright = Filter(*butter(2, p["muffler_hz"][1] / nyq))
        self.hp = Filter(*butter(2, 35 / nyq, "high"))
        self.intake_bp = Filter(*butter(2, [300 / nyq, 1900 / nyq], "band"))
        self.intake_env = Filter(*butter(1, 40 / nyq))
        self.mech_hp = Filter(*butter(2, 3200 / nyq, "high"))
        self.starter = Filter(*butter(2, [120 / nyq, 900 / nyq], "band"))
        # state
        self.lever = 0.0
        self.lever_s = 0.0
        self.rpm = 0.0
        self.theta = 0.0                # crank angle in engine cycles (1 = two turns)
        self.load = 0.0
        self.amp = 0.0
        self.cut = False                # rev limiter cutting the fuel
        self.state = "off"              # off, crank, run, stop
        self.state_t = 0.0
        self.crank_s = 0.3
        self.pops_left = 0.0
        self.prev_throttle = 0.0
        self.flare = 0.0
        self.on_limiter = 0.0           # seconds bouncing on the limiter in a row
        self.fire = 0.0
        self.master = 0.0
        self.t = 0.0

    # ----- control -----
    def start(self, crank=True):
        if self.state in ("crank", "run"):
            return
        self.state, self.state_t = ("crank" if crank else "run"), 0.0
        if not crank:
            self.rpm = max(self.rpm, self.p["idle"])

    def stop(self):
        if self.state in ("crank", "run"):
            self.state, self.state_t = "stop", 0.0

    @property
    def silent(self):
        return self.state == "off" and self.master < 1e-4

    # ----- engine mechanics, once per block -----
    def _step(self, dt):
        p = self.p
        self.state_t += dt
        self.t += dt
        self.lever_s += (min(1.0, max(0.0, self.lever)) - self.lever_s) * min(1.0, dt * 30)
        throttle = self.lever_s ** 0.85
        idle = p["idle"] * (1 + 0.02 * math.sin(2 * math.pi * 0.6 * self.t) + 0.012 * math.sin(2 * math.pi * 1.7 * self.t))
        fire = 1.0
        if self.state == "crank":
            target, throttle, fire = 230.0, 0.0, 0.0
            self.rpm += (target - self.rpm) * min(1.0, dt * 12)
            if self.state_t >= self.crank_s:
                self.state, self.state_t = "run", 0.0
                self.flare = 1.0
        elif self.state == "stop":
            target, throttle, fire = 0.0, 0.0, 0.0
            self.rpm = max(0.0, self.rpm - (900 + self.rpm * 1.6) * dt)
            if self.rpm < 60:
                self.state, self.state_t = "off", 0.0
        elif self.state == "off":
            self.rpm, target, fire, throttle = 0.0, 0.0, 0.0, 0.0
        if self.state == "run":
            flare = self.flare
            if flare > 0:                                      # catch: a short rev flare after the start
                throttle = max(throttle, 0.35 * flare)
                self.flare = max(0.0, flare - dt / 0.6)
            top = p["limiter"] + 600
            target = idle + throttle * (top - idle)
            # Held flat out: bounce off the limiter for a moment, then ease off just below it, like a driver
            # would, so a long pour doesn't buzz on the limiter the whole time.
            if self.on_limiter > 1.3:
                target = min(target, p["limiter"] - 350)
                if throttle < 0.8:
                    self.on_limiter = 0.0
            elif target > p["limiter"]:
                self.on_limiter += dt
            else:
                self.on_limiter = 0.0
            if target > self.rpm:
                # torque falls off near the top, like a real engine pulling to the limiter
                torque = 0.65 + 0.35 * math.sin(math.pi * min(1.0, self.rpm / top))
                self.rpm += min((target - self.rpm) * p["rise"], p["max_accel"] * torque) * dt
            else:
                self.rpm += max((target - self.rpm) * p["fall"], -p["max_decel"]) * dt
            if self.rpm >= p["limiter"]:
                self.cut = True
            elif self.cut and self.rpm < p["limiter"] - 220:
                self.cut = False
            if self.cut:
                self.rpm -= p["max_decel"] * 0.9 * dt
                fire = 0.1
            # lift off at high revs: overrun crackles for a moment
            if self.prev_throttle - throttle > 0.25 * dt * 8 and self.rpm > 2800 and self.prev_throttle > 0.4:
                self.pops_left = max(self.pops_left, 0.5 + 0.8 * self.rng.random())
            self.pops_left = max(0.0, self.pops_left - dt)
            pulling = max(0.0, (target - self.rpm) / 2500.0)
            load = 0.12 + 0.6 * throttle + 0.5 * min(1.0, pulling)
            if throttle < 0.05 and self.rpm > idle * 1.3:
                load = 0.08                                    # engine braking: thin, popping overrun
            self.load += (min(1.0, load) * fire - self.load) * min(1.0, dt * 18)
        else:
            self.load += (0.04 * (self.state == "crank") - self.load) * min(1.0, dt * 18)
        self.prev_throttle = throttle
        self.fire = fire
        want_master = 0.0 if self.state == "off" else 1.0
        if self.state == "stop":
            want_master = min(1.0, self.rpm / 400.0)
        self.master += (want_master - self.master) * min(1.0, dt * 10)
        return throttle

    # ----- sound, once per block -----
    def block(self, n):
        p, rate = self.p, self.rate
        dt = n / rate
        rpm0, load0, master0 = self.rpm, self.load, self.master
        throttle = self._step(dt)
        rpm1, load1, master1 = self.rpm, self.load, self.master
        ramp = (np.arange(n) + 1) / n
        rpm = rpm0 + (rpm1 - rpm0) * ramp
        load = load0 + (load1 - load0) * ramp
        master = master0 + (master1 - master0) * ramp
        cyc = np.maximum(rpm, 1e-3) / 120.0                                  # engine cycles per second
        theta = self.theta + np.cumsum(cyc) / rate
        self.theta = float(theta[-1]) % 997.0
        rnorm = min(1.0, max(0.0, (rpm1 - p["idle"]) / (p["limiter"] - p["idle"])))

        # 1. exhaust pulses
        period = 1.0 / cyc                                                   # seconds per cycle
        dur = np.clip(p["pulse"] * period, 0.0014, 0.009)                    # blowdown length
        lope = p["lope"] * (1.0 - 0.8 * rnorm) * (0.4 + 0.6 * (1.0 - self.load))
        level = (0.1 + 0.9 * load) * (0.4 + 0.6 * min(1.0, rpm1 / max(1.0, p["limiter"])))
        banks = [np.zeros(n) for _ in self.bank_pipes]
        for i in range(self.n):
            ph = theta - self.offsets[i]
            k = np.floor(ph)
            x = ph - k
            u = x * period / dur
            # sharp raised-cosine rise, then a fast decay, then a small suck-back
            r = np.clip(u / 0.15, 0.0, 1.0)
            env = np.where(u < 0.15, r * r * (3.0 - 2.0 * r),
                           np.where(u < 2.2, np.exp(-(u - 0.15) * 2.6) - 0.18 * np.sin(np.pi * np.clip((u - 0.6) / 1.6, 0, 1)), 0.0))
            jit = self.jitter[i, (k.astype(np.int64) % 97)]
            a = level * self.cyl_gain[i] * np.maximum(0.2, 1.0 + lope * jit)
            if self.fire < 1.0:                                                # limiter / shut off: misses
                miss = (self.jitter[i, ((k.astype(np.int64) + 31) % 97)] > -0.6 + 1.6 * self.fire)
                a = a * np.where(miss, 0.08, 1.0)
            banks[self.banks[i] % len(banks)] += env * a

        # crackles: short noise bursts into the exhaust while lifting off
        if self.pops_left > 0 and p["crackle"] > 0:
            count = self.rng.poisson(p["crackle"] * 18 * dt * min(1.0, self.pops_left * 2))
            for _ in range(count):
                at = int(self.rng.integers(0, n))
                L = int(rate * self.rng.uniform(0.002, 0.006))
                burst = self.rng.normal(0, 1, L) * np.exp(-np.arange(L) / (L / 4)) * self.rng.uniform(0.6, 1.6)
                b = banks[int(self.rng.integers(0, len(banks)))]
                end = min(n, at + L)
                b[at:end] += burst[: end - at]

        # 2. pipes, 3. muffler + tailpipe
        ex = sum(f(b) for f, b in zip(self.bank_pipes, banks))
        bright = min(1.0, 0.15 + 0.85 * self.load)
        ex = self.muf_dark(ex) * (1.0 - bright) + self.muf_bright(ex) * bright
        ex = self.tail(ex) * 2.2

        # 4. intake roar: noise shaped by the intake strokes
        ip = theta * self.n + 0.5
        intake_puls = np.maximum(0.0, np.sin(2 * np.pi * ip)) ** 2
        noise = self.rng.normal(0, 1, n)
        intake = self.intake_bp(noise) * self.intake_env(intake_puls) * p["intake"] * (0.05 + throttle) * (0.15 + rnorm)
        # 5. valve train
        mech = self.mech_hp(self.rng.normal(0, 1, n)) * p["mech"] * (0.15 + rnorm) * (self.state == "run")

        out = ex + intake * 2.0 + mech
        if self.state == "crank":                                            # starter motor whine
            t = self.t - dt + np.arange(n) / rate
            whine = np.sign(np.sin(2 * np.pi * (160 + 25 * np.sin(2 * np.pi * 4 * t)) * t)) * 0.06
            out = out + self.starter(whine + 0.02 * noise) * 1.5
        out = self.hp(out)
        d = p["drive"]
        out = np.tanh(out * d) / math.tanh(d) * p["gain"] * master
        return out


# ---------- live output ----------
class LiveEngine:
    """Runs an Engine into aplay while it makes sound; WAVs and beeps can be mixed in on top."""

    def __init__(self, preset="v8", rate=32000, device="", gain=1.0, idle_after=4.0, crank=True, log=print):
        self.preset, self.rate, self.device, self.gain = preset, rate, device, gain
        self.idle_after, self.crank, self.log = idle_after, crank, log
        self.engine = Engine(preset, rate)
        self.vol = 70
        self.lock = threading.Lock()
        self.overlays = []              # [samples float -1..1 at self.rate, position, gain]
        self.thread = None
        self.closed_at = None           # monotonic time the lever went back to 0
        self.wanted = False

    @property
    def running(self):
        return self.thread is not None and self.thread.is_alive()

    def lever(self, v):
        """v 0..1. Above 0 starts the engine (if needed) and revs it; 0 lets it idle, then switch off."""
        v = max(0.0, min(1.0, float(v)))
        with self.lock:
            self.engine.lever = v
            if v > 0.005:
                self.closed_at = None
                self.wanted = True
                self.engine.start(self.crank)
            elif self.closed_at is None and self.wanted:
                self.closed_at = time.monotonic()
            wanted = self.wanted
        if wanted:
            self._ensure_thread()

    def wake(self):
        """The tap opened (pull sound): start the engine even before the first lever value."""
        with self.lock:
            self.wanted = True
            self.closed_at = None
            self.engine.start(self.crank)
        self._ensure_thread()

    def close(self):
        self.lever(0.0)

    def mix(self, rate, samples, gain):
        """Mixes a sound (mono int16 array or list) into the running stream. Returns False if not running."""
        if not self.running:
            return False
        s = np.asarray(samples, dtype=np.float32) / 32768.0
        if rate != self.rate and len(s) > 1:
            pos = np.arange(0, len(s) - 1, rate / self.rate)
            s = np.interp(pos, np.arange(len(s)), s).astype(np.float32)
        with self.lock:
            self.overlays.append([s, 0, gain])
        return True

    def _ensure_thread(self):
        if not self.running:
            self.thread = threading.Thread(target=self._run, daemon=True)
            self.thread.start()

    def _run(self):
        cmd = ["aplay", "-q", "-t", "raw", "-f", "S16_LE", "-c", "1", "-r", str(self.rate), "--buffer-time=80000"]
        if self.device:
            cmd += ["-D", self.device]
        try:
            proc = subprocess.Popen(cmd, stdin=subprocess.PIPE)
        except FileNotFoundError:
            self.log("aplay not found: sudo apt install alsa-utils")
            return
        self.log(f"engine on ({self.preset})")
        n = self.rate // 50                                                  # 20 ms blocks
        began, sent = time.monotonic(), 0
        try:
            while True:
                with self.lock:
                    if self.closed_at is not None and time.monotonic() - self.closed_at > self.idle_after:
                        self.engine.stop()
                        self.closed_at = None
                        self.wanted = False
                    out = self.engine.block(n)
                    v = self.vol / 100.0
                    out = out * (v * v * self.gain)
                    keep = []
                    for o in self.overlays:
                        s, at, g = o
                        part = s[at:at + n]
                        out[: len(part)] += part * g
                        o[1] += n
                        if o[1] < len(s):
                            keep.append(o)
                    self.overlays = keep
                    done = self.engine.silent and not self.overlays and not self.wanted
                pcm = (np.clip(out, -1.0, 1.0) * 32767).astype("<i2").tobytes()
                proc.stdin.write(pcm)
                sent += n
                ahead = sent / self.rate - (time.monotonic() - began)
                if ahead > 0.06:                                             # keep the lever's response quick
                    time.sleep(ahead - 0.06)
                if done:
                    break
            proc.stdin.close()
            proc.wait(timeout=2)
        except (BrokenPipeError, OSError, subprocess.TimeoutExpired):
            pass
        finally:
            if proc.poll() is None:
                proc.kill()
            self.log("engine off")


# ---------- demo ----------
DEMO = [  # (seconds, lever) points; linear in between
    (0.0, 0.0), (0.05, 0.12), (1.6, 0.12),            # pull a little: starter, catch, idle
    (1.75, 1.0), (1.95, 1.0), (2.1, 0.0),             # quick blip
    (3.2, 0.0), (3.35, 0.55), (4.6, 0.55), (4.8, 0.1),  # half pull, held
    (5.6, 0.1), (5.8, 1.0), (8.0, 1.0), (8.1, 0.0),   # full pull into the limiter, then let go: crackles
    (9.6, 0.0), (9.7, 0.7), (9.9, 0.0), (10.5, 0.0), (10.6, 0.8), (10.8, 0.0),  # two blips
    (12.0, 0.0),
]


POUR = [  # an ordinary pour: pull fully open, hold while the glass fills, ease off, close
    (0.0, 0.0), (0.35, 1.0), (6.0, 1.0), (6.6, 0.35), (7.4, 0.35), (7.6, 0.0), (8.0, 0.0),
]


def lever_at(t, script=None):
    script = script or DEMO
    for (t0, v0), (t1, v1) in zip(script, script[1:]):
        if t0 <= t <= t1:
            return v0 + (v1 - v0) * (t - t0) / max(1e-9, t1 - t0)
    return 0.0


def render_demo(preset, rate=32000, idle_after=2.5, block_ms=20, script=None):
    script = script or DEMO
    e = Engine(preset, rate)
    n = rate * block_ms // 1000
    out, t, closed = [], 0.0, None
    while True:
        v = lever_at(t, script)
        e.lever = v
        if v > 0.005:
            e.start(True)
            closed = None
        elif closed is None and e.state in ("run", "crank"):
            closed = t
        if closed is not None and t - closed > idle_after and t > script[-1][0]:
            e.stop()
        out.append(e.block(n))
        t += n / rate
        if (e.state == "off" and t > script[-1][0] and e.master < 1e-4) or t > 30:
            break
    out.append(np.zeros(rate // 4))
    return np.concatenate(out)


def write_wav(path, rate, s):
    pcm = (np.clip(s, -1, 1) * 32767).astype("<i2")
    with wave.open(path, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(rate)
        w.writeframes(pcm.tobytes())


def main():
    ap = argparse.ArgumentParser(description="Engine sound that follows the tap lever (demo / test).")
    ap.add_argument("--preset", default="v8", choices=sorted(PRESETS))
    ap.add_argument("--rate", type=int, default=32000)
    ap.add_argument("--demo", metavar="WAV", help="write the scripted demo to a WAV file")
    ap.add_argument("--play", action="store_true", help="play the scripted demo through aplay")
    ap.add_argument("--device", default="", help="ALSA device for --play")
    ap.add_argument("--pour", action="store_true", help="an ordinary pour (pull fully, hold, close) instead of the rev demo")
    args = ap.parse_args()
    if not (args.demo or args.play):
        for k, v in PRESETS.items():
            print(f"{k:6} {v['label']}")
        print("\n--demo out.wav or --play to hear one")
        return
    t0 = time.time()
    s = render_demo(args.preset, args.rate, script=POUR if args.pour else DEMO)
    took = time.time() - t0
    print(f"{args.preset}: {len(s) / args.rate:.1f} s of sound made in {took:.2f} s "
          f"({len(s) / args.rate / max(took, 1e-6):.0f}x real time)", file=sys.stderr)
    if args.demo:
        write_wav(args.demo, args.rate, s)
    if args.play:
        cmd = ["aplay", "-q", "-t", "raw", "-f", "S16_LE", "-c", "1", "-r", str(args.rate)]
        if args.device:
            cmd += ["-D", args.device]
        subprocess.run(cmd, input=(np.clip(s, -1, 1) * 32767).astype("<i2").tobytes())


if __name__ == "__main__":
    main()
