#include "wled.h"

/*
 * Beer level usermod for the beer tower.
 *
 * Three bar load cells between the foot and the column carry everything above them: the column,
 * bearing, cup, tower and beer. They are wired in parallel to one HX711. The weight above the
 * empty-tower tare is the beer, so the usermod knows how much is left.
 *
 * - The level follows a straight line fitted to the last 2 s (trend filter): a steady fall (a pour) shows at once,
 *   jitter (deadbandMl) and jumps (knocks, a hand, the lever's push) don't. Tare and calibrate use a settled
 *   reading: the spread over the last second must be under stableGrams.
 *   Pulling the lever and turning the tower show up as noise and are ignored.
 * - After a pour (the level drops by more than gaugeMinMl and settles) the ring shows a fuel
 *   gauge for gaugeMs: one LED per twelfth of the tower, green when full, red when nearly empty.
 * - Dropping under lowPercent: the halo flashes red for a few seconds and lowSound plays (a low
 *   beep without the file). After that the whole halo blinks red briefly every 3 seconds.
 * - Refilling (the weight rises steadily by refillStartMl for 3 s, with the tap closed for 3 s): the halo shows the % full and a beep
 *   rises in pitch every 5 %. At fullPercent the halo goes green for fullMs and fullSound plays
 *   (a ding without the file). Sounds go through tap_pour's speaker.
 * - GET /api/level returns the level as JSON, for the pour stats page.
 * - beerLevelMl() gives tap_pour the level, so it can measure each pour as the weight drop.
 *
 * Setup (Config -> Usermods -> BeerLevel): with the tower seated and EMPTY, tick "tare" and save.
 * Then pour in a known amount of water (1000 g = 1 litre), wait a few seconds, enter it as
 * calGrams and save. Both checkboxes clear themselves.
 */

namespace BeerLevel {
  volatile float ml = NAN;            // NAN while untared, uncalibrated or settling
}

// Read by tap_pour through a weak declaration, so either usermod builds without the other.
extern "C" float beerLevelMl() { return BeerLevel::ml; }
// From tap_pour, if it is built in with a speaker.
extern "C" bool tapPlaySound(const char* path) __attribute__((weak));
extern "C" bool tapPlayTone(uint16_t hz, uint16_t ms, bool bell) __attribute__((weak));
extern "C" bool tapPouring() __attribute__((weak));

class BeerLevelUsermod : public Usermod {

  private:
    static const uint8_t WINDOW = 10;   // HX711 runs at 10 samples/s, so one second

    bool enabled = true;
    bool initDone = false;
    bool apiDone = false;
    int8_t doutPin = 39;
    int8_t sckPin = 40;
    int32_t tareRaw = 0;                // reading with the empty tower seated, 0 = not tared
    float rawPerGram = 143.0f;          // about right for 3 TAL220B 5 kg cells at 3.3 V; calibrate
    float density = 1.01f;              // g per ml, beer
    uint16_t capacityMl = 3300;         // a full tower (3.3 l)
    uint8_t lowPercent = 15;
    uint16_t stableGrams = 8;           // max spread over one second for a settled reading (tare / calibrate)
    // Trend filter (2026-12-21): the level follows small steady changes (a pour draining it) at once, but not jitter.
    // A straight line is fitted to the last 2 s; while the readings sit close to that line the level follows it.
    // A knock, a hand or the lever being pulled throws readings off the line: those moments are skipped, so their
    // jump never gets into the level. Once the tap has been closed 3 s the level re-anchors to the true weight.
    uint8_t jitterGrams = 3;            // RMS scatter around the line that still counts as clean (noise ~1-2 g)
    uint8_t deadbandMl = 3;             // a steady level only moves by at least this, so it doesn't flicker
    bool gauge = true;
    uint16_t gaugeMs = 4000;
    uint16_t gaugeMinMl = 30;
    bool lowBlink = true;
    String lowSound = "/low.wav";
    bool refillShow = true;             // % on the halo and rising beeps while refilling
    uint16_t refillStartMl = 150;       // rise that counts as a refill (more than a hand on the tower)
    uint8_t fullPercent = 97;
    uint16_t fullMs = 3000;
    String fullSound = "/full.wav";

    float liveMl = NAN;                 // unsettled level, follows a refill as it happens
    bool refilling = false, lowArmed = true, fullArmed = true;
    unsigned long riseSince = 0, lastRise = 0, fullUntil = 0, lowFlashUntil = 0, quietSince = 0, fullSince = 0;
    float riseLow = NAN;                // lowest level seen while the rise was being confirmed
    uint8_t tonePct = 0;

    int32_t samples[WINDOW] = {0};
    uint8_t count = 0, head = 0;
    int32_t lastRaw = 0;
    int32_t stableRaw = 0;
    bool stable = false;
    float shownMl = NAN;                // level at the last gauge or boot
    unsigned long gaugeUntil = 0;

    static const uint8_t FIT_N = 20;    // 2 s of medians at 10 samples/s
    float fitBuf[FIT_N] = {0};          // grams, median of the last 3 samples each
    uint8_t fitCount = 0, fitHead = 0;
    float prevFit = NAN, trackG = NAN;  // trackG: the level in grams the trend filter shows
    bool prevClean = false;
    uint16_t gapSamples = 0;            // samples off the line since the last clean one
    float slopeG = 0.0f, scatterG = 0.0f;
    unsigned long quietFrom = 0;

    static const char _name[];

    // HX711 bit-bang: 24 bits MSB first, then one more pulse for channel A, gain 128.
    // SCK high for more than 60 us powers the chip down, so the pulses run with interrupts off.
    int32_t readHx711() {
      uint32_t v = 0;
      static portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;
      portENTER_CRITICAL(&mux);
      for (uint8_t i = 0; i < 25; i++) {
        digitalWrite(sckPin, HIGH);
        delayMicroseconds(1);
        if (i < 24) v = (v << 1) | digitalRead(doutPin);
        digitalWrite(sckPin, LOW);
        delayMicroseconds(1);
      }
      portEXIT_CRITICAL(&mux);
      if (v & 0x800000) v |= 0xFF000000;   // sign-extend
      return int32_t(v);
    }

    bool calibrated() { return tareRaw != 0 && rawPerGram > 0.0f; }

    float rawToMl(int32_t raw) { return (raw - tareRaw) / rawPerGram / density; }

    uint8_t pctOf(float ml) {
      if (isnan(ml) || !capacityMl) return 0;
      return constrain(int(ml * 100.0f / capacityMl + 0.5f), 0, 100);
    }
    uint8_t percent() { return pctOf(BeerLevel::ml); }

    void sound(const String& file, uint16_t hz, uint16_t ms, bool bell) {
      if (tapPlaySound && file.length() && tapPlaySound(file.c_str())) return;
      if (tapPlayTone) tapPlayTone(hz, ms, bell);
    }

    // Follows the unsettled weight, so a refill shows while the beer goes in. Filters against
    // things that also add weight for a moment: the lever being pulled (and 3 s after), a hand or
    // glass leaning on the tower, knocks. live is the median of the last second, so single spikes
    // don't count; a refill must rise steadily for 3 s, never dip back, and stay believable.
    void trackRefill(float live) {
      liveMl = live;
      unsigned long now = millis();
      bool tap = tapPouring && tapPouring();
      if (tap) quietSince = 0;
      else if (!quietSince) quietSince = now;
      bool quiet = quietSince && now - quietSince > 3000;
      bool believable = live <= capacityMl * 1.15f;            // more than a full tower: someone's leaning on it
      if (!refilling) {
        if (!refillShow || isnan(shownMl) || !quiet || !believable || live < shownMl + refillStartMl) {
          riseSince = 0;
          return;
        }
        if (!riseSince) { riseSince = now; riseLow = live; }
        if (live < riseLow - 20.0f) { riseSince = 0; return; }  // went back down: not beer going in
        riseLow = max(riseLow, live - 40.0f);                    // must keep climbing (pouring wobbles ~40 ml)
        if (now - riseSince < 3000) return;
        refilling = true;
        lastRise = now;
        fullSince = 0;
        tonePct = pctOf(shownMl) / 5 * 5;
      }
      if (tap || !believable) { refilling = false; riseSince = 0; return; }   // lever pulled or a lean: stop showing
      uint8_t p = pctOf(live);
      if (p >= tonePct + 5) {                   // every 5 % up: a beep, higher the fuller it is
        tonePct = p / 5 * 5;
        lastRise = now;
        if (tapPlayTone) tapPlayTone(300 + 9 * p, 120, false);
      }
      if (p >= fullPercent && !fullSince) fullSince = now;
      if (p < fullPercent) fullSince = 0;
      if (fullSince && now - fullSince >= 1500 && fullArmed) {   // full for 1.5 s, not a slosh
        fullArmed = false;
        refilling = false;
        fullUntil = now + fullMs;
        sound(fullSound, 1320, 900, true);
      } else if (now - lastRise > 8000) {
        refilling = false;                       // stopped filling before full
      }
    }

    // The trend filter, once per sample. Returns true when the level changed.
    bool trend() {
      int n0 = (head + WINDOW - 1) % WINDOW, n1 = (head + WINDOW - 2) % WINDOW, n2 = (head + WINDOW - 3) % WINDOW;
      int32_t a = samples[n0], b = samples[n1], c = samples[n2];
      int32_t med = max(min(a, b), min(max(a, b), c));             // median of 3: a single spike is gone
      fitBuf[fitHead] = (med - tareRaw) / rawPerGram;
      fitHead = (fitHead + 1) % FIT_N;
      if (fitCount < FIT_N) { fitCount++; return false; }
      // least squares line over the last 2 s, t in seconds, oldest first
      float st = 0, sy = 0, stt = 0, sty = 0;
      for (uint8_t i = 0; i < FIT_N; i++) {
        float t = i / 10.0f, y = fitBuf[(fitHead + i) % FIT_N];
        st += t; sy += y; stt += t * t; sty += t * y;
      }
      float den = FIT_N * stt - st * st;
      float k = (FIT_N * sty - st * sy) / den, off = (sy - k * st) / FIT_N;
      float sse = 0;
      for (uint8_t i = 0; i < FIT_N; i++) { float e = fitBuf[(fitHead + i) % FIT_N] - (off + k * i / 10.0f); sse += e * e; }
      scatterG = sqrtf(sse / FIT_N);
      slopeG = k;
      float fitNow = off + k * (FIT_N - 1) / 10.0f;
      bool clean = scatterG <= jitterGrams;
      unsigned long now = millis();
      bool tap = tapPouring && tapPouring();
      if (tap) quietFrom = 0; else if (!quietFrom) quietFrom = now;
      bool quiet = quietFrom && now - quietFrom > 3000;
      float before = trackG;
      bool trending = fabsf(k) >= 2.0f;                            // 2 g/s and up is a real change
      if (clean && (quiet || !trending || isnan(trackG))) {
        // the weight sits on its line and nothing is draining (or the tap's long closed): the real level.
        // A steady level is held within the deadband; a trend is followed straight away.
        if (isnan(trackG) || trending || fabsf(fitNow - trackG) >= deadbandMl * density) trackG = fitNow;
      } else if (clean && prevClean && !isnan(prevFit)) {
        trackG += fitNow - prevFit;                                // pouring: follow the steady fall, skip the jumps
      } else if (clean && !isnan(trackG) && gapSamples) {
        trackG += k * gapSamples / 10.0f;                          // back on a line after a jump: the beer kept
      }                                                            // draining at this rate meanwhile
      gapSamples = clean ? 0 : min<uint16_t>(gapSamples + 1, 600);
      prevFit = fitNow;
      prevClean = clean;
      return trackG != before || isnan(BeerLevel::ml);
    }

    void addSample(int32_t raw) {
      lastRaw = raw;
      samples[head] = raw;
      head = (head + 1) % WINDOW;
      if (count < WINDOW) count++;
      if (count < WINDOW) return;

      int32_t lo = samples[0], hi = samples[0];
      int64_t sum = 0;
      for (uint8_t i = 0; i < WINDOW; i++) {
        lo = min(lo, samples[i]);
        hi = max(hi, samples[i]);
        sum += samples[i];
      }
      if (calibrated()) {
        int32_t sorted[WINDOW];
        memcpy(sorted, samples, sizeof(sorted));
        std::sort(sorted, sorted + WINDOW);
        trackRefill(max(0.0f, rawToMl(sorted[WINDOW / 2])));    // median: one bump doesn't move it
      }
      stable = rawPerGram > 0.0f && (hi - lo) / rawPerGram <= stableGrams;
      if (stable) stableRaw = int32_t(sum / WINDOW);
      if (!calibrated()) return;
      if (!trend()) return;

      float now = max(0.0f, trackG / density);
      BeerLevel::ml = now;
      uint8_t p = percent();
      if (p < lowPercent && lowArmed && !(tapPouring && tapPouring())) {          // just went low: flash and warn once
        lowArmed = false;
        lowFlashUntil = millis() + 4000;
        sound(lowSound, 330, 700, false);
      }
      if (p >= lowPercent + 5) lowArmed = true;
      if (p < fullPercent - 5) fullArmed = true;
      bool quiet = quietFrom && millis() - quietFrom > 3000;
      if (isnan(shownMl) || now > shownMl) shownMl = now;     // refilled: no gauge, just follow
      else if (quiet && shownMl - now >= gaugeMinMl) {        // a pour has settled
        shownMl = now;
        if (gauge) gaugeUntil = millis() + gaugeMs;
      }
    }

    void setupApi() {
      if (apiDone) return;
      server.on(F("/api/level"), HTTP_GET, [this](AsyncWebServerRequest* request) {
        AsyncJsonResponse* response = new AsyncJsonResponse(false);
        JsonObject root = response->getRoot();
        if (isnan(BeerLevel::ml)) { root["ml"] = nullptr; root["pct"] = nullptr; }
        else { root["ml"] = int(BeerLevel::ml + 0.5f); root["pct"] = percent(); }
        root["capacityMl"] = capacityMl;
        root["raw"] = lastRaw;
        root["grams"] = calibrated() ? (stableRaw - tareRaw) / rawPerGram : 0.0f;
        root["stable"] = stable;
        root["trend"] = roundf(slopeG / density * 10.0f) / 10.0f;   // ml/s, negative while it drains
        root["scatter"] = roundf(scatterG * 10.0f) / 10.0f;         // g around the line, jitter
        root["tared"] = calibrated();
        root["low"] = !isnan(BeerLevel::ml) && percent() < lowPercent;
        root["refilling"] = refilling;
        if (refilling) root["livePct"] = pctOf(liveMl);
        if (calibrated() && !isnan(liveMl)) root["liveMl"] = int(liveMl + 0.5f);   // unsettled, for the Sensors panel
        response->setLength();
        request->send(response);
      });
      apiDone = true;
    }

  public:
    void setup() override {
      managed_pin_type pins[] = { { doutPin, false }, { sckPin, true } };
      if (doutPin < 0 || sckPin < 0 || !PinManager::allocateMultiplePins(pins, 2, PinOwner::UM_Unspecified)) {
        doutPin = sckPin = -1;
      } else {
        pinMode(doutPin, INPUT);
        pinMode(sckPin, OUTPUT);
        digitalWrite(sckPin, LOW);
      }
      initDone = true;
    }

    void connected() override { setupApi(); }

    void loop() override {
      if (!enabled || doutPin < 0) return;
      if (digitalRead(doutPin) == LOW) addSample(readHx711());   // low = a new sample is ready
    }

    void handleOverlayDraw() override {
      if (!enabled) return;
      // Everything here goes round segment 0, the halo, so the cup LEDs keep their effect.
      Segment& seg = strip.getSegment(0);
      unsigned first = seg.start, n = seg.stop > seg.start ? seg.stop - seg.start : 0;
      if (!n) return;
      unsigned long now = millis();
      if (fullUntil && long(fullUntil - now) > 0) {             // full: all green
        for (unsigned i = 0; i < n; i++) strip.setPixelColor(first + i, RGBW32(0, 255, 40, 0));
        return;
      }
      fullUntil = 0;
      if (refilling) {                                           // refilling: % full, gold on dim
        uint8_t p = pctOf(liveMl);
        unsigned lit = (p * n + 99) / 100;
        for (unsigned i = 0; i < n; i++) strip.setPixelColor(first + i, i < lit ? RGBW32(255, 170, 20, 0) : RGBW32(12, 8, 2, 0));
        return;
      }
      if (lowFlashUntil && long(lowFlashUntil - now) > 0) {     // just went low: fast red flashing
        uint32_t c = (now / 200) % 2 ? RGBW32(255, 0, 0, 0) : 0;
        for (unsigned i = 0; i < n; i++) strip.setPixelColor(first + i, c);
        return;
      }
      lowFlashUntil = 0;
      if (isnan(BeerLevel::ml) || !stable) return;
      uint8_t pct = percent();
      if (gaugeUntil && millis() < gaugeUntil) {
        unsigned lit = (pct * n + 99) / 100;
        uint32_t c = RGBW32(255 - pct * 255 / 100, pct * 255 / 100, 0, 0);
        for (unsigned i = 0; i < n; i++) strip.setPixelColor(first + i, i < lit ? c : 0);
        return;
      }
      gaugeUntil = 0;
      if (lowBlink && pct < lowPercent && now % 3000 < 250)
        for (unsigned i = 0; i < n; i++) strip.setPixelColor(first + i, RGBW32(255, 0, 0, 0));
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray level = user.createNestedArray(F("Beer left"));
      if (doutPin < 0) level.add(F("no HX711, check the pins"));
      else if (!calibrated()) level.add(F("not tared yet"));
      else if (isnan(BeerLevel::ml)) level.add(F("settling"));
      else {
        level.add(int(BeerLevel::ml + 0.5f));
        level.add(String(F(" ml (")) + percent() + F(" %)"));
      }
      JsonArray raw = user.createNestedArray(F("Scale raw (tare)"));
      raw.add(lastRaw);
      raw.add(String(F(" (")) + tareRaw + (stable ? F(", settled)") : F(", moving)")));
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"] = enabled;
      top["doutPin"] = doutPin;
      top["sckPin"] = sckPin;
      top["tare"] = false;
      top["calGrams"] = 0;
      top["tareRaw"] = tareRaw;
      top["rawPerGram"] = rawPerGram;
      top["density"] = density;
      top["capacityMl"] = capacityMl;
      top["lowPercent"] = lowPercent;
      top["stableGrams"] = stableGrams;
      top["jitterGrams"] = jitterGrams;
      top["deadbandMl"] = deadbandMl;
      top["gauge"] = gauge;
      top["gaugeMs"] = gaugeMs;
      top["gaugeMinMl"] = gaugeMinMl;
      top["lowBlink"] = lowBlink;
      top["lowSound"] = lowSound;
      top["refillShow"] = refillShow;
      top["refillStartMl"] = refillStartMl;
      top["fullPercent"] = fullPercent;
      top["fullMs"] = fullMs;
      top["fullSound"] = fullSound;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool complete = !top.isNull();
      int8_t oldDout = doutPin, oldSck = sckPin;
      bool tare = false;
      float calGrams = 0.0f;
      complete &= getJsonValue(top["enabled"], enabled, true);
      complete &= getJsonValue(top["doutPin"], doutPin, 39);
      complete &= getJsonValue(top["sckPin"], sckPin, 40);
      getJsonValue(top["tare"], tare, false);
      getJsonValue(top["calGrams"], calGrams, 0.0f);
      complete &= getJsonValue(top["tareRaw"], tareRaw, 0);
      complete &= getJsonValue(top["rawPerGram"], rawPerGram, 143.0f);
      complete &= getJsonValue(top["density"], density, 1.01f);
      complete &= getJsonValue(top["capacityMl"], capacityMl, 3300);
      complete &= getJsonValue(top["lowPercent"], lowPercent, 15);
      complete &= getJsonValue(top["stableGrams"], stableGrams, 8);
      complete &= getJsonValue(top["jitterGrams"], jitterGrams, 3);
      complete &= getJsonValue(top["deadbandMl"], deadbandMl, 3);
      complete &= getJsonValue(top["gauge"], gauge, true);
      complete &= getJsonValue(top["gaugeMs"], gaugeMs, 4000);
      complete &= getJsonValue(top["gaugeMinMl"], gaugeMinMl, 30);
      complete &= getJsonValue(top["lowBlink"], lowBlink, true);
      complete &= getJsonValue(top["lowSound"], lowSound, "/low.wav");
      complete &= getJsonValue(top["refillShow"], refillShow, true);
      complete &= getJsonValue(top["refillStartMl"], refillStartMl, 150);
      complete &= getJsonValue(top["fullPercent"], fullPercent, 97);
      complete &= getJsonValue(top["fullMs"], fullMs, 3000);
      complete &= getJsonValue(top["fullSound"], fullSound, "/full.wav");
      if (density <= 0.0f) density = 1.01f;

      // One-shot actions from the settings page, done on the last settled reading
      if (initDone && stable && tare) tareRaw = stableRaw;
      if (initDone && stable && calGrams > 0.0f && tareRaw != 0) rawPerGram = (stableRaw - tareRaw) / calGrams;
      if (tare || calGrams > 0.0f) { BeerLevel::ml = NAN; shownMl = NAN; count = 0; fitCount = 0; gapSamples = 0; trackG = prevFit = NAN; }

      if (initDone && (doutPin != oldDout || sckPin != oldSck)) {
        if (oldDout >= 0) PinManager::deallocatePin(oldDout, PinOwner::UM_Unspecified);
        if (oldSck >= 0) PinManager::deallocatePin(oldSck, PinOwner::UM_Unspecified);
        setup();
      }
      return complete;
    }

    void appendConfigData() override {
      oappend(F("addInfo('BeerLevel:tare',1,'tower seated and empty, then save');"));
      oappend(F("addInfo('BeerLevel:calGrams',1,'g of water in the tower, then save');"));
      oappend(F("addInfo('BeerLevel:density',1,'g/ml (beer 1.01)');"));
      oappend(F("addInfo('BeerLevel:lowPercent',1,'% left that blinks the low warning');"));
      oappend(F("addInfo('BeerLevel:stableGrams',1,'g of wobble that still counts as settled (tare, calibrate)');"));
      oappend(F("addInfo('BeerLevel:jitterGrams',1,'g of scatter around the 2 s trend still trusted (raise if the level freezes)');"));
      oappend(F("addInfo('BeerLevel:deadbandMl',1,'ml a steady level must move before it shows');"));
      oappend(F("addInfo('BeerLevel:gaugeMs',1,'ms the level shows on the ring after a pour');"));
      oappend(F("addInfo('BeerLevel:lowSound',1,'WAV when it goes low (beeps without it)');"));
      oappend(F("addInfo('BeerLevel:refillStartMl',1,'ml rise that starts the refill display');"));
      oappend(F("addInfo('BeerLevel:fullPercent',1,'% that counts as full: green + fullSound');"));
      oappend(F("addInfo('BeerLevel:fullSound',1,'WAV when full (a ding without it)');"));
    }
};

const char BeerLevelUsermod::_name[] PROGMEM = "BeerLevel";

static BeerLevelUsermod beer_level;
REGISTER_USERMOD(beer_level);
