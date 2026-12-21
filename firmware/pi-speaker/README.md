# Wi-Fi speaker on a Raspberry Pi

The tower plays its sounds on a Raspberry Pi as well as (or instead of) the speaker in the column. Every pull,
close, startup, low-beer, refill beep and drinking-game sound goes over Wi-Fi to the Pi, which plays the same
WAV on whatever speaker it has: the 3.5 mm jack, HDMI (a TV or monitor), a USB speaker, or a Bluetooth speaker.
The pull sound still gets louder the further the lever is pulled.

Nothing on the tower has to be opened. It needs the firmware from 2026-12-17 or later (it has the `piSound`
setting under Config → Usermods → TapPour), and the Pi on the same Wi-Fi as the tower.

Any Pi with Raspberry Pi OS works (Pi 3, 4, 5, Zero 2 W, Zero W). Bluetooth needs a Pi with Bluetooth.

## How it works

- The tower sends a tiny UDP message for each sound (port 21330), e.g. `{"play":"/pull1.wav","vol":70,"scale":45}`,
  and `{"scale":80}` while the lever moves. Tones (beeps, dings) are sent as a spec like `#d880,600` and made on the Pi.
- The Pi fetches each WAV straight from the tower (`http://<tower>/api/sound?f=/pull1.wav`) the first time and keeps a copy in
  `~/.cache/tower-sound`. Once a minute the tower sends the list of its WAVs with their sizes, so the Pi fetches new
  or changed ones before they're needed. Upload sounds to the tower as before (`http://<tower>/edit`), nothing
  to copy to the Pi.
- The Pi answers each message, so the tower finds it by itself: it sends to the whole network until the Pi answers,
  then to the Pi only. The tower's Info page shows **Wi-Fi speaker (Pi)** with the Pi's name and address.
- To use other sounds on the Pi only, put WAVs with the same names in `~/tower-sound/my-sounds/`. They win over the
  tower's copies.

## Engine sound

Pulling the tap starts a car engine whose revs follow the lever, made live on the Pi by `engine.py` (and on the
column speaker by the tower itself). It replaces the pull and close WAVs; other sounds are mixed on top. The tower's
`engine` setting picks the engine (`v8`, `i4`, `i6`, `flat6`, `off`) for both. It needs numpy and scipy, which
`install.sh` installs. Details, tuning and sources: [docs/21-engine-sound.md](../../docs/21-engine-sound.md).

Try it on the Pi: `python3 ~/tower-sound/tower_sound.py --test engine`

## 1. Update the tower

Flash `beer_tower_s3_update.bin` from the project's firmware folder over Wi-Fi: Config → Security & Updates →
Manual OTA update. The settings and sounds stay. `piSound` is on by default, so there is nothing else to set.

## 2. Install on the Pi

On the Pi (in a terminal or over SSH):

```
sudo apt update && sudo apt install -y git alsa-utils python3-numpy python3-scipy
git clone https://github.com/samu-developments/thebeertower
cd thebeertower/firmware/pi-speaker
sh install.sh
```

That copies the script to `~/tower-sound/`, makes a service that starts at boot (`tower-sound`, a user service, so
it plays through the same sound system as your desktop and Bluetooth), and starts it.

Test the Pi's speaker on its own:

```
python3 ~/tower-sound/tower_sound.py --test '#d880,600'     # a ding
python3 ~/tower-sound/tower_sound.py --test pull1.wav       # a starter sound
```

Then test the whole path from the stats page (drinking games editor → **Test the speaker**), or pull the tap.

Watch what it plays: `journalctl --user -u tower-sound -f`

## 3. Pick the speaker

| Speaker | What to do |
|---|---|
| 3.5 mm jack (Pi 3/4) | Plug it in. If the sound comes out of HDMI instead, run `sudo raspi-config` → System Options → Audio, or pick the output in the desktop's volume menu. |
| HDMI (TV, monitor) | Default on most Pis. The Pi 5 has no jack, so it's HDMI, USB or Bluetooth there. |
| USB speaker | Plug it in and pick it in the desktop's volume menu, or see "A fixed output" below. |
| Bluetooth speaker | See below. |

### Bluetooth speaker

On Raspberry Pi OS **with desktop** (Bookworm or later): click the Bluetooth icon, pair and connect the speaker,
then right-click the volume icon and pick it as the output. The service follows it.

On **Raspberry Pi OS Lite** (no desktop), add PipeWire first, then pair from the command line:

```
sudo apt install -y pipewire pipewire-alsa pipewire-pulse wireplumber libspa-0.2-bluetooth
systemctl --user restart tower-sound
bluetoothctl
  power on
  scan on          # wait for the speaker's address, e.g. 11:22:33:44:55:66
  pair 11:22:33:44:55:66
  trust 11:22:33:44:55:66
  connect 11:22:33:44:55:66
  quit
```

`trust` makes it reconnect by itself when the speaker is switched on. Many Bluetooth speakers go to sleep after a
few quiet minutes; if the first sound after a break is cut short or missing, turn off the speaker's auto-off if it
has one.

### A fixed output

`aplay -L` lists the outputs. To always use one, install with it: `sh install.sh plughw:CARD=Device,DEV=0` (or edit
`TOWER_SOUND_DEVICE` in `~/.config/systemd/user/tower-sound.service`, then `systemctl --user daemon-reload &&
systemctl --user restart tower-sound`).

## Volume

- The tower's `volume` setting (Config → Usermods → TapPour) sets the Pi's level too, and `volFollow` / `volMin`
  make the pull sound follow the lever, as on the column speaker.
- The Pi's own system volume (`alsamixer`, or the desktop's volume icon) and the speaker's knob come on top.
- `--gain` in the service turns only the tower sounds up or down: add e.g. `--gain 0.5` to the `ExecStart` line.

## Tower settings (Config → Usermods → TapPour)

| Setting | Default | What it does |
|---|---|---|
| `piSound` | on | Send the sounds to the Pi. |
| `piHost` | empty | The Pi's IP address or `name.local`. Empty = find it by itself, which works on most home networks. Set it if the Info page keeps saying "not found yet". |
| `piPort` | 21330 | UDP port. If you change it, run the Pi with `--port` set to the same number. |
| `localAmp` | on | The amp and speaker in the column. Turn it off if they're dead (reboot after changing); everything then plays on the Pi only. |

## Troubleshooting

| Problem | Check |
|---|---|
| Info page: "not found yet" | Is the service running (`systemctl --user status tower-sound`)? Same Wi-Fi network? Some routers block messages to the whole network ("client isolation", guest networks): set `piHost` to the Pi's IP (`hostname -I` on the Pi). |
| Pi found, but silent | Run the `--test` commands above. If those are silent too, it's the Pi's output: check the speaker choice and `alsamixer`. |
| "could not fetch" in the log | The Pi can't reach the tower's web page. Try from the Pi: `curl -sI 'http://<tower>/api/sound?f=/pull1.wav'` should say `200 OK`. |
| Sound comes late | Normal is about 0.1-0.2 s after the pull. Bluetooth adds about 0.2 s more. The very first play of a new WAV waits for the download. |
| Sound plays on the tower too | Set `localAmp` off and reboot the tower. |
