// The microphone range: AudioReactive's values in a noisy column, and what the light effects get.
#include "../usermods/tower_status/tower_status.cpp"
#include "check.h"
static bool speaker = false;
extern "C" bool tapSoundPlaying() { return speaker; }
static float vol = 0, mag = 100, peakHz = 100; static int16_t raw = 0; static uint8_t bands[16], peak = 0;
static void* table[6] = { &vol, &raw, bands, &peak, &peakHz, &mag };
static um_data_t um = { 6, table };
struct Seen { float lo = 1e9, hi = 0, sum = 0; int n = 0, top = 0; float avg() { return sum / n; } };
static double rnd() { return rand() / double(RAND_MAX) - 0.5; }
static Seen run(double secs, std::function<float(double)> f) {     // returns what an effect would read
  Seen s; unsigned long t0 = millis();
  while (millis() - t0 < secs * 1000) {
    sim::ms += 5; vol = f((millis() - t0) / 1000.0); raw = vol; for (auto& b : bands) b = vol;
    usermod_tower_status.loop();
    float v = *(float*)um.u_data[0]; s.lo = min(s.lo, v); s.hi = max(s.hi, v); s.sum += v; s.n++; s.top += v > 230;
  }
  return s;
}
static void print(const char* n, Seen s) { printf("      %s: %.0f..%.0f, average %.0f, near the top %d %% of the time\n", n, s.lo, s.hi, s.avg(), 100 * s.top / s.n); }
int main() {
  sim::audio = &um; sim::ms = 1000; srand(1);
  usermod_tower_status.setup(); usermod_tower_status.connected();
  auto din = [](double) { return float(205 + 14 * rnd()); };
  auto music = [](double t) { return float(185 + 45 * exp(-6 * fmod(t, 0.5)) + 8 * rnd()); };   // 120 a minute on top of the din
  run(20, din); Seen a = run(10, din); print("steady din", a);
  CHECK(a.avg() < 80 && a.top == 0, "steady din near the top is dim");
  run(15, music); Seen b = run(10, music); print("music over din (heard 181..234)", b);
  CHECK(b.lo < 15 && b.hi > 235 && b.avg() < 130, "beats use the whole scale");
  CHECK(((uint8_t*)um.u_data[2])[3] == uint8_t(*(float*)um.u_data[0]), "bands are spread too");
  Seen q = run(5, [](double) { return 0.0f; }); run(20, [](double) { return 0.0f; }); q = run(3, [](double) { return 0.0f; });
  CHECK(q.hi == 0, "silence is dark");
  Seen m = run(8, [](double t) { return float(12 + 6 * rnd()); }); CHECK(m.hi < 80, "a murmur isn't blown up: %.0f", m.hi);
  run(20, music); speaker = true; run(5, [](double) { return 255.0f; }); speaker = false; b = run(2, music); print("right after the engine sound", b);
  CHECK(b.lo < 25 && b.hi > 225, "the tower's own speaker doesn't upset the range");
  auto s = call("GET /api/status"); CHECK(s.body.find("\"mic\":{") != std::string::npos, "%s", s.body.c_str());
  DynamicJsonDocument d(1024); JsonObject r = d.to<JsonObject>(); usermod_tower_status.addToConfig(r); r["TowerStatus"]["micRange"] = false;
  usermod_tower_status.readFromConfig(r); usermod_tower_status.loop();
  CHECK(um.u_data[0] == &vol && um.u_data[1] == &raw && um.u_data[2] == bands && um.u_data[5] == &mag, "switching it off gives the effects the original values back");
  return done();
}
