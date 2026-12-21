// Renders the tower's engine sound (firmware/usermods/tap_pour/engine_synth.h) to a WAV on a PC.
//   g++ -O2 -o /tmp/engine tools/engine-sound/render.cpp && /tmp/engine v8 revs revs_v8.wav
// Scripts: revs = blips, a held half pull, a full pull; pour = one ordinary pour, tap closed at the end.
#include "../../firmware/usermods/tap_pour/engine_synth.h"
#include <stdio.h>
#include <vector>

struct Point { float t, lever; };
static const std::vector<Point> REVS = {
  {0, 0.05f}, {1.2f, 0.05f}, {1.35f, 1}, {1.6f, 1}, {1.75f, 0.03f}, {2.8f, 0.03f}, {2.95f, 0.8f}, {3.15f, 0.8f}, {3.3f, 0.03f},
  {4.3f, 0.03f}, {4.5f, 0.5f}, {6, 0.5f}, {6.2f, 0.1f}, {7, 0.1f}, {7.3f, 1}, {10, 1}, {10.15f, 0.03f}, {12, 0.03f} };
static const std::vector<Point> POUR = { {0, 0.1f}, {0.35f, 1}, {6, 1}, {6.5f, 0.35f}, {7.3f, 0.35f}, {7.45f, 0.05f} };

static float leverAt(const std::vector<Point>& s, float t) {
  for (size_t i = 1; i < s.size(); i++)
    if (t <= s[i].t) return s[i - 1].lever + (s[i].lever - s[i - 1].lever) * (t - s[i - 1].t) / (s[i].t - s[i - 1].t);
  return 0;                         // past the end: tap closed
}

int main(int argc, char** argv) {
  uint8_t preset = argc == 4 ? EngineSynth::presetIndex(argv[1]) : 0;
  if (!preset) { fprintf(stderr, "usage: %s v8|i4|i6|flat6 revs|pour out.wav\n", argv[0]); return 1; }
  const std::vector<Point>& script = !strcmp(argv[2], "pour") ? POUR : REVS;
  const uint32_t rate = 22050;
  static EngineSynth::Engine e;
  e.setup(preset, rate);
  e.start();
  std::vector<int16_t> pcm;
  float buf[256];
  for (float t = 0; !e.silent(); t += 256.0f / rate) {
    if (t > script.back().t) e.stop();
    else e.lever = leverAt(script, t);
    e.block(buf, 256);
    for (float s : buf) pcm.push_back(int16_t(s * 32767));
  }
  FILE* f = fopen(argv[3], "wb");
  if (!f) { perror(argv[3]); return 1; }
  uint32_t data = pcm.size() * 2, riff = data + 36, fmt = 16, bytes = rate * 2;
  uint16_t one = 1, align = 2, bits = 16;
  fwrite("RIFF", 1, 4, f); fwrite(&riff, 4, 1, f); fwrite("WAVEfmt ", 1, 8, f); fwrite(&fmt, 4, 1, f);
  fwrite(&one, 2, 1, f); fwrite(&one, 2, 1, f); fwrite(&rate, 4, 1, f); fwrite(&bytes, 4, 1, f);
  fwrite(&align, 2, 1, f); fwrite(&bits, 2, 1, f); fwrite("data", 1, 4, f); fwrite(&data, 4, 1, f);
  fwrite(pcm.data(), 2, pcm.size(), f);
  return fclose(f);
}
