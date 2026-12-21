#include "wled.h"

// Defined by tap_pour: the speaker in the column is playing.
extern "C" bool tapSoundPlaying() __attribute__((weak));

/*
 * Tower status usermod for the beer tower: battery % and the room's "mood level" for the stats page.
 *
 * - Battery: the 18650 cells' voltage through a 100k/100k divider to batPin (off at -1). Read every
 *   2 s, averaged, turned into % with a Li-ion curve (4.20 V full, 3.30 V empty). batPin can be an
 *   ADC2 pin (GPIO11-20 on the S3): Wi-Fi sometimes blocks a read there, the last good one is kept.
 * - Mood: how loud the room is, from the AudioReactive mic (volumeSmth 0-255). "now" follows the
 *   sound, "mood" is the average over the last moodSecs (60 s), both 0-100 %.
 * - Microphone range (micRange): AudioReactive's automatic gain turns whatever it hears up until the loudest is near
 *   the top. In the column there is always a loud, even noise, so the light effects sat at almost 100 % all the time.
 *   Here the lowest and highest level of the last seconds are followed, for the volume and for each of the 16
 *   frequency bands, and what lies between them is spread over 0-100 % before the effects see it: steady noise goes
 *   dark and only what stands out from it lights up. micSpan is the smallest difference that may fill the whole scale.
 * - GET /api/status: { battery: { pct, volts } or null, mood: { now, level } or null, mic: { heard, light, low, high } or null }.
 */

// Follows the lowest and highest value of the last seconds and spreads what's between them over 0..255.
struct AutoRange {
  float lo = -1.0f, hi = 0.0f;

  // dt in seconds. learn = false keeps the range as it is.
  float next(float x, float dt, float minSpan, bool learn) {
    if (lo < 0.0f) { lo = x; hi = x; }
    if (learn) {
      lo += (x - lo) * min(1.0f, dt / (x < lo ? 0.15f : 8.0f));   // down to a pause quickly, up to steady noise slowly
      hi += (x - hi) * min(1.0f, dt / (x > hi ? 0.05f : 5.0f));   // up to a beat at once, down again slowly
    }
    float span = max(hi - lo, minSpan);
    // The bottom 15 % stays dark, and the top is reached a little before the loudest beat.
    return constrain((x - lo - 0.15f * span) / (0.75f * span), 0.0f, 1.0f) * 255.0f;
  }
};

class TowerStatusUsermod : public Usermod {

  private:
    bool enabled = true, initDone = false, apiDone = false;
    int8_t batPin = -1;
    float divider = 2.0f;             // battery volts per volt at the pin (100k/100k = 2)
    float batVolts = NAN;
    unsigned long lastBat = 0, lastMood = 0;
    uint16_t moodSecs = 60;
    float moodNow = NAN, moodLevel = NAN;

    bool micRange = true;
    uint8_t micSpan = 40;             // of 255
    unsigned long lastMic = 0;
    AutoRange volRange, rawRange, bandRange[16];
    um_data_t* mic = nullptr;         // AudioReactive's table of pointers to its values; the effects read through it
    void* own[6] = {};                // where those pointers went before they were turned to the values below
    float volOut = 0.0f, magOut = 0.0f;
    int16_t rawOut = 0;
    uint8_t bandOut[16] = {};

    static const char _name[];

    static uint8_t liionPercent(float v) {
      // resting voltage -> % for a Li-ion cell, linear between points
      static const float pts[][2] = { {3.30f, 0}, {3.50f, 5}, {3.60f, 12}, {3.70f, 30}, {3.80f, 50},
                                      {3.90f, 65}, {4.00f, 78}, {4.10f, 90}, {4.20f, 100} };
      if (v <= pts[0][0]) return 0;
      for (uint8_t i = 1; i < 9; i++)
        if (v <= pts[i][0])
          return uint8_t(pts[i - 1][1] + (pts[i][1] - pts[i - 1][1]) * (v - pts[i - 1][0]) / (pts[i][0] - pts[i - 1][0]) + 0.5f);
      return 100;
    }

    void readBattery() {
      if (batPin < 0) return;
      uint32_t mv = analogReadMilliVolts(batPin);
      if (mv < 500 || mv > 3100) return;              // failed read (ADC2 busy) or nothing connected
      float v = mv / 1000.0f * divider;
      batVolts = isnan(batVolts) ? v : batVolts * 0.8f + v * 0.2f;
    }

    // Points the effects at the spread-out values, or back at AudioReactive's own.
    void hookMic(bool on) {
      if (on && !mic) {
        um_data_t* um = nullptr;
        if (!UsermodManager::getUMData(&um, USERMOD_ID_AUDIOREACTIVE) || !um || um->u_size < 6) return;
        for (uint8_t i = 0; i < 6; i++) own[i] = um->u_data[i];
        um->u_data[0] = &volOut;
        um->u_data[1] = &rawOut;
        um->u_data[2] = bandOut;
        um->u_data[5] = &magOut;
        mic = um;
      } else if (!on && mic) {
        for (uint8_t i : { 0, 1, 2, 5 }) mic->u_data[i] = own[i];
        mic = nullptr;
      }
    }

    void spreadMic(float dt) {
      float vol = *(float*)own[0];
      bool learn = !(tapSoundPlaying && tapSoundPlaying());
      volOut = volRange.next(vol, dt, micSpan, learn);
      rawOut = int16_t(rawRange.next(*(int16_t*)own[1], dt, micSpan, learn));
      magOut = vol >= 1.0f ? *(float*)own[5] * volOut / vol : 0.001f;
      for (uint8_t i = 0; i < 16; i++) bandOut[i] = uint8_t(bandRange[i].next(((uint8_t*)own[2])[i], dt, micSpan, learn));
    }

    void readMood() {
      um_data_t* um = nullptr;
      if (!UsermodManager::getUMData(&um, USERMOD_ID_AUDIOREACTIVE) || !um) return;
      float vol = *(float*)(mic ? own[0] : um->u_data[0]);   // volumeSmth, 0-255, as heard
      float now = constrain(vol / 2.55f, 0.0f, 100.0f);
      moodNow = isnan(moodNow) ? now : moodNow * 0.7f + now * 0.3f;
      float k = 0.1f / max<uint16_t>(moodSecs, 1);    // called every 100 ms
      moodLevel = isnan(moodLevel) ? now : moodLevel * (1.0f - k) + now * k;
    }

    void setupApi() {
      if (apiDone) return;
      apiDone = true;
      server.on(F("/api/status"), HTTP_GET, [this](AsyncWebServerRequest* request) {
        AsyncJsonResponse* response = new AsyncJsonResponse(false);
        JsonObject root = response->getRoot();
        if (isnan(batVolts)) root["battery"] = nullptr;
        else {
          JsonObject b = root.createNestedObject("battery");
          b["pct"] = liionPercent(batVolts);
          b["volts"] = roundf(batVolts * 100.0f) / 100.0f;
        }
        if (isnan(moodLevel)) root["mood"] = nullptr;
        else {
          JsonObject m = root.createNestedObject("mood");
          m["now"] = int(moodNow + 0.5f);
          m["level"] = int(moodLevel + 0.5f);
        }
        if (!mic) root["mic"] = nullptr;
        else {
          JsonObject m = root.createNestedObject("mic");
          m["heard"] = int(*(float*)own[0] / 2.55f + 0.5f);
          m["light"] = int(volOut / 2.55f + 0.5f);
          m["low"] = int(max(0.0f, volRange.lo) / 2.55f + 0.5f);
          m["high"] = int(volRange.hi / 2.55f + 0.5f);
        }
        response->setLength();
        request->send(response);
      });
    }

  public:
    void setup() override {
      if (batPin >= 0 && !PinManager::allocatePin(batPin, false, PinOwner::UM_Unspecified)) batPin = -1;
      if (batPin >= 0) { analogSetPinAttenuation(batPin, ADC_11db); readBattery(); }
      initDone = true;
    }

    void connected() override { setupApi(); }

    void loop() override {
      hookMic(enabled && micRange);
      if (!enabled) return;
      unsigned long now = millis();
      if (mic && now - lastMic >= 10) { spreadMic(min(0.2f, (now - lastMic) / 1000.0f)); lastMic = now; }
      if (now - lastBat >= 2000) { lastBat = now; readBattery(); }
      if (now - lastMood >= 100) { lastMood = now; readMood(); }
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray bat = user.createNestedArray(F("Battery"));
      if (isnan(batVolts)) bat.add(batPin < 0 ? F("no sense pin set") : F("no reading"));
      else { bat.add(liionPercent(batVolts)); bat.add(String(F(" % (")) + String(batVolts, 2) + F(" V)")); }
      if (mic) {
        JsonArray m = user.createNestedArray(F("Mic to the lights"));
        m.add(int(volOut / 2.55f + 0.5f));
        m.add(String(F(" % (heard ")) + String(int(*(float*)own[0] / 2.55f + 0.5f)) + F(" %)"));
      }
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"] = enabled;
      top["batPin"] = batPin;
      top["divider"] = divider;
      top["moodSecs"] = moodSecs;
      top["micRange"] = micRange;
      top["micSpan"] = micSpan;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool complete = !top.isNull();
      complete &= getJsonValue(top["enabled"], enabled, true);
      if (!initDone) complete &= getJsonValue(top["batPin"], batPin, -1);
      complete &= getJsonValue(top["divider"], divider, 2.0f);
      complete &= getJsonValue(top["moodSecs"], moodSecs, 60);
      complete &= getJsonValue(top["micRange"], micRange, true);
      complete &= getJsonValue(top["micSpan"], micSpan, 40);
      micSpan = max<uint8_t>(micSpan, 5);
      if (divider < 1.0f) divider = 2.0f;
      return complete;
    }

    void appendConfigData() override {
      oappend(F("addInfo('TowerStatus:batPin',1,'battery + via 100k/100k divider, -1 = off (reboot)');"));
      oappend(F("addInfo('TowerStatus:divider',1,'battery V per V at the pin; tune so Info matches a multimeter');"));
      oappend(F("addInfo('TowerStatus:micRange',1,'music effects ignore steady noise in the column');"));
      oappend(F("addInfo('TowerStatus:micSpan',1,'5-255, lower = livelier, higher = calmer');"));
      oappend(F("addInfo('TowerStatus:moodSecs',1,'s the mood level averages over');"));
    }
};

const char TowerStatusUsermod::_name[] PROGMEM = "TowerStatus";

static TowerStatusUsermod tower_status;
REGISTER_USERMOD(tower_status);
