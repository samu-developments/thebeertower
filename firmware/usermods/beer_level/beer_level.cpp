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
 *   While the lever is open its push on the tower is measured and taken off, so it never counts as beer.
 * - No samples for 3 s, or a reading stuck at the end of the range, is a wiring fault: the level goes unknown and
 *   the page says which. It comes back by itself.
 * - After a pour (the level drops by more than gaugeMinMl and settles) the ring shows a fuel
 *   gauge for gaugeMs: one LED per twelfth of the tower, green when full, red when nearly empty.
 * - Under warnPercent the whole tower flashes red until it's refilled, and lowSound plays once (a low beep without
 *   the file). Waits for a pour to be weighed; stops while the lever is open, so tap_pour's lights show.
 * - Refilling (refillStartMl more beer for 3 s, with the tap closed for 3 s; also a full container put back on): the
 *   whole tower pulses yellow and a beep rises in pitch every 5 %. When it's full (fullPercent), or nothing more has
 *   gone in for 8 s, it's solid green for fullMs. fullSound plays when full (a ding without the file).
 *   These are drawn over the running effect and never change it, so the light program is back as soon as they end.
 *   Sounds go through tap_pour's speaker.
 * - GET /api/level returns the level as JSON, for the pour stats page. POST /api/level action=tare or
 *   action=calibrate&grams=1000 does the setup below from the page's Sensors panel (needs the settings PIN).
 * - beerLevelMl() gives tap_pour the level, so it can measure each pour as the weight drop.
 *
 * Setup (Config -> Usermods -> BeerLevel): with the tower seated and EMPTY, tick "tare" and save.
 * Then pour in a known amount of water (1000 g = 1 litre), wait a few seconds, enter it as
 * calGrams and save. Both clear themselves, and are done on the next settled reading. Which way round the cells'
 * signal wires go doesn't matter: calibrating finds the sign.
 */

namespace BeerLevel {
  volatile float ml = NAN;            // NAN while untared, uncalibrated or settling
  volatile bool settled = false;      // one steady reading, all of it from after the lever closed
}

// Read by tap_pour through a weak declaration, so either usermod builds without the other.
extern "C" float beerLevelMl() { return BeerLevel::ml; }
extern "C" bool beerLevelSettled() { return BeerLevel::settled; }
// From tap_pour, if it is built in with a speaker.
extern "C" bool tapPlaySound(const char* path) __attribute__((weak));
extern "C" bool tapPlayTone(uint16_t hz, uint16_t ms, bool bell) __attribute__((weak));
extern "C" bool tapPouring() __attribute__((weak));     // open, or the pour is still being weighed
extern "C" bool tapLeverOpen() __attribute__((weak));   // the lever is open right now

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
    uint8_t warnPercent = 5;            // was lowPercent (15) until 2026-12-24; renamed so a saved 15 doesn't stick
    uint16_t stableGrams = 8;           // max spread over one second for a settled reading (tare / calibrate)
    // Trend filter (2026-12-21): the level follows small steady changes (a pour draining it) at once, but not jitter.
    // A straight line is fitted to the last 2 s; while the readings sit close to that line the level follows it.
    // A knock, a hand or the lever being pulled throws readings off the line: those moments are skipped, so their
    // jump never gets into the level. With the lever closed a clean line is the true weight; with it open the line
    // also carries the push on the lever (pushG), found by carrying the level across the jump when it was pulled.
    uint8_t jitterGrams = 3;            // RMS scatter around the line that still counts as clean (noise ~1-2 g)
    uint8_t deadbandMl = 3;             // a steady level only moves by at least this, so it doesn't flicker
    bool gauge = true;
    uint16_t gaugeMs = 4000;
    uint16_t gaugeMinMl = 30;
    bool lowBlink = true;               // the red flashing under warnPercent
    String lowSound = "/low.wav";
    bool refillShow = true;             // yellow, green and rising beeps while refilling
    uint16_t refillStartMl = 150;       // rise that counts as a refill (more than a hand on the tower)
    uint8_t fullPercent = 97;
    uint16_t fullMs = 3000;
    String fullSound = "/full.wav";

    float liveMl = NAN;                 // unsettled level, follows a refill as it happens
    bool refilling = false, low = false, fullArmed = true;
    unsigned long riseSince = 0, lastRise = 0, greenUntil = 0, quietSince = 0, fullSince = 0;
    float riseLow = NAN;                // lowest level seen while the rise was being confirmed
    float riseFrom = NAN;               // level before the refill
    float riseTop = NAN;                // highest level of the refill so far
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
    unsigned long fitMs[FIT_N] = {0};
    uint8_t fitCount = 0, fitHead = 0;
    float trackG = NAN;                 // the level in grams the trend filter shows
    float pushG = 0.0f;                 // how hard the lever is being pulled down, while it's open
    bool onLine = false;                // the last sample sat on its line
    bool steady = false;                // on its line and not going up or down
    unsigned long cleanAt = 0;          // when it last did
    unsigned long closedAt = 0;         // when the lever was last seen closing, 0 = open
    float refMl = NAN;                  // level before a rise started, what a refill is measured from
    float slopeG = 0.0f, scatterG = 0.0f;

    // HX711 health: samples are averaged down to 10 a second, impossible ones are dropped
    unsigned long lastGood = 0, lastTaken = 0;
    int64_t accSum = 0;
    uint8_t accN = 0, badRun = 0;
    const char* fault = nullptr;        // "no signal" or "out of range", shown on the page

    // Tare and calibrate, asked for by the settings page or the stats page and done on a settled reading
    volatile bool wantTare = false;
    volatile float wantGrams = 0.0f;
    unsigned long wantSince = 0;
    const char* calMsg = "";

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

    bool calibrated() { return tareRaw != 0 && rawPerGram != 0.0f; }   // negative = the cells' signal wires are swapped

    // Forgets the level and starts filtering afresh (new calibration, or the scale was away).
    void resetFilter() {
      BeerLevel::ml = NAN;
      count = head = fitCount = fitHead = 0;
      trackG = shownMl = refMl = liveMl = NAN;
      pushG = 0.0f;
      stable = onLine = steady = refilling = low = BeerLevel::settled = false;
      riseSince = gaugeUntil = 0;
    }

    static bool leverOpen() { return tapLeverOpen ? tapLeverOpen() : (tapPouring && tapPouring()); }

    float rawToMl(int32_t raw) { return (raw - tareRaw) / rawPerGram / density; }

    uint8_t pctOf(float ml) {
      if (isnan(ml) || !capacityMl) return 0;
      return constrain(int(ml * 100.0f / capacityMl + 0.5f), 0, 100);
    }
    uint8_t percent() { return pctOf(BeerLevel::ml); }
    float warnMl() { return capacityMl * warnPercent / 100.0f; }   // not from the rounded %, 4.6 % is under 5 %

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
        // Measured from the level before the rise: refMl itself moves up once the beer stands still.
        float from = riseSince ? riseFrom : refMl;
        if (!refillShow || isnan(from) || !quiet || !believable || live < from + refillStartMl) {
          riseSince = 0;
          return;
        }
        if (!riseSince) { riseSince = now; riseLow = live; riseFrom = from; }
        if (live < riseLow - 20.0f) { riseSince = 0; return; }  // went back down: not beer going in
        // Added at once and now standing still: a container put back on, or a jug emptied in. A little weight that
        // does this is more likely something resting on the tower, unless it was out of beer.
        if (steady && !low && live < from + 500.0f) { riseSince = 0; refMl = live; return; }
        riseLow = max(riseLow, live - 40.0f);                    // must keep climbing (pouring wobbles ~40 ml)
        if (now - riseSince < 3000) return;
        refilling = true;
        lastRise = now;
        riseTop = live;
        fullSince = 0;
        tonePct = pctOf(riseFrom) / 5 * 5;
      }
      // Lever pulled, a lean, or the weight taken off again: not refilled, so no green
      if (tap || !believable || live < riseFrom + refillStartMl / 2.0f) { refilling = false; riseSince = 0; return; }
      if (live > riseTop + 30.0f) { riseTop = live; lastRise = now; }
      uint8_t p = pctOf(live);
      if (p >= tonePct + 5) {                   // every 5 % up: a beep, higher the fuller it is
        tonePct = p / 5 * 5;
        if (tapPlayTone) tapPlayTone(300 + 9 * p, 120, false);
      }
      if (p >= fullPercent && !fullSince) fullSince = now;
      if (p < fullPercent) fullSince = 0;
      bool full = fullSince && now - fullSince >= 1500;          // full for 1.5 s, not a slosh
      if (!full && now - lastRise <= 8000) return;
      refilling = false;                         // full, or nothing more is going in
      riseSince = 0;
      quietSince = now;                          // sloshing afterwards isn't the next refill
      refMl = live;
      if (live < warnMl()) return;               // still nearly empty: back to red
      low = false;
      greenUntil = now + fullMs;
      if (full && fullArmed) { fullArmed = false; sound(fullSound, 1320, 900, true); }
    }

    // The trend filter, once per sample: moves trackG.
    void trend() {
      int n0 = (head + WINDOW - 1) % WINDOW, n1 = (head + WINDOW - 2) % WINDOW, n2 = (head + WINDOW - 3) % WINDOW;
      int32_t a = samples[n0], b = samples[n1], c = samples[n2];
      int32_t med = max(min(a, b), min(max(a, b), c));             // median of 3: a single spike is gone
      unsigned long now = millis();
      fitBuf[fitHead] = (med - tareRaw) / rawPerGram;
      fitMs[fitHead] = now;
      fitHead = (fitHead + 1) % FIT_N;
      if (fitCount < FIT_N) fitCount++;
      if (fitCount < FIT_N) return;
      // least squares line over the last 2 s, t in seconds, oldest first
      float st = 0, sy = 0, stt = 0, sty = 0, t[FIT_N];
      for (uint8_t i = 0; i < FIT_N; i++) {
        t[i] = (fitMs[(fitHead + i) % FIT_N] - fitMs[fitHead]) / 1000.0f;
        float y = fitBuf[(fitHead + i) % FIT_N];
        st += t[i]; sy += y; stt += t[i] * t[i]; sty += t[i] * y;
      }
      float den = FIT_N * stt - st * st;
      if (den <= 0.0f) return;
      float k = (FIT_N * sty - st * sy) / den, off = (sy - k * st) / FIT_N;
      float sse = 0;
      for (uint8_t i = 0; i < FIT_N; i++) { float e = fitBuf[(fitHead + i) % FIT_N] - (off + k * t[i]); sse += e * e; }
      scatterG = sqrtf(sse / FIT_N);
      slopeG = k;

      bool open = leverOpen();
      if (open) closedAt = 0;
      else if (!closedAt) { closedAt = now; cleanAt = now; }
      bool clean = scatterG <= jitterGrams, averaged = false;
      bool trending = fabsf(k) >= 2.0f;                            // 2 g/s and up is a real change
      steady = clean && !trending;
      if (clean) {
        float fitNow = off + k * t[FIT_N - 1];
        if (!open || isnan(trackG)) pushG = 0.0f;                  // lever closed: the line is the true weight
        else if (!onLine) pushG = fitNow - (trackG + k * (now - cleanAt) / 1000.0f);   // back on a line after a jump:
        float g = fitNow - pushG;                                  // the beer kept draining at this rate meanwhile
        // A steady level is held within the deadband; a trend is followed straight away.
        if (isnan(trackG) || trending || fabsf(g - trackG) >= deadbandMl * density) trackG = g;
        cleanAt = now;
      } else if (!open && now - cleanAt > 3000 && scatterG <= 8.0f * jitterGrams) {
        // A scale that is noisier than jitterGrams all the time: use the average of the 2 s, rather than nothing.
        float mean = sy / FIT_N;
        averaged = !trending;
        if (isnan(trackG) || fabsf(mean - trackG) >= max(deadbandMl * density, scatterG)) trackG = mean;
      }
      onLine = clean;
      BeerLevel::settled = (steady || averaged) && !open && now - closedAt > 2300;
    }

    // Tare or calibrate once the reading is settled. After 8 s of waiting a bit more wobble is accepted.
    void finishSetup(int32_t mean, float spreadGrams) {
      if (!wantTare && !(wantGrams > 0.0f)) { wantSince = 0; return; }
      unsigned long now = millis();
      if (!wantSince) wantSince = now;
      if (spreadGrams > stableGrams && !(now - wantSince > 8000 && spreadGrams <= 5.0f * stableGrams)) {
        if (now - wantSince < 30000) return;
        calMsg = "the reading never settled, nothing changed";
        wantTare = false; wantGrams = 0.0f;
        return;
      }
      if (wantTare) {
        tareRaw = mean ? mean : 1;                                 // 0 means not tared
        calMsg = "empty weight saved";
      } else {
        float perGram = (mean - tareRaw) / wantGrams;
        if (tareRaw == 0 || fabsf(perGram) < 20.0f || fabsf(perGram) > 1000.0f) {   // about 143 is expected
          calMsg = tareRaw == 0 ? "set the empty weight first" : "that weight doesn't fit the reading, nothing changed";
          wantGrams = 0.0f;
          return;
        }
        rawPerGram = perGram;
        calMsg = "calibrated";
      }
      wantTare = false; wantGrams = 0.0f;
      resetFilter();
      configNeedsWrite = true;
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
      float spread = rawPerGram != 0.0f ? (hi - lo) / fabsf(rawPerGram) : 1e9f;
      stable = spread <= stableGrams;
      if (stable) stableRaw = int32_t(sum / WINDOW);
      finishSetup(int32_t(sum / WINDOW), spread);
      if (!calibrated() || count < WINDOW) return;             // finishSetup may have started the filter afresh
      trend();
      if (isnan(trackG)) return;                                // nothing trustworthy yet: unknown, not empty
      BeerLevel::ml = max(0.0f, trackG / density);
      events(BeerLevel::ml);
    }

    // Low warning, fuel gauge and the refill reference. Checked on every sample, not only when the level moves: most
    // of them wait for the lever to be closed, and by then the level already stands still.
    void events(float now) {
      uint8_t p = percent();
      // Red until it settles 2 % above the mark, so it doesn't flicker there. While a refill is being recognised or shown it stays
      // low: red goes straight over to yellow. The first 8 s belong to tap_pour's welcome show.
      if (!low && now < warnMl() && millis() > 8000 && !greenUntil && !(tapPouring && tapPouring())) {
        low = true;
        sound(lowSound, 330, 700, false);
      } else if (low && !refilling && !riseSince && BeerLevel::settled && now >= warnMl() + capacityMl * 0.02f) low = false;
      if (p < fullPercent - 5) fullArmed = true;
      if (isnan(refMl) || steady || now < refMl) refMl = now;   // held while it's rising
      bool closed = closedAt && millis() - closedAt > 2500;
      if (isnan(shownMl) || now > shownMl) shownMl = now;     // refilled: no gauge, just follow
      else if (closed && steady && shownMl - now >= gaugeMinMl) {   // a pour has settled
        shownMl = now;
        if (gauge) gaugeUntil = millis() + gaugeMs;
      }
    }

    // One reading from the HX711, whatever its speed (10 or 80 a second): averaged to about 10 a second.
    void takeRaw(int32_t raw) {
      unsigned long now = millis();
      bool railed = raw == 0x7FFFFF || raw == -0x800000;
      if (railed || raw == 0 || raw == -1) {                    // end of the range, or a dead data line
        lastGood = now;                                         // it does answer
        if (badRun < 255) badRun++;
        if (badRun >= 10) {
          if (!fault) resetFilter();
          fault = railed ? "out of range" : "no signal";
        }
        return;
      }
      badRun = 0;
      fault = nullptr;
      lastGood = now;
      accSum += raw;
      accN++;
      if (now - lastTaken < 90) return;
      lastTaken = now;
      int32_t mean = int32_t(accSum / accN);
      accSum = 0;
      accN = 0;
      addSample(mean);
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
        root["low"] = !isnan(BeerLevel::ml) && BeerLevel::ml < warnMl();
        root["refilling"] = refilling;
        if (fault) root["fault"] = fault;
        root["setup"] = wantTare || wantGrams > 0.0f ? "waiting for a steady reading" : calMsg;
        if (refilling) root["livePct"] = pctOf(liveMl);
        if (calibrated() && !isnan(liveMl)) root["liveMl"] = int(liveMl + 0.5f);   // unsettled, for the Sensors panel
        response->setLength();
        request->send(response);
      });
      // Runs on the web server's task: only asks, addSample() does it.
      server.on(F("/api/level"), HTTP_POST, [this](AsyncWebServerRequest* request) {
        const char* json = "application/json";
        if (!correctPIN) { request->send(401, json, "{\"error\":\"locked\"}"); return; }
        String action = request->hasParam("action", true) ? request->getParam("action", true)->value() : String();
        float grams = request->hasParam("grams", true) ? request->getParam("grams", true)->value().toFloat() : 0.0f;
        if (action == "tare") wantTare = true;
        else if (action == "calibrate" && grams >= 100.0f && grams <= 10000.0f) wantGrams = grams;
        else {
          request->send(400, json, "{\"error\":\"action must be tare, or calibrate with grams from 100 to 10000\"}");
          return;
        }
        request->send(200, json, "{\"ok\":true}");
      });
      apiDone = true;
    }

  public:
    void setup() override {
      managed_pin_type pins[] = { { doutPin, false }, { sckPin, true } };
      if (doutPin < 0 || sckPin < 0 || !PinManager::allocateMultiplePins(pins, 2, PinOwner::UM_Unspecified)) {
        doutPin = sckPin = -1;
      } else {
        pinMode(doutPin, INPUT_PULLUP);      // a loose wire then reads as "no sample", not as noise
        pinMode(sckPin, OUTPUT);
        digitalWrite(sckPin, LOW);
      }
      lastGood = millis();
      initDone = true;
    }

    void connected() override { setupApi(); }

    void loop() override {
      if (!enabled || doutPin < 0) return;
      if (digitalRead(doutPin) == LOW) takeRaw(readHx711());     // low = a new sample is ready
      else if (!fault && millis() - lastGood > 3000) { fault = "no signal"; resetFilter(); }
    }

    // One colour on every segment: halo, uplight and logos.
    static void fillAll(uint32_t c) {
      for (unsigned s = 0; s < strip.getSegmentsNum(); s++) {
        Segment& seg = strip.getSegment(s);
        if (seg.isActive()) for (unsigned i = seg.start; i < seg.stop; i++) strip.setPixelColor(i, c);
      }
    }

    void handleOverlayDraw() override {
      unsigned long now = millis();
      if (greenUntil && long(greenUntil - now) <= 0) greenUntil = 0;
      if (!enabled || leverOpen()) return;                       // tap_pour's lights while the lever is open
      if (greenUntil) { fillAll(RGBW32(0, 255, 40, 0)); return; }                  // refilled: solid green
      if (refilling) {                                           // refilling: yellow, one pulse every 1.5 s
        float k = 0.55f - 0.45f * cosf((now % 1500) / 1500.0f * 2.0f * PI);
        fillAll(RGBW32(uint8_t(255 * k), uint8_t(180 * k), 0, 0));
        return;
      }
      if (low && lowBlink) {                                     // nearly empty: red, 2.5 flashes a second
        fillAll((now / 200) % 2 ? RGBW32(255, 0, 0, 0) : 0);
        return;
      }
      // The gauge goes round segment 0, the halo, so the cup LEDs keep their effect.
      Segment& seg = strip.getSegment(0);
      unsigned first = seg.start, n = seg.stop > seg.start ? seg.stop - seg.start : 0;
      if (!n) return;
      if (isnan(BeerLevel::ml) || !stable) return;
      uint8_t pct = percent();
      if (gaugeUntil && millis() < gaugeUntil) {
        unsigned lit = (pct * n + 99) / 100;
        uint32_t c = RGBW32(255 - pct * 255 / 100, pct * 255 / 100, 0, 0);
        for (unsigned i = 0; i < n; i++) strip.setPixelColor(first + i, i < lit ? c : 0);
        return;
      }
      gaugeUntil = 0;
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray level = user.createNestedArray(F("Beer left"));
      if (doutPin < 0) level.add(F("no HX711, check the pins"));
      else if (fault) level.add(String(F("scale: ")) + fault + F(", check its wires"));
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
      top["warnPercent"] = warnPercent;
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
      int32_t oldTare = tareRaw;
      float oldPerGram = rawPerGram, oldDensity = density;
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
      complete &= getJsonValue(top["warnPercent"], warnPercent, 5);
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

      // One-shot actions from the settings page, done by addSample() on the next settled reading
      if (initDone && tare) wantTare = true;
      else if (initDone && calGrams > 0.0f) wantGrams = calGrams;
      if (initDone && (tareRaw != oldTare || rawPerGram != oldPerGram || density != oldDensity)) resetFilter();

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
      oappend(F("addInfo('BeerLevel:warnPercent',1,'% left: under this the tower flashes red until refilled');"));
      oappend(F("addInfo('BeerLevel:stableGrams',1,'g of wobble that still counts as settled (tare, calibrate)');"));
      oappend(F("addInfo('BeerLevel:jitterGrams',1,'g of scatter around the 2 s trend still trusted (raise if the level freezes)');"));
      oappend(F("addInfo('BeerLevel:deadbandMl',1,'ml a steady level must move before it shows');"));
      oappend(F("addInfo('BeerLevel:gaugeMs',1,'ms the level shows on the ring after a pour');"));
      oappend(F("addInfo('BeerLevel:lowSound',1,'WAV when it goes low (beeps without it)');"));
      oappend(F("addInfo('BeerLevel:refillStartMl',1,'ml rise that starts the refill lights (yellow, then green)');"));
      oappend(F("addInfo('BeerLevel:fullPercent',1,'% that counts as full: green + fullSound');"));
      oappend(F("addInfo('BeerLevel:fullSound',1,'WAV when full (a ding without it)');"));
    }
};

const char BeerLevelUsermod::_name[] PROGMEM = "BeerLevel";

static BeerLevelUsermod beer_level;
REGISTER_USERMOD(beer_level);
