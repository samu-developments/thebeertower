// Car engine sound whose revs follow the tap lever, made live on the ESP32 for the column speaker.
// The same model as firmware/pi-speaker/engine.py (see the notes there): exhaust pulses in firing order ->
// exhaust pipes (comb filters) -> muffler that opens with load -> tailpipe; intake roar, valve ticks,
// a flywheel-like rpm, rev limiter, overrun crackles and a starter crank. Keep the two in step.
#pragma once
#include <math.h>
#include <stdint.h>
#include <string.h>

namespace EngineSynth {

struct Preset {
  const char* name;
  uint8_t cyl;
  uint8_t bank[8];                  // exhaust bank of each cylinder, in firing order
  float idle, limiter;
  float pipe[2], pipeG, tail, tailG;
  float mufDark, mufBright;
  float pulse, lope, cylSpread, intake, mech;
  float rise, fall, maxAccel, maxDecel, crackle, drive, gain;
};

static const Preset PRESETS[] = {
  { "v8", 8, {0,1,1,0,1,0,0,1}, 720, 6400, {0.95f,1.12f}, -0.6f, 2.6f, -0.35f, 380, 1700,
    0.20f, 0.30f, 0.07f, 0.18f, 0.035f, 6.5f, 2.6f, 11000, 6000, 1.0f, 1.8f, 0.9f },
  { "i4", 4, {0,1,0,1}, 880, 7300, {0.75f,0.80f}, -0.55f, 2.2f, -0.4f, 650, 2800,
    0.16f, 0.12f, 0.05f, 0.32f, 0.05f, 8.0f, 3.2f, 15000, 7000, 0.8f, 2.2f, 0.85f },
  { "i6", 6, {0,1,0,1,0,1}, 800, 7000, {0.85f,0.85f}, -0.5f, 2.4f, -0.35f, 550, 2600,
    0.17f, 0.10f, 0.04f, 0.25f, 0.04f, 7.0f, 2.9f, 13000, 6500, 0.6f, 2.0f, 0.85f },
  { "flat6", 6, {0,1,0,1,0,1}, 900, 8400, {0.55f,0.62f}, -0.6f, 1.6f, -0.45f, 800, 3600,
    0.15f, 0.10f, 0.05f, 0.38f, 0.06f, 8.5f, 3.4f, 16000, 7500, 0.7f, 2.4f, 0.8f },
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
  enum State : uint8_t { OFF, CRANK, RUN, STOP };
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
    // a 2nd-order Butterworth band-pass is two biquads; one high + one low-pass is close enough here
    mufDark.set('l', p->mufDark, rate);
    mufBright.set('l', p->mufBright, rate);
    hp.set('h', 35, rate);
    inHp.set('h', 300, rate);
    inLp.set('l', 1900, rate);
    mechHp.set('h', 3200, rate);
    stHp.set('h', 120, rate);
    stLp.set('l', 900, rate);
    envA = expf(-2.0f * (float)M_PI * 40.0f / rate);
    lever = leverS = rpm = theta = load = master = t = 0;
    prevThrottle = flare = onLimiter = popsLeft = 0;
    fire = 0; cut = false; state = OFF; stateT = 0; ienv = 0; whinePh = 0;
  }

  void start(bool crank) {
    if (state == CRANK || state == RUN) return;
    state = crank ? CRANK : RUN;
    stateT = 0;
    if (!crank && rpm < p->idle) rpm = p->idle;
  }
  void stop() { if (state == CRANK || state == RUN) { state = STOP; stateT = 0; } }
  bool silent() const { return state == OFF && master < 1e-4f; }

  // Fills out[0..count) with -1..1 samples.
  void block(float* out, uint16_t count) {
    float dt = count / rate;
    float rpm0 = rpm, load0 = load, master0 = master;
    float throttle = step(dt);
    float drpm = (rpm - rpm0) / count, dload = (load - load0) / count, dmaster = (master - master0) / count;
    float rnorm = (rpm - p->idle) / (p->limiter - p->idle);
    rnorm = rnorm < 0 ? 0 : (rnorm > 1 ? 1 : rnorm);
    float lope = p->lope * (1.0f - 0.8f * rnorm) * (0.4f + 0.6f * (1.0f - load));
    float rpmTop = rpm / p->limiter; if (rpmTop > 1) rpmTop = 1;
    float popRate = (popsLeft > 0 && p->crackle > 0) ? p->crackle * 18.0f * (popsLeft * 2 > 1 ? 1 : popsLeft * 2) / rate : 0;
    bool running = state == RUN, cranking = state == CRANK;
    float r = rpm0, l = load0, m = master0;
    for (uint16_t s = 0; s < count; s++) {
      r += drpm; l += dload; m += dmaster;
      float cyc = (r > 1e-3f ? r : 1e-3f) / 120.0f;        // engine cycles per second (two turns)
      theta += cyc / rate;
      if (theta >= 997.0f) theta -= 997.0f;
      float period = 1.0f / cyc;
      float dur = p->pulse * period;
      dur = dur < 0.0014f ? 0.0014f : (dur > 0.009f ? 0.009f : dur);
      float level = (0.1f + 0.9f * l) * (0.4f + 0.6f * rpmTop);
      float bank[2] = {0, 0};
      for (uint8_t i = 0; i < n; i++) {
        float ph = theta - offs[i];
        float k = floorf(ph);
        float u = (ph - k) * period / dur;
        if (u >= 2.2f) continue;
        float env;
        if (u < 0.15f) { float x = u / 0.15f; env = x * x * (3.0f - 2.0f * x); }   // sharp rise
        else {
          float v = (u - 0.6f) / 1.6f; v = v < 0 ? 0 : (v > 1 ? 1 : v);
          env = expf(-(u - 0.15f) * 2.6f) - 0.18f * sinf((float)M_PI * v);          // decay, small suck-back
        }
        int ki = ((int)k % 97 + 97) % 97;
        float j = 1.0f + lope * jit[i][ki];
        float a = level * cylGain[i] * (j > 0.2f ? j : 0.2f);
        if (fire < 1.0f && jit[i][(ki + 31) % 97] > -0.6f + 1.6f * fire) a *= 0.08f;  // misfires
        bank[p->bank[i] & 1] += env * a;
      }
      // overrun crackles: short noise bursts into the exhaust
      if (popRate > 0 && popLeft == 0 && uniform() < popRate) {
        popLeft = popLen = uint16_t(rate * (0.002f + 0.004f * uniform()));
        popAmp = 0.6f + uniform();
        popBank = uniform() < 0.5f ? 0 : 1;
      }
      if (popLeft) {
        float e = expf(-float(popLen - popLeft) / (popLen / 4.0f));
        bank[popBank] += gauss() * e * popAmp;
        popLeft--;
      }
      float ex = pipes[0].run(bank[0]) + pipes[1].run(bank[1]);
      float bright = 0.15f + 0.85f * l; if (bright > 1) bright = 1;
      ex = mufDark.run(ex) * (1.0f - bright) + mufBright.run(ex) * bright;
      ex = tail.run(ex) * 2.2f;
      // intake roar: noise shaped by the intake strokes
      float ip = sinf(2.0f * (float)M_PI * (theta * n + 0.5f));
      ip = ip > 0 ? ip * ip : 0;
      ienv = ienv * envA + (1.0f - envA) * ip;
      float noise = gauss();
      float intake = inLp.run(inHp.run(noise)) * ienv * p->intake * (0.05f + throttle) * (0.15f + rnorm);
      float mech = running ? mechHp.run(gauss()) * p->mech * (0.15f + rnorm) : 0;
      float o = ex + 2.0f * intake + mech;
      if (cranking) {                                          // starter motor whine
        float tt = t - dt + s / rate;
        whinePh += (160.0f + 25.0f * sinf(2.0f * (float)M_PI * 4.0f * tt)) / rate;
        if (whinePh >= 1.0f) whinePh -= 1.0f;
        o += stLp.run(stHp.run((whinePh < 0.5f ? 0.06f : -0.06f) + 0.02f * noise)) * 1.5f;
      }
      o = hp.run(o);
      out[s] = tanhf(o * p->drive) / tanhf(p->drive) * p->gain * m;
    }
  }

 private:
  const Preset* p = &PRESETS[0];
  float rate = 22050;
  uint8_t n = 8;
  float offs[8], cylGain[8], jit[8][97];
  Pipe pipes[2], tail;
  Biquad mufDark, mufBright, hp, inHp, inLp, mechHp, stHp, stLp;
  float envA = 0, ienv = 0, whinePh = 0;
  float leverS = 0, rpm = 0, theta = 0, load = 0, master = 0, t = 0, stateT = 0;
  float prevThrottle = 0, flare = 0, onLimiter = 0, popsLeft = 0, fire = 0;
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

  // Engine mechanics, once per block. Returns the throttle.
  float step(float dt) {
    stateT += dt;
    t += dt;
    float lv = lever; lv = lv < 0 ? 0 : (lv > 1 ? 1 : lv);
    float k = dt * 30; leverS += (lv - leverS) * (k > 1 ? 1 : k);
    float throttle = powf(leverS, 0.85f);
    float idle = p->idle * (1 + 0.02f * sinf(2 * (float)M_PI * 0.6f * t) + 0.012f * sinf(2 * (float)M_PI * 1.7f * t));
    float f = 1.0f, target = 0;
    float k12 = dt * 12 > 1 ? 1 : dt * 12, k18 = dt * 18 > 1 ? 1 : dt * 18, k10 = dt * 10 > 1 ? 1 : dt * 10;
    if (state == CRANK) {
      throttle = 0; f = 0;
      rpm += (230.0f - rpm) * k12;
      if (stateT >= 0.3f) { state = RUN; stateT = 0; flare = 1.0f; }
    } else if (state == STOP) {
      throttle = 0; f = 0;
      rpm -= (900.0f + rpm * 1.6f) * dt;
      if (rpm < 60) { rpm = 0; state = OFF; stateT = 0; }
    } else if (state == OFF) {
      rpm = 0; throttle = 0; f = 0;
    }
    if (state == RUN) {
      if (flare > 0) {                                          // catch: a short rev flare after the start
        if (throttle < 0.35f * flare) throttle = 0.35f * flare;
        flare -= dt / 0.6f; if (flare < 0) flare = 0;
      }
      float top = p->limiter + 600;
      target = idle + throttle * (top - idle);
      // held flat out: bounce off the limiter for a moment, then ease off just below it
      if (onLimiter > 1.3f) {
        if (target > p->limiter - 350) target = p->limiter - 350;
        if (throttle < 0.8f) onLimiter = 0;
      } else if (target > p->limiter) onLimiter += dt;
      else onLimiter = 0;
      if (target > rpm) {
        float torque = 0.65f + 0.35f * sinf((float)M_PI * (rpm / top < 1 ? rpm / top : 1));
        float a = (target - rpm) * p->rise, mx = p->maxAccel * torque;
        rpm += (a < mx ? a : mx) * dt;
      } else {
        float a = (target - rpm) * p->fall;
        rpm += (a > -p->maxDecel ? a : -p->maxDecel) * dt;
      }
      if (rpm >= p->limiter) cut = true;
      else if (cut && rpm < p->limiter - 220) cut = false;
      if (cut) { rpm -= p->maxDecel * 0.9f * dt; f = 0.1f; }
      if (prevThrottle - throttle > 0.25f * dt * 8 && rpm > 2800 && prevThrottle > 0.4f) {
        float pl = 0.5f + 0.8f * uniform();
        if (pl > popsLeft) popsLeft = pl;
      }
      popsLeft -= dt; if (popsLeft < 0) popsLeft = 0;
      float pulling = (target - rpm) / 2500.0f; pulling = pulling < 0 ? 0 : (pulling > 1 ? 1 : pulling);
      float ld = 0.12f + 0.6f * throttle + 0.5f * pulling;
      if (throttle < 0.05f && rpm > idle * 1.3f) ld = 0.08f;   // engine braking: thin, popping overrun
      if (ld > 1) ld = 1;
      load += (ld * f - load) * k18;
    } else {
      load += ((state == CRANK ? 0.04f : 0.0f) - load) * k18;
    }
    prevThrottle = throttle;
    fire = f;
    float want = state == OFF ? 0.0f : 1.0f;
    if (state == STOP) want = rpm / 400.0f < 1 ? rpm / 400.0f : 1;
    master += (want - master) * k10;
    return throttle;
  }
};

}  // namespace EngineSynth
