# 7. Electronics and lighting

Battery-powered LEDs inside the base. Most of it rides on the LED post of the [foot](01-foot.md), inside the column.

## Parts

- ESP32-C3 Super Mini running WLED
- IP5306 USB-C charge/boost module (5 V, 2.1 A), with 2× protected 18650 cells in parallel
- WS2812 12-LED ring, Ø50 mm, on top of the LED post. It shines up through the cup window into the beer.
- WS2812B strip, 60/m, about 0.4 m (around 22 LEDs), stuck flat on the column top between the bearing and the halo,
  so the halo glows.
- Mini toggle switch (Ø6 mm), 330 Ω resistor, 1000 µF capacitor, wire

## Wiring

IP5306 → switch → 5 V rail. ESP32 GPIO → 330 Ω → ring DIN → ring DOUT → strip DIN.
The strip goes through the wire hole in the column top. Hot-glue the USB-C module behind its slot at the back of the
column, and zip-tie the rest to the post.

In WLED, cap the current at 1.2 A (34 LEDs).
