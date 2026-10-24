# 7. Electronics and lighting

Battery-powered LEDs inside the base. Most of it rides on the LED post of the [foot](01-foot.md), inside the column.

## Parts

- ESP32-C3 Super Mini running WLED
- IP5306 USB-C charge/boost module (5 V, 2.1 A), with 2× protected 18650 cells in parallel
- WS2812 12-LED ring, Ø50 mm, on top of the LED post. It shines up through the cup window into the beer.
- Mini toggle switch (Ø6 mm), 330 Ω resistor, 1000 µF capacitor, wire
- SS49E linear hall sensor behind the tap lever, wired through a slip ring. See [tap sensor](09-tap-sensor.md).

## Wiring

IP5306 → switch → 5 V rail. ESP32 GPIO → 330 Ω → ring DIN. Hot-glue the USB-C module behind its slot at the back of the
column, and zip-tie the rest to the post.

Tap sensor: ESP32 3V3 → sensor Vcc, GND → GND, GPIO3 → sensor out, through three circuits of the slip ring.
The slip ring hangs under the cup window, and its rotor sits in a keyed socket on the LED post, in the middle of the
LED ring. The LED wires and the slip ring leads go down through the same hole in the post cap.

In WLED, set 12 LEDs and cap the current at 0.7 A. The tap sensor needs WLED built with the `tap_pour` usermod; see
[tap sensor](09-tap-sensor.md#wled-setup).
