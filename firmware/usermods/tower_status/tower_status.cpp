#include "wled.h"

/*
 * Tower status usermod for the beer tower: battery % and the room's "mood level" for the stats page.
 *
 * - Battery: the 18650 cells' voltage through a 100k/100k divider to batPin (off at -1). Read every
 *   2 s, averaged, turned into % with a Li-ion curve (4.20 V full, 3.30 V empty). batPin can be an
 *   ADC2 pin (GPIO11-20 on the S3): Wi-Fi sometimes blocks a read there, the last good one is kept.
 * - Mood: how loud the room is, from the AudioReactive mic (volumeSmth 0-255). "now" follows the
 *   sound, "mood" is the average over the last moodSecs (60 s), both 0-100 %.
 * - GET /api/status: { battery: { pct, volts } or null, mood: { now, level } or null }.
 */

class TowerStatusUsermod : public Usermod {

  private:
    bool enabled = true, initDone = false, apiDone = false;
    int8_t batPin = -1;
    float divider = 2.0f;             // battery volts per volt at the pin (100k/100k = 2)
    float batVolts = NAN;
    unsigned long lastBat = 0, lastMood = 0;
    uint16_t moodSecs = 60;
    float moodNow = NAN, moodLevel = NAN;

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

    void readMood() {
      um_data_t* um = nullptr;
      if (!UsermodManager::getUMData(&um, USERMOD_ID_AUDIOREACTIVE) || !um) return;
      float vol = *(float*)um->u_data[0];             // volumeSmth, 0-255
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
      if (!enabled) return;
      unsigned long now = millis();
      if (now - lastBat >= 2000) { lastBat = now; readBattery(); }
      if (now - lastMood >= 100) { lastMood = now; readMood(); }
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray bat = user.createNestedArray(F("Battery"));
      if (isnan(batVolts)) bat.add(batPin < 0 ? F("no sense pin set") : F("no reading"));
      else { bat.add(liionPercent(batVolts)); bat.add(String(F(" % (")) + String(batVolts, 2) + F(" V)")); }
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"] = enabled;
      top["batPin"] = batPin;
      top["divider"] = divider;
      top["moodSecs"] = moodSecs;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool complete = !top.isNull();
      complete &= getJsonValue(top["enabled"], enabled, true);
      if (!initDone) complete &= getJsonValue(top["batPin"], batPin, -1);
      complete &= getJsonValue(top["divider"], divider, 2.0f);
      complete &= getJsonValue(top["moodSecs"], moodSecs, 60);
      if (divider < 1.0f) divider = 2.0f;
      return complete;
    }

    void appendConfigData() override {
      oappend(F("addInfo('TowerStatus:batPin',1,'battery + via 100k/100k divider, -1 = off (reboot)');"));
      oappend(F("addInfo('TowerStatus:divider',1,'battery V per V at the pin; tune so Info matches a multimeter');"));
      oappend(F("addInfo('TowerStatus:moodSecs',1,'s the mood level averages over');"));
    }
};

const char TowerStatusUsermod::_name[] PROGMEM = "TowerStatus";

static TowerStatusUsermod tower_status;
REGISTER_USERMOD(tower_status);
