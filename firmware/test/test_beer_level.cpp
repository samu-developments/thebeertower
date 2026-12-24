// The beer level against a simulated HX711: noise, the lever's push, pours, refills, a broken wire.
#include "../usermods/beer_level/beer_level.cpp"
#include "check.h"

static bool tapNow = false;           // the lever is open
static unsigned long busyUntil = 0;   // tap_pour is still weighing the pour
static std::vector<std::string> played;
extern "C" bool tapPouring() { return tapNow || millis() < busyUntil; }
#ifndef OLD
extern "C" bool tapLeverOpen() { return tapNow; }
#endif
extern "C" bool tapPlaySound(const char* p) { played.push_back(p); return true; }
extern "C" bool tapPlayTone(uint16_t, uint16_t, bool) { return true; }

static const int32_t TARE = 84210;
static double beerMl = 0, pushG = 0, noiseG = 1.0;
static double sign = 1;
static bool unplugged = false;
static int32_t fixedRaw = 0;
static bool useFixed = false;
static int bitNo = 0; static uint32_t word_ = 0; static unsigned long nextSample = 0;
static int stepMs = 100;              // 10 samples/s

static double gauss() { double s = 0; for (int i = 0; i < 12; i++) s += rand() / double(RAND_MAX); return s - 6; }
static void hx711() {
  sim::onRead = [](int) {
    if (unplugged) return 1;
    if (bitNo > 0) return int((word_ >> (24 - bitNo)) & 1);
    return millis() >= nextSample ? 0 : 1;
  };
  sim::onWrite = [](int, int v) {
    if (!v) return;
    if (bitNo == 0) word_ = uint32_t(useFixed ? fixedRaw : int32_t(TARE + sign * 143.0 * (beerMl * 1.01 + pushG + noiseG * gauss()))) & 0xFFFFFF;
    if (++bitNo > 24) { bitNo = 0; nextSample = millis() + stepMs; }
  };
}
static void run(double secs, std::function<void(double)> each = nullptr) {
  unsigned long t0 = millis();
  while (millis() - t0 < secs * 1000) { sim::ms += 5; if (each) each((millis() - t0) / 1000.0); usermod_beer_level.loop(); }
}
static void config(const char* json) {
  DynamicJsonDocument d(4096); JsonObject root = d.to<JsonObject>(); usermod_beer_level.addToConfig(root);
  DynamicJsonDocument c(1024); deserializeJson(c, json);
  for (JsonPair kv : c.as<JsonObject>()) root["BeerLevel"][kv.key()] = kv.value();
  usermod_beer_level.readFromConfig(root);
}
static DynamicJsonDocument level() { DynamicJsonDocument d(2048); deserializeJson(d, call("GET /api/level").body); return d; }
static int lit() { usermod_beer_level.handleOverlayDraw(); int n = 0; for (int i = 0; i < 88; i++) n += sim::leds[i] != 0; return n; }
static void clearLeds() { std::fill(sim::leds.begin(), sim::leds.end(), 0); }
static int count(const char* s) { return std::count(played.begin(), played.end(), s); }
static void pour(double ml, double rate, double push) {   // lever pushes on the scale, beer drains, lever closes
  double from = beerMl; tapNow = true; pushG = push;
  run(ml / rate, [&](double t) { beerMl = max(from - ml, from - rate * t); });
  tapNow = false; pushG = 0; busyUntil = millis() + 5500;
}

// What the whole tower shows: the colours seen over some seconds, in order, "?" = LEDs that differ. '.' = nothing drawn.
static const uint32_t PROGRAM = 0x123456;   // the running light program
static std::string show(double secs, std::function<void(double)> each = nullptr) {
  std::string seen; int k = 0;
  run(secs, [&](double t) {
    if (each) each(t);
    if (k++ % 5) return;                    // 40 frames a second
    std::fill(sim::leds.begin(), sim::leds.end(), PROGRAM);
    usermod_beer_level.handleOverlayDraw();
    uint32_t c = sim::leds[0]; int r = c >> 16 & 255, g = c >> 8 & 255, b = c & 255;
    char s = c == PROGRAM ? '.' : !c ? 'R' : r == 255 && !g && !b ? 'R' : g == 255 && !r ? 'G' : r > g && g > r / 2 && !b ? 'Y' : '?';
    for (uint32_t l : sim::leds) if (l != c) s = '?';
    if (seen.empty() || seen.back() != s) seen += s;
  });
  return seen;
}

int main() {
  srand(4); sim::ms = 1000; hx711();
  config("{\"tareRaw\":84210,\"rawPerGram\":143}");
  usermod_beer_level.setup(); usermod_beer_level.connected();

  // switched on while someone is still touching the tower
  beerMl = 2000; bool zero = false;
  run(4, [&](double t) { pushG = t < 3.5 ? 200 * sin(t * 9) : 0; float m = beerLevelMl(); if (m == 0) zero = true; });
  CHECK(!zero, "moving tower at start doesn't read 0 ml");
  CHECK(count("/low.wav") == 0, "no low-beer alarm at start (%d)", count("/low.wav"));
  run(8);
  CHECK(fabs(beerLevelMl() - 2000) < 6, "settles on 2000 ml: %.0f", beerLevelMl());

  // a pour with the lever pushing 150 g down
  double worst = 0;
  { double from = beerMl; tapNow = true;
    run(10, [&](double t) { pushG = 150 * min(1.0, t / 0.4); beerMl = from - 30 * t; if (t > 4) worst = max(worst, fabs(beerLevelMl() - beerMl)); });
    tapNow = false; pushG = 0; busyUntil = millis() + 5500; }
  CHECK(worst < 30, "level follows the pour within %.0f ml", worst);
  run(5.4);
  CHECK(fabs(beerLevelMl() - 1700) < 6, "1700 ml when the pour is booked: %.0f", beerLevelMl());
  int shown = 0; run(6, [&](double) { clearLeds(); shown = max(shown, lit()); });
  CHECK(shown > 30 && shown < 60, "fuel gauge shows after the pour (%d of 88 LEDs)", shown);

  // lever held open with nothing flowing, or only a trickle: its push must not turn into beer
  { double w = 0; tapNow = true; run(8, [&](double t) { pushG = 150; w = max(w, fabs(beerLevelMl() - 1700)); }); tapNow = false; pushG = 0; run(6);
    CHECK(w < 15, "lever held open without beer: off by %.0f ml", w); }
  { double w = 0, from = beerMl; tapNow = true; run(20, [&](double t) { pushG = 150; beerMl = from - 1.5 * t; if (t > 3) w = max(w, fabs(beerLevelMl() - beerMl)); });
    tapNow = false; pushG = 0; run(6);
    CHECK(w < 20, "1.5 ml/s trickle: off by %.0f ml", w); }

  // jitter only
  { float lo = 1e9, hi = 0; run(30, [&](double) { lo = min(lo, beerLevelMl()); hi = max(hi, beerLevelMl()); }); CHECK(hi - lo < 4, "idle for 30 s moves %.1f ml", hi - lo); }

  // down past the low mark in one pour: warned once the tap is closed
  beerMl = 300; run(8); played.clear();
  pour(200, 30, 150); run(12);
  CHECK(count("/low.wav") == 1, "low warning after the pour that crossed 5 %% (%d)", count("/low.wav"));

  // red, yellow, green, back to the light program
  { std::string s;
    CHECK((s = show(20)) == "R", "under 5 %% the whole tower keeps flashing red (%s)", s.c_str());
    int flips = 0; uint32_t last = 0; run(4, [&](double) { usermod_beer_level.handleOverlayDraw(); flips += sim::leds[100] != last; last = sim::leds[100]; });
    CHECK(flips >= 18 && flips <= 22, "it flashes, not solid (%d changes in 4 s)", flips);
    tapNow = true; s = show(3); tapNow = false; busyUntil = millis() + 5500; run(9);
    CHECK(s == ".", "lever open: tap_pour's lights are left alone (%s)", s.c_str());
    double from = beerMl; s = show(40, [&](double t) { beerMl = min(1500.0, from + 60 * t); });
    CHECK(s == "RYG.", "refilled to 45 %%: red, yellow, green, program (%s)", s.c_str());
    played.clear(); beerMl = 200; run(8); beerMl = 160; s = show(8);
    CHECK(s == ".R" && count("/low.wav") == 1, "160 ml (4.8 %%, rounds to 5) is low (%s)", s.c_str());
    beerMl = 0; run(6); beerMl = 3300; s = show(20);
    CHECK(s == "RYG.", "empty container swapped for a full one (%s)", s.c_str());
    beerMl = 100; run(8); from = beerMl; s = show(40, [&](double t) { beerMl = min(from + 250, from + 15 * t); });
    CHECK(s == "RYG.", "slow small top-up to 10 %% (%s)", s.c_str());
    beerMl = 100; run(8); s = show(14, [&](double t) { pushG = t > 1 && t < 8 ? 400 : 0; });
    CHECK(s == "RYR", "a weight taken off again gives no green (%s)", s.c_str());
    beerMl = 1500; run(20); s = show(14, [&](double t) { pushG = t > 1 && t < 8 ? 300 : 0; });
    CHECK(s.find_first_of("RYG") == std::string::npos, "something resting on a half full tower isn't a refill, at most the gauge after (%s)", s.c_str());
    beerMl = 0; run(8); beerMl = 100; run(4); played.clear();
    config("{\"tareRaw\":84210,\"rawPerGram\":143,\"lowPercent\":15}"); beerMl = 400; run(20); s = show(5);
    CHECK(s == ".", "an old saved lowPercent of 15 is ignored: 12 %% isn't red (%s)", s.c_str());
    beerMl = 100; run(8); }

  // refill
  { bool r = false; double from = beerMl; run(60, [&](double t) { beerMl = min(3300.0, from + 60 * t); r |= bool(level()["refilling"]); }); run(6);
    CHECK(r && count("/full.wav") == 1, "refill seen, full sound once (%d)", count("/full.wav"));
    CHECK(fabs(beerLevelMl() - 3300) < 8, "full: %.0f ml", beerLevelMl()); }

#ifndef OLD
  // a scale that is always noisier than jitterGrams still gives a level
  noiseG = 6; beerMl = 1500; run(20);
  CHECK(fabs(beerLevelMl() - 1500) < 20, "noisy scale (6 g) still reads: %.0f", beerLevelMl());
  { float lo = 1e9, hi = 0; run(20, [&](double) { lo = min(lo, beerLevelMl()); hi = max(hi, beerLevelMl()); }); CHECK(hi - lo < 25, "and moves %.1f ml in 20 s", hi - lo); }
  noiseG = 1;

  // an HX711 board strapped for 80 samples/s
  stepMs = 12; beerMl = 1200; run(8); CHECK(fabs(beerLevelMl() - 1200) < 6, "80 samples/s board: %.0f", beerLevelMl()); stepMs = 100;

  // wires: unplugged, then stuck at one end of the range, then back
  unplugged = true; run(5);
  CHECK(isnan(beerLevelMl()) && level()["fault"] == "no signal", "unplugged is reported"); unplugged = false;
  useFixed = true; fixedRaw = 0x7FFFFF; run(5);
  CHECK(isnan(beerLevelMl()) && level()["fault"] == "out of range", "broken cell wire is reported"); useFixed = false;
  run(6); CHECK(fabs(beerLevelMl() - 1200) < 6 && level()["fault"].isNull(), "and it comes back by itself: %.0f", beerLevelMl());

  // calibration from the page, tapped while the tower is still wobbling, with the cells wired backwards
  sign = -1; beerMl = 0; run(3);
  auto r = call("POST /api/level", {{"action", "tare"}});
  run(3, [&](double t) { pushG = 100 * sin(t * 9); });
  pushG = 0; run(4);
  beerMl = 990.1; run(3);
  call("POST /api/level", {{"action", "calibrate"}, {"grams", "1000"}});
  run(6);
  CHECK(r.code == 200 && fabs(beerLevelMl() - 990) < 6, "calibrated from the page with reversed cells: %.0f ml", beerLevelMl());
  CHECK(call("POST /api/level", {{"action", "calibrate"}, {"grams", "0"}}).code == 400, "0 g is refused");
  correctPIN = false; CHECK(call("POST /api/level", {{"action", "tare"}}).code == 401, "locked without the PIN"); correctPIN = true;
  // nothing in the tower: calibrating would divide by nothing
  float before = beerLevelMl(); beerMl = 0; run(4); call("POST /api/level", {{"action", "calibrate"}, {"grams", "1000"}}); run(5);
  CHECK(fabs(beerLevelMl()) < 15, "calibrating an empty tower is ignored: %.0f ml", beerLevelMl());
#endif
  return done();
}
