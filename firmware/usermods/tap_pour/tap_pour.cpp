#include "wled.h"

/*
 * Tap pour usermod for the beer tower.
 *
 * Reads an SS49E linear hall sensor behind the tap lever. A magnet on the lever moves
 * away from it as the tap opens, so the reading says how far the tap is open.
 *
 * - Tap opens past the threshold: the "pour" preset is applied.
 * - While pouring: brightness, effect speed and effect intensity follow the opening,
 *   from their min values (barely open) to their max values (fully open).
 * - Tap closed for closeDelay ms: the "idle" preset is applied (0 = go back to the
 *   preset that was running before the pour).
 *
 * The tap must be closed at boot: the first readings are taken as the closed value.
 * Open the tap fully, read "Raw" on the Info page and enter it as fullRaw.
 */

class TapPourUsermod : public Usermod {

  private:
    bool enabled = true;
    bool initDone = false;
    int8_t pin = 3;                   // ESP32-C3 ADC1 pin
    int restRaw = -1;                 // closed reading, -1 = measure at boot
    int fullRaw = 1000;               // fully open reading (set from the Info page)
    uint8_t openPercent = 10;         // opening that counts as pouring
    uint16_t closeDelay = 1500;       // ms closed before going back to idle
    uint8_t pourPreset = 2;
    uint8_t idlePreset = 0;
    uint8_t briMin = 60, briMax = 255;
    uint8_t fxMin = 60, fxMax = 255;
    float curve = 1.0f;               // >1 keeps it calm until the tap is well open

    float filtered = -1.0f;
    int bootRest = -1;
    uint8_t bootSamples = 0;
    float level = 0.0f;               // 0 closed .. 1 fully open
    bool pouring = false;
    uint8_t presetBefore = 0;
    unsigned long lastRead = 0;
    unsigned long closedSince = 0;

    static const char _name[];

    int closedRaw() { return restRaw >= 0 ? restRaw : bootRest; }

    float readLevel() {
      int raw = analogRead(pin);
      filtered = filtered < 0 ? raw : filtered + 0.3f * (raw - filtered);
      int rest = closedRaw();
      if (rest < 0 || fullRaw == rest) return 0.0f;
      float x = (filtered - rest) / float(fullRaw - rest);
      x = constrain(x, 0.0f, 1.0f);
      return powf(x, curve);
    }

    void startPour() {
      pouring = true;
      presetBefore = currentPreset;
      if (pourPreset) applyPreset(pourPreset, CALL_MODE_BUTTON_PRESET);
    }

    void stopPour() {
      pouring = false;
      uint8_t back = idlePreset ? idlePreset : presetBefore;
      if (back) applyPreset(back, CALL_MODE_BUTTON_PRESET);
    }

    // Writes straight to the segments, so it also catches up once the pour preset has loaded.
    void followTap() {
      uint8_t b = briMin + (briMax - briMin) * level;
      uint8_t fx = fxMin + (fxMax - fxMin) * level;
      bool changed = false;
      for (unsigned i = 0; i < strip.getSegmentsNum(); i++) {
        Segment& seg = strip.getSegment(i);
        if (!(seg.isActive() && seg.isSelected())) continue;
        if (abs(int(seg.speed) - fx) > 2)     { seg.speed = fx;     changed = true; }
        if (abs(int(seg.intensity) - fx) > 2) { seg.intensity = fx; changed = true; }
      }
      if (abs(int(bri) - b) > 2) { bri = b; changed = true; }
      if (changed) stateUpdated(CALL_MODE_NO_NOTIFY);
    }

  public:
    void setup() override {
      if (pin >= 0 && !PinManager::allocatePin(pin, false, PinOwner::UM_Unspecified)) pin = -1;
      initDone = true;
    }

    void loop() override {
      if (!enabled || pin < 0 || millis() - lastRead < 20) return;
      lastRead = millis();

      if (bootSamples < 50) {           // first second: learn the closed value
        int raw = analogRead(pin);
        bootRest = bootRest < 0 ? raw : (bootRest * bootSamples + raw) / (bootSamples + 1);
        bootSamples++;
        return;
      }

      level = readLevel();
      bool open = level * 100.0f >= openPercent;
      if (open) {
        closedSince = 0;
        if (!pouring) startPour();
      } else if (pouring) {
        if (!closedSince) closedSince = millis();
        if (millis() - closedSince >= closeDelay) stopPour();
      }
      if (pouring && open) followTap();
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray raw = user.createNestedArray(F("Tap raw (closed / full)"));
      raw.add(int(filtered));
      raw.add(String(F(" (")) + closedRaw() + F(" / ") + fullRaw + F(")"));
      JsonArray open = user.createNestedArray(F("Tap open"));
      open.add(int(level * 100.0f));
      open.add(F(" %"));
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"] = enabled;
      top["pin"] = pin;
      top["restRaw"] = restRaw;
      top["fullRaw"] = fullRaw;
      top["openPercent"] = openPercent;
      top["closeDelay"] = closeDelay;
      top["pourPreset"] = pourPreset;
      top["idlePreset"] = idlePreset;
      top["briMin"] = briMin;
      top["briMax"] = briMax;
      top["fxMin"] = fxMin;
      top["fxMax"] = fxMax;
      top["curve"] = curve;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool complete = !top.isNull();
      int8_t oldPin = pin;
      complete &= getJsonValue(top["enabled"], enabled, true);
      complete &= getJsonValue(top["pin"], pin, 3);
      complete &= getJsonValue(top["restRaw"], restRaw, -1);
      complete &= getJsonValue(top["fullRaw"], fullRaw, 1000);
      complete &= getJsonValue(top["openPercent"], openPercent, 10);
      complete &= getJsonValue(top["closeDelay"], closeDelay, 1500);
      complete &= getJsonValue(top["pourPreset"], pourPreset, 2);
      complete &= getJsonValue(top["idlePreset"], idlePreset, 0);
      complete &= getJsonValue(top["briMin"], briMin, 60);
      complete &= getJsonValue(top["briMax"], briMax, 255);
      complete &= getJsonValue(top["fxMin"], fxMin, 60);
      complete &= getJsonValue(top["fxMax"], fxMax, 255);
      complete &= getJsonValue(top["curve"], curve, 1.0f);
      if (initDone && pin != oldPin) {
        if (oldPin >= 0) PinManager::deallocatePin(oldPin, PinOwner::UM_Unspecified);
        setup();
      }
      return complete;
    }

    void appendConfigData() override {
      oappend(F("addInfo('TapPour:restRaw',1,'-1 = learn at boot (tap closed)');"));
      oappend(F("addInfo('TapPour:fullRaw',1,'Info page \"Tap raw\" with the tap fully open');"));
      oappend(F("addInfo('TapPour:idlePreset',1,'0 = back to the preset before the pour');"));
    }
};

const char TapPourUsermod::_name[] PROGMEM = "TapPour";

static TapPourUsermod tap_pour;
REGISTER_USERMOD(tap_pour);
