// The lights that rev with the engine: colour from the lever, flashes from the engine, within the current limit.
#include "../usermods/tap_pour/tap_pour.cpp"
#include "check.h"

static double lever = 0;
static void step() { sim::ms += 20; usermod_tap_pour.loop(); std::fill(sim::leds.begin(), sim::leds.end(), 0x123456); usermod_tap_pour.handleOverlayDraw(); }
static void run(double secs) { for (int i = 0; i < secs * 50; i++) step(); }
static double light(int shift) { return pow((sim::leds[0] >> shift & 255) / 255.0, 2.2); }   // what comes out after gamma
static double mA() { return 127 + 127 * 55 / 3.0 * (light(16) + light(8) + light(0)) * bri / 255; }

int main() {
  sim::ms = 5000;
  sim::adc = [](int) { return int(1900 - 900 * lever); };
  DynamicJsonDocument d(8192); JsonObject root = d.to<JsonObject>(); usermod_tap_pour.addToConfig(root);
  root["TapPour"]["fullRaw"] = 1000; root["TapPour"]["piSound"] = false; root["TapPour"]["welcome"] = false;
  usermod_tap_pour.readFromConfig(root); usermod_tap_pour.setup(); usermod_tap_pour.connected();
  run(1.5);
  CHECK(sim::leds[0] == 0x123456, "tap closed: lights left alone");

  // the speaker task doesn't run here, so stand in for it
  TapSound::engineRevs = TapSound::engineFlash = 255;
  double worst = 0;
  auto at = [&](double l) { lever = l; TapSound::engineLit = true; run(1); worst = max(worst, mA()); bool same = true; for (auto c : sim::leds) same &= c == sim::leds[0]; CHECK(same, "%.0f %% open: whole tower #%06x, %.0f mA", l * 100, sim::leds[0], mA()); };
  at(0.12); CHECK(light(8) > 3 * light(16), "barely open is green");
  at(0.5);  CHECK(light(16) > 0.9 * light(8) && light(8) > 0.6 * light(16), "half open is yellow");
  at(1.0);  CHECK(light(8) < 0.02 * light(16), "fully open is red");
  CHECK(worst <= 580, "flashes stay under the limiter (580 mA for the LEDs): %.0f mA", worst);
  double on = light(16); TapSound::engineFlash = 0; step(); double off = light(16);
  CHECK(off < 0.3 * on && off > 0.1 * on, "between flashes the light drops to %.0f %%", 100 * off / on);
  lever = 0; run(0.3);
  CHECK(sim::leds[0] == 0x123456, "tap closed: normal light again");

  // flash rate from the real engine
  static EngineSynth::Engine e; float buf[256];
  auto rate = [&](float l) { e.setup(1, 22050); e.start(); e.lever = l; int n = 0; float was = 1; for (int i = 0; i < 86 * 14; i++) { e.block(buf, 256); float f = e.flash(); if (i >= 86 * 4 && f > 0.6f && was <= 0.6f) n++; was = f; } return n / 10.0; };
  double idle = rate(0.0f), half = rate(0.5f), full = rate(1.0f);
  CHECK(idle > 1.5 && idle < half && half < full && full < 7, "flashes a second: %.1f idle, %.1f half, %.1f full", idle, half, full);
  return done();
}
