// The tap lever against a simulated hall sensor (steep near the closed end, like a magnet moving away), with noise.
#include "../usermods/tap_pour/tap_pour.cpp"
#include "check.h"

static double lever = 0;              // 0..1, the real lever
static double drift = 0, noise = 5;
static float beer = 2000; static bool settled = true;
static int spike = 0;
#ifndef OLD
extern "C" float beerLevelMl() { return beer; }
extern "C" bool beerLevelSettled() { return settled; }
#endif
static double field(double l) { return 1000 + 900 * exp(-3 * l); }   // 1900 closed, 1045 open
static double gauss() { double s = 0; for (int i = 0; i < 12; i++) s += rand() / double(RAND_MAX); return s - 6; }
static TapPourUsermod& tap() { return (TapPourUsermod&)usermod_tap_pour; }
static void run(double secs, std::function<void(double)> each = nullptr) {
  unsigned long t0 = millis();
  while (millis() - t0 < secs * 1000) { sim::ms += 20; if (each) each((millis() - t0) / 1000.0); usermod_tap_pour.loop(); if (spike > 0) spike--; }
}
static void config(const char* json) {
  DynamicJsonDocument d(8192); JsonObject root = d.to<JsonObject>(); usermod_tap_pour.addToConfig(root);
  DynamicJsonDocument c(1024); deserializeJson(c, json);
  for (JsonPair kv : c.as<JsonObject>()) root["TapPour"][kv.key()] = kv.value();
  usermod_tap_pour.readFromConfig(root);
}
static DynamicJsonDocument get(const char* url) { DynamicJsonDocument d(32768); deserializeJson(d, call(std::string("GET ") + url).body); return d; }
static int open_() { return get("/api/tap")["open"]; }
static int total() { int n = 0; for (int i = 0; i < 4; i++) n += PourStats::totalPours[i]; return n; }

int main() {
  srand(2); sim::ms = 5000;
  sim::adc = [](int) { return int(lround((spike ? 1300 : field(lever)) + drift + noise * gauss())); };
  config("{\"fullRaw\":1500,\"piSound\":false}");
  usermod_tap_pour.setup(); usermod_tap_pour.connected();
  run(1.2);
  int rest = get("/api/tap")["rest"];
  CHECK(abs(rest - 1900) <= 2, "closed reading learned without bias: %d (1900)", rest);

  // calibrate from the page: hold, press, 5 times
  std::string map;
  for (int i = 0; i < 5; i++) { lever = i / 4.0; run(1); map += (i ? "," : "") + std::to_string(int(get("/api/tap")["raw"])); }
  lever = 0; run(1);
  CHECK(call("POST /api/pours", {{"action", "lever"}, {"map", map}}).code == 200, "lever map %s", map.c_str());
  run(0.1);
  double worst = 0;
  for (int i = 0; i <= 10; i++) { lever = i / 10.0; run(1); worst = max(worst, fabs(open_() - 10.0 * i)); }
  CHECK(worst <= 7, "opening follows the lever over the whole swing, worst %.0f points off", worst);

  // speed: how long until a pull reaches 90 % and a release counts as closed
  auto until = [](std::function<bool()> f) { unsigned long t = millis(); while (!f() && millis() - t < 3000) { sim::ms += 20; usermod_tap_pour.loop(); } return int(millis() - t); };
  lever = 0; run(2);
  lever = 1; int up = until([] { return open_() >= 90; });
  run(1); lever = 0; int down = until([] { return open_() < 5; });
  CHECK(up <= 160 && down <= 160, "full pull shows after %d ms, release after %d ms", up, down);

  // false triggers
  run(20); int before = total(); bool any = false;
  auto watch = [&](double) { any |= bool(get("/api/tap")["pouring"]); };
  noise = 14; run(30, watch); CHECK(!any, "noise doesn't open the tap"); noise = 5;
  for (int i = 0; i < 40; i++) { spike = 1; run(0.5, watch); }
  CHECK(!any, "single bad readings don't open the tap");
  for (int i = 0; i < 60; i++) { drift = -i; run(3, watch); }
  CHECK(!any && open_() <= 2, "60 raw of slow drift: %d %% open, no pour", open_());
  lever = 1; run(1); CHECK(open_() >= 97, "and fully open is still %d %%", open_()); lever = 0; run(12); drift = 0; run(60);

#ifndef OLD
  // a magnet that is out of range past half open: the map is still usable, and half open is then 100 %
  { auto save = [](const char* m) { int c = call("POST /api/pours", {{"action", "lever"}, {"map", m}}).code; run(1); return c; };
    CHECK(save("1900,1424,1201,1199,1203") == 200, "map that stops changing at half is accepted");
    lever = 0.25; run(1); int q = open_(); lever = 0.5; run(1); int h = open_(); lever = 0; run(1);
    CHECK(abs(q - 50) < 4 && h >= 97, "then 1/4 open is %d %%, 1/2 is %d %%", q, h);
    CHECK(save("1900,1424,1201,1500,1800") == 400 && save("1900,1898,1300,1200,1100") == 400, "maps that turn back or don't start are refused");
    save(map.c_str()); }

  // pours against the scale
  auto pour = [&](float ml, bool ok) { int n = total(); lever = 1; run(5, [&](double) { beer -= ml / 250; }); lever = 0; settled = ok; run(4); run(12); settled = true; return total() - n; };
  CHECK(pour(150, true) == 1 && fabs(PourStats::recent[0].ml - 150) < 2 && PourStats::recent[0].weighed, "150 ml pour is weighed: %.0f ml", PourStats::recent[0].ml);
  CHECK(pour(0, true) == 0, "playing with the lever without beer isn't a pour");
  CHECK(pour(150, false) == 1 && !PourStats::recent[0].weighed, "scale still wobbling: timed instead, %.0f ml", PourStats::recent[0].ml);
  beer = NAN; CHECK(pour(0, true) == 1 && !PourStats::recent[0].weighed, "no scale: timed, %.0f ml", PourStats::recent[0].ml);

  // position switches
  sim::pin[2] = LOW; run(0.3); auto t = get("/api/tap");
  CHECK(t["pos"] == 2 && t["switches"] == 2 && t["switchesSeen"] == 2, "switch 2 seen"); sim::pin[2] = HIGH; run(0.3);
  t = get("/api/tap"); CHECK(t["pos"] == 0 && t["switches"] == 0 && t["switchesSeen"] == 2, "and remembered");

  // switched on with the tap open: with a map it still finds closed by itself
  { TapPourUsermod again; DynamicJsonDocument d(8192); JsonObject root = d.to<JsonObject>(); usermod_tap_pour.addToConfig(root); again.readFromConfig(root); again.setup(); again.connected();
    auto go = [&](double s) { unsigned long t0 = millis(); while (millis() - t0 < s * 1000) { sim::ms += 20; again.loop(); } };
    lever = 0.6; go(2); int o = open_(); lever = 0; go(3); int c = open_(); bool p = get("/api/tap")["pouring"];
    CHECK(abs(o - 60) < 7 && c < 5 && !p, "switched on with the tap open: %d %%, then closed %d %%", o, c); }
#endif
  return done();
}
