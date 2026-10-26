# 7. Electronics and lighting

Battery-powered LEDs inside the base. Most of it rides on the LED post of the [foot](01-foot.md), inside the column.
Step-by-step fitting and the full wiring table are in the [assembly manual](08-assembly.md#3-wiring), and the
firmware in [ESP32 setup](10-esp32-setup.md).

## Parts

- ESP32-C3 Super Mini running WLED
- IP5306-type USB-C charge/boost module (5 V, 2.1 A), with 2× protected 18650 cells in a parallel holder
- WS2812 12-LED ring on top of the LED post. It shines up through the cup window into the beer. It's the only light.
- Mini toggle switch (Ø6 mm), 330 Ω resistor, 1000 µF capacitor, wire
- SS49E linear hall sensor behind the tap lever, wired through a slip ring. See [tap sensor](09-tap-sensor.md).
- MAX98357A I2S amplifier and a 40 mm 4 Ω 3 W speaker, for the sounds when the tap opens. See [sound](11-sound.md).

## Where it goes

![Electronics on the post](img/assembly/electronics.png)

- **Battery holder:** against the post, over the lobe gap opposite the USB slot, with two zip ties through the
  post's slots.
- **ESP32:** flat on the post a quarter turn from the battery, low down, antenna up.
- **Charger:** its USB-C socket in the slot at the back of the column (over a lobe, 50 mm up), board hot-glued inside.
- **Switch:** low down beside the USB slot (42 mm up, 25° round from it).
- **Amplifier:** flat on the post above the ESP32.
- **Speaker:** in its seat in the column wall at the waist, behind the grille over the third lobe gap. Its leads plug
  into the amp before the column goes on.
- **LED ring:** on the post cap. Its wires go down through the cap hole and out of the slot at the foot of the post.
- **Slip ring:** hangs under the cup window, its keyed rotor in the socket on the post cap. Its rotor leads plug into
  a sensor lead that comes up through the post.

## Wiring

![Wiring](img/assembly/wiring.png)

Battery → charger → switch → 5 V to the ESP32 and the LED ring. ESP32 GPIO4 → 330 Ω → ring DIN, with the 1000 µF
capacitor across the ring's 5 V and GND. Tap sensor: ESP32 3V3 → sensor Vcc, GND → GND, GPIO3 → sensor out, through
three circuits of the slip ring. Amp: 5 V and GND from the same rail, ESP32 GPIO5/6/7 → BCLK/LRC/DIN, speaker on its
screw terminal.

Current: LEDs capped at 0.7 A, ESP32 up to 0.3 A, amp up to about 0.75 A at full volume. That's about 1.6 A at
worst, inside the charger's 2.1 A.

In WLED, set 12 LEDs on GPIO4 and cap the current at 0.7 A. The tap sensor needs WLED built with the `tap_pour`
usermod; see [ESP32 setup](10-esp32-setup.md).
