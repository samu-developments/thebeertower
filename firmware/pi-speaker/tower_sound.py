#!/usr/bin/env python3
"""Beer tower Wi-Fi speaker for a Raspberry Pi.

The tower's tap_pour usermod sends every sound it plays as a small UDP message (JSON, port 21330):

  {"play": "/pull1.wav", "vol": 70, "scale": 45}   play a WAV (fetched from the tower and cached)
  {"play": "#d880,600", "vol": 70, "scale": 100}    a generated tone: #t = beep, #d = ding (Hz, ms)
  {"scale": 80}                                     volume follows the tap lever while pouring
  {"lever": 57}                                     the lever's opening in % (0 = closed), for the engine sound
  {"hello": "WLED", "wavs": {"/pull1.wav": 45100}}  sent every minute: the WAVs on the tower

This script plays them through ALSA's `aplay`, so any speaker the Pi can play to works: the 3.5 mm jack,
HDMI, a USB speaker, or a Bluetooth speaker (through PipeWire or bluez-alsa). It answers each message with
{"pi": "<hostname>"} so the tower knows where the Pi is and shows it on its Info page.

A new sound cuts off the one playing, like on the tower. Volume works like the tower's speaker: vol % of
full, times scale % while pouring, squared so it feels even. --gain turns everything up or down on the Pi.

Engine mode (--engine v8, the default; --engine off for the plain WAVs): pulling the tap starts a car engine
made live on the Pi (engine.py) whose revs follow the lever, instead of the pull and close WAVs. Other sounds
(games, low beer, beeps) are mixed on top while it runs. Engine mode needs numpy and scipy; without them the
script says so and plays the WAVs as before.

Needs Python 3 and alsa-utils (aplay). Setup: firmware/pi-speaker/README.md.
"""

import argparse
import array
import json
import math
import os
import socket
import subprocess
import sys
import threading
import time
import urllib.request
import wave

HERE = os.path.dirname(os.path.abspath(__file__))


def log(*args):
    print(time.strftime("%H:%M:%S"), *args, flush=True)


class Sounds:
    """Finds a WAV: your own folder first, then the copy fetched from the tower, then the starter sounds."""

    def __init__(self, own_dir, cache_dir, bundled_dir):
        self.own_dir, self.cache_dir, self.bundled_dir = own_dir, cache_dir, bundled_dir
        os.makedirs(cache_dir, exist_ok=True)
        self.lock = threading.Lock()

    @staticmethod
    def safe(name):
        base = os.path.basename(name.strip("/"))
        return base if base.endswith(".wav") and base == name.strip("/") else None

    def find(self, name, tower=None, size=None):
        base = self.safe(name)
        if not base:
            return None
        own = os.path.join(self.own_dir, base)
        if os.path.isfile(own):
            return own
        cached = os.path.join(self.cache_dir, base)
        if tower and (not os.path.isfile(cached) or (size is not None and os.path.getsize(cached) != size)):
            self.fetch(tower, base, cached)
        if os.path.isfile(cached):
            return cached
        for d in self.bundled_dir:
            bundled = os.path.join(d, base)
            if os.path.isfile(bundled):
                return bundled
        return None

    def fetch(self, tower, base, dest):
        with self.lock:
            tmp = dest + ".part"
            try:
                with urllib.request.urlopen(f"http://{tower}/api/sound?f=/{base}", timeout=5) as r, open(tmp, "wb") as f:
                    f.write(r.read())
                with open(tmp, "rb") as f:
                    if f.read(4) != b"RIFF":
                        raise ValueError("not a WAV file")
                os.replace(tmp, dest)
                log(f"fetched {base} from the tower ({os.path.getsize(dest)} bytes)")
            except Exception as e:  # tower busy or file gone: keep the old copy
                log(f"could not fetch {base} from {tower}: {e}")
                if os.path.exists(tmp):
                    os.remove(tmp)

    def sync(self, tower, wavs):
        for name, size in wavs.items():
            self.find(name, tower, size)


def read_wav(path):
    """Returns (rate, mono 16-bit samples as array('h'))."""
    with wave.open(path, "rb") as w:
        ch, width, rate = w.getnchannels(), w.getsampwidth(), w.getframerate()
        raw = w.readframes(w.getnframes())
    if width == 1:
        s = array.array("h", ((b - 128) << 8 for b in raw))
    elif width == 2:
        s = array.array("h")
        s.frombytes(raw[: len(raw) // 2 * 2])
        if sys.byteorder == "big":
            s.byteswap()
    else:
        raise ValueError(f"{width * 8} bit WAV: use 8 or 16 bit")
    if ch == 2:
        s = array.array("h", ((s[i] + s[i + 1]) // 2 for i in range(0, len(s) - 1, 2)))
    elif ch != 1:
        raise ValueError(f"{ch} channels")
    return rate, s


def make_tone(spec, rate=22050):
    """'#t880,150' plain beep, '#d1320,700' bell that dies away: same as the tower's speaker task."""
    kind = spec[1:2]
    hz, ms = (int(x) for x in spec[2:].split(","))
    if not (50 <= hz <= 8000 and 10 <= ms <= 3000):
        raise ValueError("tone out of range")
    total, fade = rate * ms // 1000, rate // 200
    step = 2 * math.pi * hz / rate
    out = array.array("h", bytes(2 * total))
    for i in range(total):
        env = math.exp(-5.0 * i / total) if kind == "d" else 1.0
        if i < fade:
            env *= i / fade
        if total - i < fade:
            env *= (total - i) / fade
        ph = step * i
        s = math.sin(ph) + (0.3 * math.sin(2.76 * ph) if kind == "d" else 0.0)
        out[i] = int(s * env * 0.5 * 32000)
    return rate, out


class Player:
    """Plays one sound at a time through aplay; a new sound stops the old one."""

    CHUNK = 1024

    def __init__(self, device, gain):
        self.device, self.gain = device, gain
        self.scale = 100
        self.vol = 70
        self.stop = threading.Event()
        self.thread = None
        self.lock = threading.Lock()

    def target(self):
        v = self.vol * self.scale / 10000.0          # 0..1
        return v * v * self.gain * 4096              # squared like the tower; 4096 = full

    def play(self, rate, samples, vol, scale):
        with self.lock:
            self.stop.set()
            if self.thread:
                self.thread.join(timeout=1)
            self.stop = threading.Event()
            self.vol, self.scale = vol, scale
            self.thread = threading.Thread(target=self.run, args=(rate, samples, self.stop), daemon=True)
            self.thread.start()

    def run(self, rate, samples, stop):
        cmd = ["aplay", "-q", "-t", "raw", "-f", "S16_LE", "-c", "1", "-r", str(rate), "--buffer-time=100000"]
        if self.device:
            cmd += ["-D", self.device]
        try:
            p = subprocess.Popen(cmd, stdin=subprocess.PIPE)
        except FileNotFoundError:
            log("aplay not found: sudo apt install alsa-utils")
            return
        gain = None
        began = time.monotonic()
        try:
            for start in range(0, len(samples), self.CHUNK):
                # Stay at most ~0.15 s ahead of the speaker, so the lever's volume changes are heard at once
                ahead = start / rate - (time.monotonic() - began)
                if ahead > 0.15:
                    stop.wait(ahead - 0.15)
                if stop.is_set():
                    break
                chunk = samples[start:start + self.CHUNK]
                t = self.target()
                g0 = t if gain is None else gain
                n = len(chunk)
                d = (t - g0) / n                       # ramp, so volume changes don't click
                if t <= 4096 and g0 <= 4096:
                    out = array.array("h", (int(s * (g0 + d * i)) >> 12 for i, s in enumerate(chunk)))
                else:
                    out = array.array("h", (max(-32768, min(32767, int(s * (g0 + d * i)) >> 12))
                                            for i, s in enumerate(chunk)))
                gain = t
                if sys.byteorder == "big":
                    out.byteswap()
                p.stdin.write(out.tobytes())
            p.stdin.close()
            while p.poll() is None and not stop.is_set():
                time.sleep(0.02)
        except (BrokenPipeError, OSError):
            pass
        finally:
            if p.poll() is None:
                if stop.is_set():
                    p.kill()
                else:
                    p.wait()


def main():
    ap = argparse.ArgumentParser(description="Plays the beer tower's sounds on this Pi's speaker.")
    ap.add_argument("--port", type=int, default=21330, help="UDP port, same as piPort on the tower (21330)")
    ap.add_argument("--device", default=os.environ.get("TOWER_SOUND_DEVICE", ""),
                    help="ALSA device for aplay (aplay -L lists them), empty = the default output")
    ap.add_argument("--gain", type=float, default=1.0, help="extra volume on the Pi: 0.5 = quieter, 2 = louder")
    ap.add_argument("--tower", default="", help="tower IP or name; normally learned from its messages")
    ap.add_argument("--sounds", default=os.path.join(HERE, "my-sounds"),
                    help="your own WAVs here win over the tower's (same file names)")
    ap.add_argument("--cache", default=os.path.expanduser("~/.cache/tower-sound"))
    ap.add_argument("--test", metavar="SOUND", help="play one sound (e.g. pull1.wav or '#d880,600') and quit; 'engine' revs the engine like a demo pull")
    ap.add_argument("--engine", default=os.environ.get("TOWER_ENGINE", "v8"),
                    help="engine sound on the tap: v8 (default), i4, i6, flat6, or off for the pull/close WAVs")
    ap.add_argument("--engine-idle", type=float, default=4.0,
                    help="seconds the engine idles after the tap closes before it switches off (4)")
    ap.add_argument("--engine-gain", type=float, default=1.0, help="engine loudness next to the other sounds (1)")
    ap.add_argument("--no-crank", action="store_true", help="no starter-motor crank when the engine starts")
    ap.add_argument("--engine-rate", type=int, default=32000, help="engine sample rate; 22050 for a Pi Zero")
    args = ap.parse_args()

    sounds = Sounds(args.sounds, args.cache, [os.path.join(HERE, "sounds"), os.path.join(HERE, "..", "sounds")])
    player = Player(args.device, args.gain)
    name = socket.gethostname()
    engines = {}

    def get_engine(preset):
        """The live engine for a preset, None for off or without numpy/scipy."""
        if not preset or preset == "off":
            return None
        if preset in engines:
            return engines[preset]
        engines[preset] = None
        try:
            sys.path.insert(0, HERE)
            import engine as engine_mod
            if preset not in engine_mod.PRESETS:
                raise ValueError(f"unknown engine '{preset}', pick one of {', '.join(engine_mod.PRESETS)}")
            engines[preset] = engine_mod.LiveEngine(preset, args.engine_rate, args.device,
                                                    args.gain * args.engine_gain, args.engine_idle,
                                                    not args.no_crank, log)
            log(f"engine sound: {engine_mod.PRESETS[preset]['label']}")
        except ImportError as e:
            log(f"engine sound off, {e}: sudo apt install python3-numpy python3-scipy")
        except ValueError as e:
            log(f"engine sound off: {e}")
        return engines[preset]

    choice = args.engine               # the tower's `engine` setting wins once it sends one
    live = get_engine(choice)
    have_lever = False                 # the tower sends {"lever"} (firmware 2026-12-21 or later)

    def load(item, tower):
        if item.startswith("#"):
            return make_tone(item)
        path = sounds.find(item, tower)
        if not path:
            raise FileNotFoundError(item)
        return read_wav(path)

    if args.test == "engine":
        if not live:
            sys.exit("engine sound is off (see above)")
        import engine as engine_mod
        began = time.monotonic()
        while time.monotonic() - began < engine_mod.DEMO[-1][0]:
            live.lever(engine_mod.lever_at(time.monotonic() - began))
            time.sleep(0.04)
        live.close()
        live.thread.join()
        return
    if args.test:
        item = args.test if args.test.startswith("#") else "/" + args.test.strip("/")
        rate, s = load(item, args.tower or None)
        player.play(rate, s, 100, 100)
        player.thread.join()
        return

    sock = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
    sock.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
    sock.bind(("", args.port))
    log(f"listening for the tower on UDP {args.port}" + (f", output {args.device}" if args.device else ""))
    tower = args.tower

    while True:
        data, addr = sock.recvfrom(2048)
        try:
            msg = json.loads(data.decode("utf-8", "replace"))
        except ValueError:
            continue
        if not isinstance(msg, dict):
            continue
        if not args.tower:
            if tower != addr[0]:
                log(f"tower at {addr[0]}")
            tower = addr[0]
        try:
            sock.sendto(json.dumps({"pi": name}).encode(), addr)
        except OSError:
            pass
        if "hello" in msg and isinstance(msg.get("wavs"), dict):
            threading.Thread(target=sounds.sync, args=(tower, msg["wavs"]), daemon=True).start()
        if isinstance(msg.get("e"), str) and msg["e"] != choice:
            if not (live and live.running):            # switch engines only while quiet
                choice = msg["e"]
                live = get_engine(choice)
                log(f"tower engine setting: {choice}")
        if "lever" in msg:
            have_lever = True
            if live:
                live.lever(int(msg["lever"]) / 100.0)
        if "play" in msg:
            item = str(msg["play"])
            vol = int(msg.get("vol", 70))
            scale = int(msg.get("scale", 100))
            base = os.path.basename(item).lower()
            if live and base.startswith("pull") and base.endswith(".wav"):
                live.vol = vol
                live.wake()                                    # the engine replaces the pull sound
                if not have_lever:
                    live.lever(lever_from_scale(scale))
                log(f"tap open: engine, vol {vol}")
                continue
            if live and base.startswith("close") and base.endswith(".wav"):
                live.close()                                   # revs fall back to idle, then it switches off
                continue
            try:
                rate, s = load(item, tower)
            except Exception as e:
                log(f"can't play {item}: {e}")
                continue
            log(f"play {item} vol {vol} scale {scale}")
            v = vol * scale / 10000.0
            if live and live.mix(rate, s, v * v * args.gain):
                continue                                       # mixed into the engine's stream
            player.play(rate, s, vol, scale)
        elif "scale" in msg:
            player.scale = int(msg["scale"])
            if live and not have_lever and live.wanted:
                live.lever(lever_from_scale(player.scale))


def lever_from_scale(scale):
    """Older tower firmware sends only the volume scale: volMin (30) + 70 * lever."""
    return max(0.01, min(1.0, (scale - 30) / 70.0))


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
