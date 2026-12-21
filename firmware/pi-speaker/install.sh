#!/bin/sh
# Installs the beer tower Wi-Fi speaker on a Raspberry Pi (Raspberry Pi OS / Debian).
# Run it as your normal user from this folder:  sh install.sh
# Optional: sh install.sh <alsa-device>   (see "aplay -L"; empty = the Pi's default output)
set -e
DIR="$HOME/tower-sound"
DEVICE="${1:-}"
HERE="$(cd "$(dirname "$0")" && pwd)"

command -v aplay >/dev/null 2>&1 || sudo apt-get install -y alsa-utils
command -v python3 >/dev/null 2>&1 || sudo apt-get install -y python3
# numpy + scipy for the engine sound (engine.py); without them the Pi plays the WAVs instead
python3 -c "import numpy, scipy" 2>/dev/null || sudo apt-get install -y python3-numpy python3-scipy

mkdir -p "$DIR/sounds" "$DIR/my-sounds" "$HOME/.config/systemd/user"
cp "$HERE/tower_sound.py" "$HERE/engine.py" "$DIR/"
# Starter sounds, used until the tower's own copies have been fetched
if [ -d "$HERE/sounds" ]; then cp "$HERE"/sounds/*.wav "$DIR/sounds/" 2>/dev/null || true; fi
if [ -d "$HERE/../sounds" ]; then cp "$HERE"/../sounds/*.wav "$DIR/sounds/" 2>/dev/null || true; fi

cat > "$HOME/.config/systemd/user/tower-sound.service" <<UNIT
[Unit]
Description=Beer tower Wi-Fi speaker
After=network-online.target sound.target pipewire.service

[Service]
ExecStart=/usr/bin/python3 $DIR/tower_sound.py
Environment=TOWER_SOUND_DEVICE=$DEVICE
Restart=always
RestartSec=3

[Install]
WantedBy=default.target
UNIT

# A user service runs in your sound session (PipeWire, Bluetooth); linger starts it at boot without a login.
sudo loginctl enable-linger "$USER"
systemctl --user daemon-reload
systemctl --user enable --now tower-sound.service
sleep 1
systemctl --user --no-pager status tower-sound.service | head -5
echo
echo "Done. Test the speaker:  python3 $DIR/tower_sound.py --test '#d880,600'"
echo "Test the engine sound:   python3 $DIR/tower_sound.py --test engine"
echo "Watch what it plays:     journalctl --user -u tower-sound -f"
