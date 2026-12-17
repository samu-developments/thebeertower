#!/usr/bin/env python3
"""Beer tower Wi-Fi speaker for a Raspberry Pi.

The tower's tap_pour usermod sends every sound it plays as a small UDP message (JSON, port 21330):

  {"play": "/pull1.wav", "vol": 70, "scale": 45}   play a WAV (fetched from the tower and cached)
  {"play": "#d880,600", "vol": 70, "scale": 100}    a generated tone: #t = beep, #d = ding (Hz, ms)
  {"scale": 80}                                     volume follows the tap lever while pouring
  {"hello": "WLED", "wavs": {"/pull1.wav": 45100}}  sent every minute: the WAVs on the tower

This script plays them through ALSA's `aplay`, so any speaker the Pi can play to works: the 3.5 mm jack,
HDMI, a USB speaker, or a Bluetooth speaker (through PipeWire or bluez-alsa). It answers each message with
{"pi": "<hostname>"} so the tower knows where the Pi is and shows it on its Info page.

A new sound cuts off the one playing, like on the tower. Volume works like the tower's speaker: vol % of
full, times scale % while pouring, squared so it feels even. --gain turns everything up or down on the Pi.

Needs only Python 3 and alsa-utils (aplay). Setup: firmware/pi-speaker/README.md.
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
    ap.add_argument("--test", metavar="SOUND", help="play one sound (e.g. pull1.wav or '#d880,600') and quit")
    args = ap.parse_args()

    sounds = Sounds(args.sounds, args.cache, [os.path.join(HERE, "sounds"), os.path.join(HERE, "..", "sounds")])
    player = Player(args.device, args.gain)
    name = socket.gethostname()

    def load(item, tower):
        if item.startswith("#"):
            return make_tone(item)
        path = sounds.find(item, tower)
        if not path:
            raise FileNotFoundError(item)
        return read_wav(path)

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
        if "play" in msg:
            item = str(msg["play"])
            vol = int(msg.get("vol", 70))
            scale = int(msg.get("scale", 100))
            try:
                rate, s = load(item, tower)
            except Exception as e:
                log(f"can't play {item}: {e}")
                continue
            log(f"play {item} vol {vol} scale {scale}")
            player.play(rate, s, vol, scale)
        elif "scale" in msg:
            player.scale = int(msg["scale"])


if __name__ == "__main__":
    try:
        main()
    except KeyboardInterrupt:
        pass
