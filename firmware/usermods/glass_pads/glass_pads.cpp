#include "wled.h"
#include <SPI.h>
#include <MFRC522.h>

/*
 * Glass pads usermod for the beer tower: pours per person.
 *
 * Everyone has their own printed pad with an NTAG213/215 sticker in it. The pad goes in the
 * recess of a glass plate, under their glass. An RC522 mini reader in a pocket under each of
 * the three plates reads the pad's ID through 1.4 mm of plastic.
 *
 * - The three readers share one SPI bus (sckPin, misoPin, mosiPin) and each has its own chip
 *   select (csPins). Their RST pads are tied to 3.3 V on the board, so they are reset over SPI.
 * - The readers are polled in turn, one every pollMs. A pad counts as present until it hasn't
 *   been read for holdMs, so a missed read doesn't drop it.
 * - When a pad is put down, the halo flashes in that person's colour for greetMs.
 * - tap_pour tells this usermod when a pour starts (padPourStarted) and when it is counted
 *   (padPourCounted). The pour goes to the pad that was on that plate when the tap opened,
 *   or else the first one put down while it ran. No pad = not booked to anyone ("Guest").
 * - A pad that pours for the first time is added as "Pad XXXX"; name it and pick its colour
 *   on /stats.htm. People, their colours and their counts are kept in /pads.json.
 * - Without readers (useReaders off, the default now): everyone picks their plate on /stats.htm
 *   ("I'm at ..."). POST /api/pads action=claim&plate=1..3&name=..&color=%23rrggbb puts them there (and off
 *   any other plate); action=leave&plate=.. frees it. Neither needs the PIN. A claimed plate stays theirs
 *   until someone else takes it or they leave. A pad read on the plate (readers fitted) takes over.
 * - GET /api/pads: what is on each plate and everyone's counts. POST /api/pads with
 *   action=save&uid=..&name=..&color=%23rrggbb, action=forget&uid=.., or action=reset
 *   (clears the counts, keeps the names). POSTs need WLED's settings PIN unlocked.
 */

// tap_pour calls these through weak declarations, so either usermod builds without the other.
extern "C" void padPourStarted(uint8_t pos);
extern "C" const char* padPourCounted(float ml, uint32_t t, uint32_t night);
extern "C" void padPourAdjust(float deltaMl);
extern "C" void padStatsReset();

namespace Pads {

  const uint8_t PLATES = 3;
  const uint8_t MAX_PEOPLE = 32;
  const uint8_t UID_MAX = 10;
  const char* FILE_NAME = "/pads.json";

  struct Person {
    char uid[UID_MAX * 2 + 1];        // hex, as read
    char name[17];
    uint32_t color;                   // 0xRRGGBB
    uint16_t pours;                   // all time
    float ml;
    uint32_t night;                   // yyyymmdd of the night below, 0 = unknown
    uint16_t nightPours;
    float nightMl;
  };

  Person people[MAX_PEOPLE] = {};
  uint8_t count = 0;

  // What each plate sees now (index 0 is plate 1).
  char plateUid[PLATES][UID_MAX * 2 + 1] = {};
  unsigned long plateSeen[PLATES] = {};
  bool platePresent[PLATES] = {};
  bool plateManual[PLATES] = {};      // taken on the stats page ("I'm here"), not read from a pad

  // The pour in progress and the person it was last booked to.
  bool pourOpen = false;
  uint8_t pourPlate = 0;              // 1..3, 0 = between
  char pourUid[UID_MAX * 2 + 1] = {};
  int8_t lastBooked = -1;

  bool dirty = false;

  int8_t find(const char* uid) {
    for (uint8_t i = 0; i < count; i++) if (!strcmp(people[i].uid, uid)) return i;
    return -1;
  }

  int8_t add(const char* uid) {
    if (count >= MAX_PEOPLE) return -1;
    Person& p = people[count] = {};
    strlcpy(p.uid, uid, sizeof(p.uid));
    size_t n = strlen(uid);
    snprintf(p.name, sizeof(p.name), "Pad %s", uid + (n > 4 ? n - 4 : 0));
    p.color = 0xFFFFFF;
    return count++;
  }

  void forget(const char* uid) {
    int8_t i = find(uid);
    if (i < 0) return;
    memmove(&people[i], &people[i + 1], sizeof(Person) * (count - i - 1));
    count--;
    lastBooked = -1;
  }

  void resetCounts() {
    for (uint8_t i = 0; i < count; i++) {
      people[i].pours = people[i].nightPours = 0;
      people[i].ml = people[i].nightMl = 0.0f;
      people[i].night = 0;
    }
    lastBooked = -1;
  }

  void nightString(uint32_t d, char* out) {
    if (d) snprintf(out, 11, "%04u-%02u-%02u", unsigned(d / 10000), unsigned(d / 100 % 100), unsigned(d % 100));
    else strcpy(out, "unknown");
  }

  void colorString(uint32_t c, char* out) { snprintf(out, 8, "#%06X", unsigned(c & 0xFFFFFF)); }

  uint32_t parseColor(const char* s, uint32_t fallback) {
    if (s && *s == '#') s++;
    if (!s || strlen(s) != 6) return fallback;
    char* end;
    unsigned long v = strtoul(s, &end, 16);
    return *end ? fallback : uint32_t(v);
  }

  void toJson(JsonArray arr) {
    char buf[11];
    for (uint8_t i = 0; i < count; i++) {
      const Person& p = people[i];
      JsonObject o = arr.createNestedObject();
      o["uid"] = p.uid;
      o["name"] = p.name;
      colorString(p.color, buf);
      o["color"] = buf;
      o["pours"] = p.pours;
      o["ml"] = roundf(p.ml);
      nightString(p.night, buf);
      o["night"] = buf;
      o["nightPours"] = p.nightPours;
      o["nightMl"] = roundf(p.nightMl);
    }
  }

  void save() {
    DynamicJsonDocument doc(12288);   // 32 people take about 6 kB
    toJson(doc.createNestedArray("people"));
    File f = WLED_FS.open(FILE_NAME, "w");
    if (!f) return;
    serializeJson(doc, f);
    f.close();
    dirty = false;
  }

  void load() {
    File f = WLED_FS.open(FILE_NAME, "r");
    if (!f) return;
    DynamicJsonDocument doc(12288);
    if (!deserializeJson(doc, f)) {
      count = 0;
      for (JsonObject o : doc["people"].as<JsonArray>()) {
        if (count >= MAX_PEOPLE) break;
        Person& p = people[count++] = {};
        strlcpy(p.uid, o["uid"] | "", sizeof(p.uid));
        strlcpy(p.name, o["name"] | "?", sizeof(p.name));
        p.color = parseColor(o["color"] | "", 0xFFFFFF);
        p.pours = o["pours"] | 0;
        p.ml = o["ml"] | 0.0f;
        unsigned y = 0, m = 0, d = 0;
        p.night = sscanf(o["night"] | "", "%u-%u-%u", &y, &m, &d) == 3 ? y * 10000UL + m * 100UL + d : 0;
        p.nightPours = o["nightPours"] | 0;
        p.nightMl = o["nightMl"] | 0.0f;
      }
    }
    f.close();
  }
}

extern "C" void padPourStarted(uint8_t pos) {
  Pads::pourOpen = true;
  Pads::pourPlate = pos <= Pads::PLATES ? pos : 0;
  Pads::pourUid[0] = 0;
  if (!Pads::pourPlate) {                       // position unknown: if only one plate is taken, it's theirs
    for (uint8_t i = 0, n = 0; i < Pads::PLATES; i++)
      if (Pads::platePresent[i]) Pads::pourPlate = ++n == 1 ? i + 1 : 0;
  }
  if (Pads::pourPlate && Pads::platePresent[Pads::pourPlate - 1])
    strlcpy(Pads::pourUid, Pads::plateUid[Pads::pourPlate - 1], sizeof(Pads::pourUid));
}

// Books a counted pour to the person on the plate. Returns their name, or nullptr for no pad.
extern "C" const char* padPourCounted(float ml, uint32_t t, uint32_t night) {
  Pads::pourOpen = false;
  Pads::lastBooked = -1;
  if (!Pads::pourUid[0]) return nullptr;
  int8_t i = Pads::find(Pads::pourUid);
  if (i < 0) i = Pads::add(Pads::pourUid);
  if (i < 0) return nullptr;        // list full
  Pads::Person& p = Pads::people[i];
  p.pours++;
  p.ml += ml;
  if (p.night != night) { p.night = night; p.nightPours = 0; p.nightMl = 0.0f; }
  p.nightPours++;
  p.nightMl += ml;
  Pads::lastBooked = i;
  Pads::dirty = true;
  return p.name;
}

// tap_pour corrected the last pour (calibration): move the same difference onto that person.
extern "C" void padPourAdjust(float deltaMl) {
  if (Pads::lastBooked < 0 || Pads::lastBooked >= Pads::count) return;
  Pads::people[Pads::lastBooked].ml += deltaMl;
  Pads::people[Pads::lastBooked].nightMl += deltaMl;
  Pads::dirty = true;
}

extern "C" void padStatsReset() {
  Pads::resetCounts();
  Pads::dirty = true;
}

class GlassPadsUsermod : public Usermod {

  private:
    bool enabled = true;
    bool initDone = false, apiDone = false;
    int8_t sckPin = 12, misoPin = 13, mosiPin = 11;   // the S3 Pro's microSD bus, shared
    int8_t csPins[Pads::PLATES] = { 9, 10, 14 };      // reader under glass plate 1, 2, 3
    uint16_t pollMs = 60;             // one reader per poll, so each is read every 3 x pollMs
    uint16_t holdMs = 800;            // a pad stays "present" this long after its last read
    bool greet = true;
    uint16_t greetMs = 1500;
    bool maxGain = false;             // reader antenna gain to the top (for a thicker plate)

    MFRC522* readers[Pads::PLATES] = {};
    bool readerOk[Pads::PLATES] = {};
    uint8_t readerVersion[Pads::PLATES] = {};
    uint8_t next = 0;
    unsigned long lastPoll = 0;
    uint32_t greetColor = 0;
    unsigned long greetUntil = 0;

    // POST /api/pads arrives on the web server's task; loop() applies it.
    volatile uint8_t postAction = 0;  // 1 save, 2 forget, 3 reset, 4 claim a plate, 5 leave a plate
    uint8_t postPlate = 0;
    bool useReaders = false;          // RC522 readers fitted; without them people pick their plate on the page
    String postUid, postName, postColor;

    static const char _name[];

    // Reads the UID of a pad on reader r. WUPA instead of REQA, so a pad that was read and
    // halted on the last poll answers again: that's how we know it is still there.
    bool readPad(MFRC522& r, char* out) {
      r.PCD_WriteRegister(MFRC522::TxModeReg, 0x00);
      r.PCD_WriteRegister(MFRC522::RxModeReg, 0x00);
      r.PCD_WriteRegister(MFRC522::ModWidthReg, 0x26);
      byte atqa[2];
      byte size = sizeof(atqa);
      MFRC522::StatusCode s = r.PICC_WakeupA(atqa, &size);
      if (s != MFRC522::STATUS_OK && s != MFRC522::STATUS_COLLISION) return false;
      if (!r.PICC_ReadCardSerial()) return false;
      uint8_t n = min<uint8_t>(r.uid.size, Pads::UID_MAX);
      for (uint8_t i = 0; i < n; i++) sprintf(out + 2 * i, "%02X", r.uid.uidByte[i]);
      out[2 * n] = 0;
      r.PICC_HaltA();
      return n > 0;
    }

    void poll(uint8_t i) {
      if (!readers[i] || !readerOk[i]) return;
      char uid[Pads::UID_MAX * 2 + 1];
      unsigned long now = millis();
      if (readPad(*readers[i], uid)) {
        bool fresh = !Pads::platePresent[i] || strcmp(uid, Pads::plateUid[i]);
        strlcpy(Pads::plateUid[i], uid, sizeof(Pads::plateUid[i]));
        Pads::plateSeen[i] = now;
        Pads::platePresent[i] = true;
        Pads::plateManual[i] = false;
        // a pour with no pad yet takes the first one put down on its plate
        if (Pads::pourOpen && !Pads::pourUid[0] && Pads::pourPlate == i + 1)
          strlcpy(Pads::pourUid, uid, sizeof(Pads::pourUid));
        if (fresh && greet) {
          int8_t p = Pads::find(uid);
          greetColor = p >= 0 ? Pads::people[p].color : 0xFFFFFF;
          greetUntil = now + greetMs;
        }
      } else if (Pads::platePresent[i] && !Pads::plateManual[i] && now - Pads::plateSeen[i] > holdMs) {
        Pads::platePresent[i] = false;
      }
    }

    void startReaders() {
      for (uint8_t i = 0; i < Pads::PLATES; i++) { readerOk[i] = false; readerVersion[i] = 0; }
      if (sckPin < 0 || misoPin < 0 || mosiPin < 0) return;
      managed_pin_type bus[] = { { sckPin, true }, { misoPin, false }, { mosiPin, true } };
      if (!PinManager::allocateMultiplePins(bus, 3, PinOwner::UM_Unspecified)) { sckPin = misoPin = mosiPin = -1; return; }
      SPI.begin(sckPin, misoPin, mosiPin, -1);
      for (uint8_t i = 0; i < Pads::PLATES; i++) {
        if (csPins[i] < 0) continue;
        if (!PinManager::allocatePin(csPins[i], true, PinOwner::UM_Unspecified)) { csPins[i] = -1; continue; }
        if (!readers[i]) readers[i] = new MFRC522(csPins[i], MFRC522::UNUSED_PIN);
        readers[i]->PCD_Init();
        if (maxGain) readers[i]->PCD_SetAntennaGain(MFRC522::RxGain_max);
        readerVersion[i] = readers[i]->PCD_ReadRegister(MFRC522::VersionReg);
        readerOk[i] = readerVersion[i] != 0x00 && readerVersion[i] != 0xFF;   // nothing answering
      }
    }

    void sendPads(AsyncWebServerRequest* request) {
      AsyncJsonResponse* response = new AsyncJsonResponse(12288);
      JsonObject root = response->getRoot().as<JsonObject>();
      JsonArray plates = root.createNestedArray("plates");
      plates.add(nullptr);            // index 0 = between, like /api/pours
      for (uint8_t i = 0; i < Pads::PLATES; i++) {
        if (!Pads::platePresent[i]) { plates.add(nullptr); continue; }
        JsonObject o = plates.createNestedObject();
        o["uid"] = Pads::plateUid[i];
        int8_t p = Pads::find(Pads::plateUid[i]);
        if (p >= 0) o["name"] = Pads::people[p].name;
        if (Pads::plateManual[i]) o["manual"] = true;
      }
      JsonArray ok = root.createNestedArray("readers");
      ok.add(nullptr);
      for (uint8_t i = 0; i < Pads::PLATES; i++) ok.add(readerOk[i]);
      Pads::toJson(root.createNestedArray("people"));
      response->setLength();
      request->send(response);
    }

    void handlePost(AsyncWebServerRequest* request) {
      const char* json = "application/json";
      if (postAction) { request->send(409, json, "{\"error\":\"busy, try again\"}"); return; }
      auto param = [request](const char* k) {
        return request->hasParam(k, true) ? request->getParam(k, true)->value() : String();
      };
      String action = param("action");
      // claim and leave are for everyone at the table; the rest changes the list, so it needs the PIN
      if (action != "claim" && action != "leave" && !correctPIN) { request->send(401, json, "{\"error\":\"locked\"}"); return; }
      String uid = param("uid");
      uid.toUpperCase();
      if ((action == "save" || action == "forget") && (uid.length() < 2 || uid.length() > Pads::UID_MAX * 2)) {
        request->send(400, json, "{\"error\":\"uid missing\"}");
        return;
      }
      if (action == "save") {
        postUid = uid;
        postName = param("name");
        postName.trim();
        postColor = param("color");
        postAction = 1;
      } else if (action == "forget") {
        postUid = uid;
        postAction = 2;
      } else if (action == "reset") {
        postAction = 3;
      } else if (action == "claim" || action == "leave") {
        int plate = param("plate").toInt();
        postName = param("name");
        postName.trim();
        if (plate < 1 || plate > Pads::PLATES) { request->send(400, json, "{\"error\":\"plate must be 1-3\"}"); return; }
        if (action == "claim" && (postName.length() < 1 || postName.length() > 16)) {
          request->send(400, json, "{\"error\":\"name must be 1-16 characters\"}");
          return;
        }
        postPlate = plate;
        postColor = param("color");
        postAction = action == "claim" ? 4 : 5;
      } else {
        request->send(400, json, "{\"error\":\"action must be claim, leave, save, forget or reset\"}");
        return;
      }
      request->send(200, json, "{\"ok\":true}");
    }

    // Someone picked a plate on the stats page: they are known by name ("M:" + name in capitals as their id,
    // so the same name on another phone is the same person), and leave any other plate they were on.
    void claim(uint8_t plate, String name, const String& color) {
      String uid = "M:" + name;
      uid.toUpperCase();
      uid = uid.substring(0, Pads::UID_MAX * 2);
      int8_t i = Pads::find(uid.c_str());
      if (i < 0) {
        i = Pads::add(uid.c_str());
        if (i < 0) return;            // list full
        strlcpy(Pads::people[i].name, name.c_str(), sizeof(Pads::people[i].name));
      }
      if (color.length()) Pads::people[i].color = Pads::parseColor(color.c_str(), Pads::people[i].color);
      for (uint8_t k = 0; k < Pads::PLATES; k++)
        if (k != plate && Pads::plateManual[k] && !strcmp(Pads::plateUid[k], uid.c_str())) {
          Pads::platePresent[k] = Pads::plateManual[k] = false;
          Pads::plateUid[k][0] = 0;
        }
      strlcpy(Pads::plateUid[plate], uid.c_str(), sizeof(Pads::plateUid[plate]));
      Pads::platePresent[plate] = Pads::plateManual[plate] = true;
      // a pour already running on that plate goes to them
      if (Pads::pourOpen && !Pads::pourUid[0] && Pads::pourPlate == plate + 1) strlcpy(Pads::pourUid, uid.c_str(), sizeof(Pads::pourUid));
      if (greet) { greetColor = Pads::people[i].color; greetUntil = millis() + greetMs; }
    }

    void applyPost() {
      uint8_t a = postAction;
      if (a == 1) {
        int8_t i = Pads::find(postUid.c_str());
        if (i < 0) i = Pads::add(postUid.c_str());
        if (i >= 0) {
          if (postName.length()) strlcpy(Pads::people[i].name, postName.c_str(), sizeof(Pads::people[i].name));
          Pads::people[i].color = Pads::parseColor(postColor.c_str(), Pads::people[i].color);
        }
      } else if (a == 2) {
        Pads::forget(postUid.c_str());
      } else if (a == 3) {
        Pads::resetCounts();
      } else if (a == 4) {
        claim(postPlate - 1, postName, postColor);
      } else if (a == 5) {
        Pads::platePresent[postPlate - 1] = Pads::plateManual[postPlate - 1] = false;
        Pads::plateUid[postPlate - 1][0] = 0;
      }
      postAction = 0;
      Pads::save();
    }

  public:
    void setup() override {
      Pads::load();
      if (enabled && useReaders) startReaders();
      initDone = true;
    }

    void connected() override {
      if (apiDone) return;
      server.on(F("/api/pads"), HTTP_GET, [this](AsyncWebServerRequest* r) { sendPads(r); });
      server.on(F("/api/pads"), HTTP_POST, [this](AsyncWebServerRequest* r) { handlePost(r); });
      apiDone = true;
    }

    void loop() override {
      if (postAction) applyPost();
      if (Pads::dirty) Pads::save();
      if (!enabled || millis() - lastPoll < pollMs) return;
      lastPoll = millis();
      poll(next);
      next = (next + 1) % Pads::PLATES;
    }

    // Short pulse of the person's colour round the halo (segment 0) when a pad goes down.
    void handleOverlayDraw() override {
      if (!greetUntil) return;
      long left = long(greetUntil - millis());
      if (left <= 0) { greetUntil = 0; return; }
      Segment& seg = strip.getSegment(0);
      unsigned n = seg.stop > seg.start ? seg.stop - seg.start : 0;
      uint8_t k = uint8_t(255L * left / max<uint16_t>(greetMs, 1));   // fades out
      uint32_t c = RGBW32(((greetColor >> 16) & 0xFF) * k / 255, ((greetColor >> 8) & 0xFF) * k / 255,
                          (greetColor & 0xFF) * k / 255, 0);
      for (unsigned i = 0; i < n; i++) strip.setPixelColor(seg.start + i, c);
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray info = user.createNestedArray(F("Glass pads"));
      String s;
      for (uint8_t i = 0; i < Pads::PLATES; i++) {
        if (i) s += F(", ");
        s += i + 1;
        s += ':';
        if (useReaders && !readerOk[i]) { s += F(" no reader"); continue; }
        if (!Pads::platePresent[i]) { s += F(" -"); continue; }
        int8_t p = Pads::find(Pads::plateUid[i]);
        s += ' ';
        s += p >= 0 ? Pads::people[p].name : Pads::plateUid[i];
      }
      info.add(s);
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"] = enabled;
      top["useReaders"] = useReaders;
      top["sckPin"] = sckPin;
      top["misoPin"] = misoPin;
      top["mosiPin"] = mosiPin;
      JsonArray cs = top.createNestedArray("csPins");
      for (uint8_t i = 0; i < Pads::PLATES; i++) cs.add(csPins[i]);
      top["pollMs"] = pollMs;
      top["holdMs"] = holdMs;
      top["greet"] = greet;
      top["greetMs"] = greetMs;
      top["maxGain"] = maxGain;
    }

    // Pins are taken once at boot; changing them needs a reboot.
    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool complete = !top.isNull();
      complete &= getJsonValue(top["enabled"], enabled, true);
      if (!initDone) complete &= getJsonValue(top["useReaders"], useReaders, false);
      if (!initDone) {
        complete &= getJsonValue(top["sckPin"], sckPin, 12);
        complete &= getJsonValue(top["misoPin"], misoPin, 13);
        complete &= getJsonValue(top["mosiPin"], mosiPin, 11);
        for (uint8_t i = 0; i < Pads::PLATES; i++) complete &= getJsonValue(top["csPins"][i], csPins[i], csPins[i]);
      }
      complete &= getJsonValue(top["pollMs"], pollMs, 60);
      complete &= getJsonValue(top["holdMs"], holdMs, 800);
      complete &= getJsonValue(top["greet"], greet, true);
      complete &= getJsonValue(top["greetMs"], greetMs, 1500);
      complete &= getJsonValue(top["maxGain"], maxGain, false);
      pollMs = max<uint16_t>(pollMs, 20);
      return complete;
    }

    void appendConfigData() override {
      oappend(F("addInfo('GlassPads:useReaders',0,'RC522 readers fitted (reboot); off = people pick their plate on the stats page');"));
      oappend(F("addInfo('GlassPads:csPins',1,'chip select of the readers under plates 1, 2, 3 (reboot)');"));
      oappend(F("addInfo('GlassPads:sckPin',1,'shared SPI bus (reboot)');"));
      oappend(F("addInfo('GlassPads:holdMs',1,'ms a pad counts as there after its last read');"));
      oappend(F("addInfo('GlassPads:greetMs',1,'ms the halo shows the colour of a pad put down');"));
    }
};

const char GlassPadsUsermod::_name[] PROGMEM = "GlassPads";

static GlassPadsUsermod glass_pads;
REGISTER_USERMOD(glass_pads);
