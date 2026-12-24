// Car engine sound whose revs follow the tap lever, made live on the ESP32 for the column speaker.
// Exhaust pulses in firing order -> exhaust pipes (comb filters) -> muffler that opens with the throttle -> tailpipe,
// plus breath noise that rides on the pulses, a flywheel-like rpm, a rev limiter and overrun crackles.
// Made for a 40 mm speaker, which gives almost nothing below ~250 Hz: the pulses are sharp, so the engine's note
// sits in the harmonics at 200-4000 Hz. Render it on a PC with tools/engine-sound. See docs/21-engine-sound.md.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace EngineSynth {

struct Preset {
  const char* name;
  uint8_t cyl;
  uint8_t bank[8];                  // exhaust bank of each cylinder, in firing order
  float idle, limiter;              // rpm
  float pipe[2], pipeG, tail, tailG;  // lengths in m, reflection at the open end
  float mufDark, mufBright;         // muffler low-pass, throttle closed and fully open (Hz)
  float biteHz, bite;               // rasp: resonance added as the throttle opens
  float pulse;                      // how fast a pulse dies away, as a part of the engine cycle
  float lope, cylSpread;            // variation from cycle to cycle, and between cylinders
  float breath;                     // noise riding on the exhaust pulses
  float rise, fall, maxAccel, maxDecel, crackle, drive, gain;
};

static const Preset PRESETS[] = {
  { "v8", 8, {0,1,1,0,1,0,0,1}, 720, 6400, {0.62f,0.81f}, -0.55f, 1.9f, -0.35f, 1100, 5500, 1250, 2.0f,
    0.028f, 0.25f, 0.13f, 0.06f, 6.5f, 2.6f, 11000, 6000, 1.0f, 3.2f, 0.85f },
  { "i4", 4, {0,1,0,1}, 880, 7300, {0.52f,0.55f}, -0.55f, 1.6f, -0.40f, 1300, 6000, 1700, 2.0f,
    0.026f, 0.12f, 0.08f, 0.07f, 8.0f, 3.2f, 15000, 7000, 0.8f, 3.2f, 0.85f },
  { "i6", 6, {0,1,0,1,0,1}, 800, 7000, {0.60f,0.63f}, -0.50f, 1.7f, -0.35f, 1200, 5500, 1450, 1.8f,
    0.026f, 0.10f, 0.07f, 0.05f, 7.0f, 2.9f, 13000, 6500, 0.6f, 3.2f, 0.85f },
  { "flat6", 6, {0,1,0,1,0,1}, 900, 8400, {0.42f,0.48f}, -0.60f, 1.2f, -0.45f, 1400, 6500, 2000, 2.0f,
    0.028f, 0.10f, 0.10f, 0.07f, 8.5f, 3.4f, 16000, 7500, 0.7f, 3.2f, 0.85f },
};
static const uint8_t PRESET_COUNT = sizeof(PRESETS) / sizeof(PRESETS[0]);

// 0 = not found
static inline uint8_t presetIndex(const char* name) {
  for (uint8_t i = 0; i < PRESET_COUNT; i++) if (!strcmp(name, PRESETS[i].name)) return i + 1;
  return 0;
}

struct Biquad {                     // RBJ cookbook, Q 0.7071 = Butterworth
  float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
  void set(char type, float hz, float rate, float q = 0.7071f) {
    float w = 2.0f * (float)M_PI * hz / rate, c = cosf(w), al = sinf(w) / (2.0f * q), a0 = 1.0f + al;
    if (type == 'l') { b0 = (1 - c) / 2; b1 = 1 - c; b2 = (1 - c) / 2; }
    else if (type == 'h') { b0 = (1 + c) / 2; b1 = -(1 + c); b2 = (1 + c) / 2; }
    else { b0 = al; b1 = 0; b2 = -al; }                     // band-pass, 0 dB peak
    b0 /= a0; b1 /= a0; b2 /= a0; a1 = -2 * c / a0; a2 = (1 - al) / a0;
    z1 = z2 = 0;
  }
  inline float run(float x) {                               // transposed direct form II
    float y = b0 * x + z1;
    z1 = b1 * x - a1 * y + z2;
    z2 = b2 * x - a2 * y;
    return y;
  }
};

struct Pipe {                       // open-ended pipe: the pulse comes back after 2L/c, inverted and duller
  static const uint16_t MAX = 512;
  float buf[MAX];
  uint16_t d = 2, at = 0;
  float g = 0, damp = 0.35f, lp = 0;
  void set(float lengthM, float gain, float rate, float dmp = 0.35f) {
    int n = (int)lroundf(2.0f * lengthM / 343.0f * rate);
    d = n < 2 ? 2 : (n > MAX ? MAX : n);
    g = gain; damp = dmp; lp = 0; at = 0;
    memset(buf, 0, sizeof(buf));
  }
  inline float run(float x) {
    float back = buf[at];                                    // y[n - d]
    lp = (1.0f - damp) * back + damp * lp;
    float y = x + g * lp;
    buf[at] = y;
    if (++at >= d) at = 0;
    return y;
  }
};

class Engine {
 public:
  enum State : uint8_t { OFF, RUN, STOP };
  volatile float lever = 0;         // 0..1, set from outside
  State state = OFF;

  void setup(uint8_t presetIdx, float sampleRate) {
    p = &PRESETS[(presetIdx >= 1 && presetIdx <= PRESET_COUNT) ? presetIdx - 1 : 0];
    rate = sampleRate;
    seed = 0x9e3779b9u;
    n = p->cyl;
    for (uint8_t i = 0; i < n; i++) {
      offs[i] = float(i) / n + 0.003f * gauss();
      cylGain[i] = 1.0f + p->cylSpread * gauss();
      for (uint8_t k = 0; k < 97; k++) jit[i][k] = gauss();
    }
    pipes[0].set(p->pipe[0], p->pipeG, rate);
    pipes[1].set(p->pipe[1], p->pipeG, rate);
    tail.set(p->tail, p->tailG, rate, 0.5f);
    mufDark.set('l', p->mufDark, rate);
    mufBright.set('l', p->mufBright, rate);
    bite.set('b', p->biteHz, rate, 1.2f);
    hp.set('h', 90, rate);
    breathHp.set('h', 700, rate);
    lever = leverS = rpm = theta = load = open = master = t = 0;
    cycle = 0;
    prevThrottle = flare = onLimiter = popsLeft = 0;
    flashPh = 0; sinceCut = 1;
    fire = 1; fireS = 1; cut = false; state = OFF; popLeft = 0;
  }

  // Catches at once with a short rev, so the sound comes with the pull.
  void start() {
    if (state == RUN) return;
    state = RUN;
    if (rpm < 350) rpm = 350;
    flare = 1.0f;
  }
  void stop() { if (state == RUN) state = STOP; }
  bool silent() const { return state == OFF; }

  // For the lights: how hard it revs, and flashes that quicken with the revs. The real firing rate (48-560 a second)
  // would look like steady light, so it's slowed down to 2-6 a second. On the limiter it's the limiter's own stutter.
  float revs() const { return clamp01((rpm - p->idle) / (p->limiter - p->idle)); }
  float flash() const { return sinceCut < 0.15f ? clamp01((fireS - 0.3f) / 0.7f) : expf(-3.0f * flashPh); }

  // Fills out[0..count) with -1..1 samples.
  void block(float* out, uint16_t count) {
    float dt = count / rate;
    float rpm0 = rpm, load0 = load, open0 = open, master0 = master, fire0 = fireS;
    step(dt);
    float drpm = (rpm - rpm0) / count, dload = (load - load0) / count, dopen = (open - open0) / count;
    float dmaster = (master - master0) / count, dfire = (fireS - fire0) / count;
    float rnorm = clamp01((rpm - p->idle) / (p->limiter - p->idle));
    float lope = p->lope * (1.0f - 0.7f * rnorm) * (1.0f - 0.5f * load);
    float popRate = popsLeft > 0 ? p->crackle * 18.0f * clamp01(popsLeft * 2) / rate : 0;
    float r = rpm0, l = load0, o = open0, m = master0, f = fire0;
    for (uint16_t s = 0; s < count; s++) {
      r += drpm; l += dload; o += dopen; m += dmaster; f += dfire;
      float cps = (r > 60 ? r : 60) / 120.0f;               // engine cycles per second (two turns)
      // Phase and cycle count are kept apart: one big float would be too coarse and blur the note
      theta += cps / rate;
      if (theta >= 1.0f) { theta -= 1.0f; if (++cycle >= 97) cycle = 0; }
      float period = 1.0f / cps;
      float tau = p->pulse * period;
      tau = tau < 0.0003f ? 0.0003f : (tau > 0.0012f ? 0.0012f : tau);
      float perTau = period / tau;
      float bank[2] = {0, 0};
      for (uint8_t i = 0; i < n; i++) {
        float ph = theta - offs[i];
        uint8_t k = cycle;
        if (ph < 0) { ph += 1.0f; k = k ? k - 1 : 96; }
        float u = ph * perTau;                              // time since the valve opened, in decay times
        if (u >= 9.0f) continue;
        float env = expf(-u) - 0.3f * expf(-0.4f * u);      // sharp blow-down, then a softer suck-back
        if (u < 0.35f) { float x = u / 0.35f; env *= x * x * (3.0f - 2.0f * x); }
        float j = 1.0f + lope * jit[i][k];
        bank[p->bank[i] & 1] += env * cylGain[i] * (j > 0.3f ? j : 0.3f);
      }
      float level = (0.22f + 0.78f * l) * f;
      // gas noise follows the pulses, so it's heard as part of the note and not as hiss on top
      float puff = fabsf(bank[0]) + fabsf(bank[1]);
      float hiss = breathHp.run(gauss()) * puff * p->breath * (0.3f + 0.7f * o);
      bank[0] = (bank[0] + hiss) * level;
      bank[1] = (bank[1] - hiss) * level;
      // overrun crackles: short noise bursts into the exhaust
      if (popRate > 0 && popLeft == 0 && uniform() < popRate) {
        popLeft = popLen = uint16_t(rate * (0.002f + 0.004f * uniform()));
        popAmp = 0.5f + 0.7f * uniform();
        popBank = uniform() < 0.5f ? 0 : 1;
      }
      if (popLeft) {
        bank[popBank] += gauss() * popAmp * expf(-4.0f * float(popLen - popLeft) / popLen);
        popLeft--;
      }
      float ex = pipes[0].run(bank[0]) + pipes[1].run(bank[1]);
      float bright = 0.25f + 0.75f * o;
      ex = mufDark.run(ex) * (1.0f - bright) + mufBright.run(ex) * bright + bite.run(ex) * p->bite * bright;
      ex = tail.run(ex);
      // Saturate first, then cut the lows: their overtones stay, so a small speaker still sounds deep
      out[s] = clamp1(hp.run(soft(ex * p->drive)) * p->gain) * m;
    }
  }

 private:
  const Preset* p = &PRESETS[0];
  float rate = 22050;
  uint8_t n = 8;
  float offs[8], cylGain[8], jit[8][97];
  Pipe pipes[2], tail;
  Biquad mufDark, mufBright, bite, hp, breathHp;
  uint8_t cycle = 0;                // engine cycles, 0..96, picks the variation
  float leverS = 0, rpm = 0, theta = 0, load = 0, open = 0, master = 0, t = 0;
  float prevThrottle = 0, flare = 0, onLimiter = 0, popsLeft = 0, fire = 1, fireS = 1;
  float flashPh = 0, sinceCut = 1;
  bool cut = false;
  uint16_t popLeft = 0, popLen = 1;
  float popAmp = 1;
  uint8_t popBank = 0;
  uint32_t seed = 1;

  inline float uniform() {                                  // xorshift32, 0..1
    seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
    return (seed >> 8) * (1.0f / 16777216.0f);
  }
  inline float gauss() { return (uniform() + uniform() + uniform() - 1.5f) * 2.0f; }  // ~N(0,1)

  static inline float clamp01(float x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
  static inline float clamp1(float x) { return x < -1 ? -1 : (x > 1 ? 1 : x); }
  static inline float soft(float x) {                       // close to tanh, much cheaper
    if (x > 3) return 1;
    if (x < -3) return -1;
    return x * (27 + x * x) / (27 + 9 * x * x);
  }

  // Engine mechanics, once per block.
  void step(float dt) {
    t += dt;
    leverS += (clamp01(lever) - leverS) * clamp01(dt * 30);
    float throttle = state == RUN ? powf(leverS, 0.85f) : 0;
    fire = 1;
    if (state == RUN) {
      float idle = p->idle * (1 + 0.02f * sinf(3.77f * t) + 0.012f * sinf(10.7f * t));
      if (flare > 0) {                                        // the catch: a short rev when it starts
        if (throttle < 0.4f * flare) throttle = 0.4f * flare;
        flare -= dt / 0.5f;
      }
      float top = p->limiter + 600;
      float target = idle + throttle * (top - idle);
      // Held flat out: a few bounces off the limiter, then hold just below it, wandering a little
      if (onLimiter > 0.5f) {
        float hold = p->limiter * (0.93f + 0.012f * sinf(4.4f * t) + 0.008f * sinf(11.3f * t));
        if (target > hold) target = hold;
        if (throttle < 0.8f) onLimiter = 0;
      } else if (cut || rpm >= p->limiter) onLimiter += dt;
      if (cut) {
        rpm -= p->maxDecel * dt;                               // no fuel: nothing pulls it back up
      } else if (target > rpm) {
        float torque = 0.65f + 0.35f * sinf((float)M_PI * clamp01(rpm / top));
        float a = (target - rpm) * p->rise, mx = p->maxAccel * torque;
        rpm += (a < mx ? a : mx) * dt;
      } else {
        float a = (target - rpm) * p->fall;
        rpm += (a > -p->maxDecel ? a : -p->maxDecel) * dt;
      }
      // The limiter cuts the fuel until the revs have dropped. Only the pulses get weaker: the throttle is still
      // open, so the exhaust stays as bright and it stutters instead of going dull.
      if (rpm >= p->limiter) cut = true;
      else if (cut && rpm < p->limiter - 300) cut = false;
      if (cut) fire = 0.3f;
      if (prevThrottle - throttle > 2.0f * dt && rpm > 2800 && prevThrottle > 0.4f) {   // let go at high revs
        float pl = 0.5f + 0.8f * uniform();
        if (pl > popsLeft) popsLeft = pl;
      }
      popsLeft -= dt; if (popsLeft < 0) popsLeft = 0;
      float want = 0.12f + 0.6f * throttle + 0.5f * clamp01((target - rpm) / 2500.0f);
      if (throttle < 0.05f && rpm > idle * 1.3f) want = 0.08f;   // engine braking
      load += (clamp01(want) - load) * clamp01(dt * 18);
      rpm *= 1.0f + 0.0025f * gauss();                          // never perfectly steady, or it sounds like an organ
    }
    if (state != RUN) load += (0 - load) * clamp01(dt * 18);
    open += (throttle - open) * clamp01(dt * 18);
    fireS += (fire - fireS) * clamp01(dt * 60);
    sinceCut = cut ? 0 : sinceCut + dt;
    flashPh += (2.0f + 4.0f * revs()) * dt;
    if (flashPh >= 1.0f || sinceCut < 0.15f) flashPh = 0;
    prevThrottle = throttle;
    if (state == RUN) master = clamp01(master + dt / 0.04f);
    else {                                                    // tap closed: gone in 0.05 s, just no click
      master = clamp01(master - dt / 0.05f);
      if (master <= 0) state = OFF;
    }
  }
};

}  // namespace EngineSynth
