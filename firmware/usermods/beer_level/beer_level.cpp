#include "wled.h"

/*
 * Beer level usermod for the beer tower.
 *
 * Three bar load cells between the foot and the column carry everything above them: the column,
 * bearing, cup, tower and beer. They are wired in parallel to one HX711. The weight above the
 * empty-tower tare is the beer, so the usermod knows how much is left.
 *
 * - Only a settled reading counts: the spread over the last second must be under stableGrams.
 *   Pulling the lever and turning the tower show up as noise and are ignored.
 * - After a pour (the level drops by more than gaugeMinMl and settles) the ring shows a fuel
 *   gauge for gaugeMs: one LED per twelfth of the tower, green when full, red when nearly empty.
 * - Under lowPercent, one LED gives a short red blink every 3 seconds.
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
    uint16_t capacityMl = 3500;         // a full tower
    uint8_t lowPercent = 15;
    uint16_t stableGrams = 8;           // max spread over one second for a settled reading
    bool gauge = true;
    uint16_t gaugeMs = 4000;
    uint16_t gaugeMinMl = 30;
    bool lowBlink = true;

    int32_t samples[WINDOW] = {0};
    uint8_t count = 0, head = 0;
    int32_t lastRaw = 0;
    int32_t stableRaw = 0;
    bool stable = false;
    float shownMl = NAN;                // level at the last gauge or boot
    unsigned long gaugeUntil = 0;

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

    uint8_t percent() {
      if (isnan(BeerLevel::ml) || !capacityMl) return 0;
      return constrain(int(BeerLevel::ml * 100.0f / capacityMl + 0.5f), 0, 100);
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
      stable = rawPerGram > 0.0f && (hi - lo) / rawPerGram <= stableGrams;
      if (!stable) return;
      stableRaw = int32_t(sum / WINDOW);
      if (!calibrated()) return;

      float now = max(0.0f, rawToMl(stableRaw));
      BeerLevel::ml = now;
      if (isnan(shownMl) || now > shownMl) shownMl = now;     // refilled: no gauge, just follow
      else if (shownMl - now >= gaugeMinMl) {                 // a pour has settled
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
        root["tared"] = calibrated();
        root["low"] = !isnan(BeerLevel::ml) && percent() < lowPercent;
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
      if (!enabled || isnan(BeerLevel::ml) || !stable) return;
      // The gauge goes round segment 0, the halo, so the cup LEDs keep their effect.
      Segment& seg = strip.getSegment(0);
      unsigned first = seg.start, n = seg.stop > seg.start ? seg.stop - seg.start : 0;
      if (!n) return;
      uint8_t pct = percent();
      if (gaugeUntil && millis() < gaugeUntil) {
        unsigned lit = (pct * n + 99) / 100;
        uint32_t c = RGBW32(255 - pct * 255 / 100, pct * 255 / 100, 0, 0);
        for (unsigned i = 0; i < n; i++) strip.setPixelColor(first + i, i < lit ? c : 0);
        return;
      }
      gaugeUntil = 0;
      if (lowBlink && pct < lowPercent && millis() % 3000 < 250) strip.setPixelColor(first, RGBW32(255, 0, 0, 0));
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
      top["gauge"] = gauge;
      top["gaugeMs"] = gaugeMs;
      top["gaugeMinMl"] = gaugeMinMl;
      top["lowBlink"] = lowBlink;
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
      complete &= getJsonValue(top["capacityMl"], capacityMl, 3500);
      complete &= getJsonValue(top["lowPercent"], lowPercent, 15);
      complete &= getJsonValue(top["stableGrams"], stableGrams, 8);
      complete &= getJsonValue(top["gauge"], gauge, true);
      complete &= getJsonValue(top["gaugeMs"], gaugeMs, 4000);
      complete &= getJsonValue(top["gaugeMinMl"], gaugeMinMl, 30);
      complete &= getJsonValue(top["lowBlink"], lowBlink, true);
      if (density <= 0.0f) density = 1.01f;

      // One-shot actions from the settings page, done on the last settled reading
      if (initDone && stable && tare) tareRaw = stableRaw;
      if (initDone && stable && calGrams > 0.0f && tareRaw != 0) rawPerGram = (stableRaw - tareRaw) / calGrams;
      if (tare || calGrams > 0.0f) { BeerLevel::ml = NAN; shownMl = NAN; count = 0; }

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
      oappend(F("addInfo('BeerLevel:stableGrams',1,'g of wobble that still counts as settled');"));
      oappend(F("addInfo('BeerLevel:gaugeMs',1,'ms the level shows on the ring after a pour');"));
    }
};

const char BeerLevelUsermod::_name[] PROGMEM = "BeerLevel";

static BeerLevelUsermod beer_level;
REGISTER_USERMOD(beer_level);
