#include "wled.h"
#include <mutex>

/*
 * Drinking games usermod for the beer tower.
 *
 * A game is a name and up to MAX_RULES rules. One game (or none) is active at a time. Rules:
 *
 * - chance: each counted pour has pct % chance to set it off: its sound plays, the halo flashes
 *   its colour and its message shows on the stats page. "who" limits it to one person's pad
 *   (by name, empty = anyone, "Guest" = pours with no pad).
 * - timer: goes off every minS..maxS seconds (equal = fixed, e.g. "everyone sips every minute").
 * - target: every pour should be ml +- tol, and never tighter than +-10 % of ml. A hit plays "sound", a miss plays "sound2"; hits and
 *   tries are kept per person while the game runs.
 *
 * Sounds are WAV files in WLED's file system (upload at http://<tower>/edit or on the stats page),
 * played through tap_pour's speaker with tapPlaySound(). A missing file just plays nothing.
 * Games are kept in /games.json; with no file, a few starter games are made.
 *
 * GET /api/games: games, active game, sounds on flash, recent events, scores, seconds to the next
 * timer. POST /api/games: action=select&id=.. (empty = no game) and action=scores (clear scores)
 * work for anyone; action=save&game=<json> (also makes it the active game) and action=delete&id=.. need WLED's settings PIN.
 */

// From tap_pour: queues a WAV file on the speaker. False if there is no speaker or no such file.
extern "C" bool tapPlaySound(const char* path) __attribute__((weak));
// tap_pour calls this for each counted pour (weak there, so tap_pour builds without this usermod).
extern "C" void gamePourCounted(uint8_t pos, float ml, const char* who);

namespace Games {

  const uint8_t MAX_RULES = 6;
  const uint8_t MAX_SCORES = 32;
  const uint8_t EVENTS = 12;
  const char* FILE_NAME = "/games.json";
  enum Type : uint8_t { NONE = 0, CHANCE, TIMER, TARGET };

  struct Rule {
    uint8_t type;
    uint8_t pct;                      // chance
    uint16_t minS, maxS;              // timer
    uint16_t ml, tol;                 // target
    char sound[24], sound2[24];       // sound2 = target miss
    char who[17];
    char msg[48];
    uint32_t color;
    unsigned long next;               // timer: millis() it goes off
  };
  struct Score { char who[17]; uint16_t hits, tries; int16_t best; };   // best = smallest |diff| in ml
  struct Event { uint32_t t; char text[96]; };

  std::mutex docLock;                 // the web server reads doc from its own task while loop() changes it
  DynamicJsonDocument* doc = nullptr; // { "active": id, "games": [ { id, name, rules: [...] } ] }
  Rule rules[MAX_RULES] = {};
  uint8_t ruleCount = 0;
  Score scores[MAX_SCORES] = {};
  uint8_t scoreCount = 0;
  Event events[EVENTS] = {};          // newest first
  uint8_t eventCount = 0;

  uint32_t parseColor(const char* s, uint32_t fallback) {
    if (s && *s == '#') s++;
    if (!s || strlen(s) != 6) return fallback;
    char* end;
    unsigned long v = strtoul(s, &end, 16);
    return *end ? fallback : uint32_t(v);
  }

  Type typeOf(const char* s) {
    if (!s) return NONE;
    if (!strcmp(s, "chance")) return CHANCE;
    if (!strcmp(s, "timer")) return TIMER;
    if (!strcmp(s, "target")) return TARGET;
    return NONE;
  }

  void soundPath(const char* in, char* out) {   // "sip" or "sip.wav" -> "/sip.wav"
    out[0] = 0;
    if (!in || !*in) return;
    snprintf(out, 24, "%s%s%s", *in == '/' ? "" : "/", in, strstr(in, ".wav") ? "" : ".wav");
  }

  void schedule(Rule& r) {
    uint16_t lo = max<uint16_t>(5, min(r.minS, r.maxS)), hi = max<uint16_t>(lo, max(r.minS, r.maxS));
    r.next = millis() + 1000UL * random(lo, hi + 1);
  }

  // Reads one rule from JSON, clamped to sane values. Used for both loading and checking a save.
  bool parseRule(JsonObject o, Rule& r) {
    r = {};
    r.type = typeOf(o["type"] | "");
    if (r.type == NONE) return false;
    r.pct = constrain(int(o["pct"] | 10), 0, 100);
    r.minS = constrain(int(o["minS"] | 60), 5, 36000);
    r.maxS = constrain(int(o["maxS"] | int(r.minS)), int(r.minS), 36000);
    r.ml = constrain(int(o["ml"] | 200), 10, 2000);
    r.tol = constrain(int(o["tol"] | 10), 0, 500);
    soundPath(o["sound"] | "", r.sound);
    soundPath(o["sound2"] | "", r.sound2);
    strlcpy(r.who, o["who"] | "", sizeof(r.who));
    strlcpy(r.msg, o["msg"] | "", sizeof(r.msg));
    r.color = parseColor(o["color"] | "", 0xF2B134);
    return true;
  }

  JsonObject findGame(const char* id) {
    for (JsonObject g : (*doc)["games"].as<JsonArray>()) if (!strcmp(g["id"] | "", id)) return g;
    return JsonObject();
  }

  const char* activeId() { return (*doc)["active"] | ""; }

  void loadRules() {
    ruleCount = 0;
    JsonObject g = findGame(activeId());
    if (g.isNull()) return;
    for (JsonObject o : g["rules"].as<JsonArray>()) {
      if (ruleCount >= MAX_RULES) break;
      if (parseRule(o, rules[ruleCount])) {
        if (rules[ruleCount].type == TIMER) schedule(rules[ruleCount]);
        ruleCount++;
      }
    }
  }

  void log(const char* text) {
    memmove(&events[1], &events[0], sizeof(Event) * (EVENTS - 1));
    events[0].t = toki.getTime().sec ? uint32_t(localTime) : 0;
    strlcpy(events[0].text, text, sizeof(events[0].text));
    eventCount = min<uint8_t>(eventCount + 1, EVENTS);
  }

  void save() {
    File f = WLED_FS.open(FILE_NAME, "w");
    if (!f) return;
    serializeJson(*doc, f);
    f.close();
  }

  void starters() {
    doc->clear();
    (*doc)["active"] = "";
    JsonArray games = doc->createNestedArray("games");
    const char* json[] = {
      "{\"id\":\"sip-minute\",\"name\":\"Sip every minute\",\"rules\":[{\"type\":\"timer\",\"minS\":60,\"maxS\":60,"
        "\"sound\":\"/sip.wav\",\"msg\":\"Everyone takes a sip!\",\"color\":\"#F2B134\"}]}",
      "{\"id\":\"surprise-sips\",\"name\":\"Surprise sips\",\"rules\":[{\"type\":\"timer\",\"minS\":120,\"maxS\":600,"
        "\"sound\":\"/sip.wav\",\"msg\":\"Surprise! Everyone drinks.\",\"color\":\"#5CC8FF\"}]}",
      "{\"id\":\"roulette\",\"name\":\"Tap roulette\",\"rules\":[{\"type\":\"chance\",\"pct\":17,"
        "\"sound\":\"/boom.wav\",\"msg\":\"Bang! Down your glass.\",\"color\":\"#FF3B30\"}]}",
      "{\"id\":\"perfect-pour\",\"name\":\"Perfect 200 ml\",\"rules\":[{\"type\":\"target\",\"ml\":200,\"tol\":15,"
        "\"sound\":\"/win.wav\",\"sound2\":\"/fail.wav\",\"msg\":\"Miss: drink a penalty sip\",\"color\":\"#7BE08A\"}]}",
    };
    for (const char* j : json) {
      StaticJsonDocument<512> one;
      if (!deserializeJson(one, j)) games.add(one.as<JsonObject>());
    }
  }

  void load() {
    if (!doc) doc = new DynamicJsonDocument(16384);
    File f = WLED_FS.open(FILE_NAME, "r");
    bool ok = f && !deserializeJson(*doc, f) && (*doc)["games"].is<JsonArray>();
    if (f) f.close();
    if (!ok) { starters(); save(); }
    loadRules();
  }

  Score* score(const char* who) {
    for (uint8_t i = 0; i < scoreCount; i++) if (!strcmp(scores[i].who, who)) return &scores[i];
    if (scoreCount >= MAX_SCORES) return nullptr;
    Score& s = scores[scoreCount++] = {};
    strlcpy(s.who, who, sizeof(s.who));
    s.best = -1;
    return &s;
  }
}

class DrinkGamesUsermod : public Usermod {

  private:
    bool enabled = true;
    bool initDone = false, apiDone = false;
    uint16_t flashMs = 2000;
    uint32_t flashColor = 0;
    unsigned long flashUntil = 0;

    // POSTs arrive on the web server's task; loop() applies them.
    volatile uint8_t postAction = 0;  // 1 select, 2 save, 3 delete, 4 clear scores
    String postId, postGame;

    static const char _name[];

    void fire(const Games::Rule& r, const char* sound, const char* text) {
      if (sound[0] && tapPlaySound) tapPlaySound(sound);
      flashColor = r.color;
      flashUntil = millis() + flashMs;
      Games::log(text);
    }

    void applyPost() {
      std::lock_guard<std::mutex> hold(Games::docLock);
      uint8_t a = postAction;
      if (a == 1) {
        // As a String, so ArduinoJson copies it: a const char* would only be pointed at, and the next POST changes postId
        (*Games::doc)["active"] = Games::findGame(postId.c_str()).isNull() ? String() : postId;
        Games::scoreCount = 0;
        Games::loadRules();
        JsonObject g = Games::findGame(Games::activeId());
        String t = g.isNull() ? String(F("Game stopped")) : String(F("Game on: ")) + (g["name"] | "");
        Games::log(t.c_str());
        Games::save();
      } else if (a == 2) {
        StaticJsonDocument<3072> in;
        if (!deserializeJson(in, postGame)) {
          JsonObject g = in.as<JsonObject>();
          String id = g["id"] | "";
          if (!id.length()) id = String("g") + String(millis(), 36);
          JsonObject old = Games::findGame(id.c_str());
          JsonArray games = (*Games::doc)["games"];
          if (old.isNull()) old = games.createNestedObject();
          old.clear();
          old["id"] = id;
          old["name"] = String(g["name"] | "Game").substring(0, 32);
          JsonArray rules = old.createNestedArray("rules");
          uint8_t n = 0;
          for (JsonObject o : g["rules"].as<JsonArray>()) {
            Games::Rule r;
            if (n >= Games::MAX_RULES || !Games::parseRule(o, r)) continue;
            JsonObject w = rules.createNestedObject();
            w["type"] = r.type == Games::CHANCE ? "chance" : r.type == Games::TIMER ? "timer" : "target";   // literals: `in` is gone after this
            if (r.type == Games::CHANCE) { w["pct"] = r.pct; w["who"] = r.who; }
            if (r.type == Games::TIMER) { w["minS"] = r.minS; w["maxS"] = r.maxS; }
            if (r.type == Games::TARGET) { w["ml"] = r.ml; w["tol"] = r.tol; w["sound2"] = r.sound2; }
            w["sound"] = r.sound;
            w["msg"] = r.msg;
            char c[8];
            snprintf(c, sizeof(c), "#%06X", unsigned(r.color));
            w["color"] = c;
            n++;
          }
          // Saving a game also starts it: before, a new or edited game was only stored, and the
          // game that was running (e.g. "Perfect 200 ml") kept scoring pours.
          bool changed = id != Games::activeId();
          (*Games::doc)["active"] = id;
          if (changed) Games::scoreCount = 0;
          Games::loadRules();
          String t = String(F("Game on: ")) + (old["name"] | "");
          Games::log(t.c_str());
          Games::save();
        }
      } else if (a == 3) {
        JsonArray games = (*Games::doc)["games"];
        for (size_t i = 0; i < games.size(); i++) if (postId == (games[i]["id"] | "")) { games.remove(i); break; }
        if (postId == Games::activeId()) { (*Games::doc)["active"] = ""; Games::loadRules(); }
        Games::save();
      } else if (a == 4) {
        Games::scoreCount = 0;
      }
      Games::doc->garbageCollect();   // replaced texts keep their space until this, and a full doc would lose rules
      postGame = String();
      postAction = 0;
    }

    void sendGames(AsyncWebServerRequest* request) {
      std::lock_guard<std::mutex> hold(Games::docLock);
      AsyncJsonResponse* response = new AsyncJsonResponse(24576);
      JsonObject root = response->getRoot().as<JsonObject>();
      root["active"] = Games::activeId();
      root["games"] = (*Games::doc)["games"];
      long next = -1;
      for (uint8_t i = 0; i < Games::ruleCount; i++) {
        if (Games::rules[i].type != Games::TIMER) continue;
        long left = long(Games::rules[i].next - millis()) / 1000;
        if (next < 0 || left < next) next = max(0L, left);
      }
      if (next >= 0) root["nextS"] = next;
      JsonArray ev = root.createNestedArray("events");
      for (uint8_t i = 0; i < Games::eventCount; i++) {
        JsonObject o = ev.createNestedObject();
        o["t"] = Games::events[i].t;
        o["text"] = Games::events[i].text;
      }
      JsonArray sc = root.createNestedArray("scores");
      for (uint8_t i = 0; i < Games::scoreCount; i++) {
        JsonObject o = sc.createNestedObject();
        o["who"] = Games::scores[i].who;
        o["hits"] = Games::scores[i].hits;
        o["tries"] = Games::scores[i].tries;
        o["best"] = Games::scores[i].best;
      }
      JsonArray snd = root.createNestedArray("sounds");
      File dir = WLED_FS.open("/", "r");
      for (File f = dir.openNextFile(); f; f = dir.openNextFile()) {
        String n = f.name();
        if (!n.startsWith("/")) n = "/" + n;
        if (n.endsWith(".wav")) snd.add(n);
      }
      dir.close();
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
      if ((action == "save" || action == "delete") && !correctPIN) {
        request->send(401, json, "{\"error\":\"locked\"}");
        return;
      }
      if (action == "select") { postId = param("id"); postAction = 1; }
      else if (action == "save") {
        postGame = param("game");
        if (postGame.length() < 2 || postGame.length() > 3000) { request->send(400, json, "{\"error\":\"game missing or too big\"}"); return; }
        postAction = 2;
      }
      else if (action == "delete") { postId = param("id"); postAction = 3; }
      else if (action == "scores") postAction = 4;
      else { request->send(400, json, "{\"error\":\"action must be select, save, delete or scores\"}"); return; }
      request->send(200, json, "{\"ok\":true}");
    }

  public:
    // Called by tap_pour (through gamePourCounted) after each counted pour.
    void pourCounted(uint8_t pos, float ml, const char* who) {
      if (!enabled || !initDone) return;
      const char* name = who && *who ? who : "Guest";
      char text[96];
      for (uint8_t i = 0; i < Games::ruleCount; i++) {
        Games::Rule& r = Games::rules[i];
        if (r.type == Games::CHANCE) {
          if (r.who[0] && strcasecmp(r.who, name)) continue;
          if (random(100) >= r.pct) continue;
          snprintf(text, sizeof(text), "%s: %s", name, r.msg[0] ? r.msg : "drink!");
          fire(r, r.sound, text);
        } else if (r.type == Games::TARGET) {
          int diff = int(roundf(ml)) - r.ml;
          int tol = max(int(r.tol), int(roundf(r.ml * 0.1f)));   // always at least 10 % leeway
          bool hit = abs(diff) <= tol;
          Games::Score* s = Games::score(name);
          if (s) {
            s->tries++;
            if (hit) s->hits++;
            if (s->best < 0 || abs(diff) < s->best) s->best = abs(diff);
          }
          // Name the target so a miss explains itself ("50 ml, target 200 (-150)").
          snprintf(text, sizeof(text), "%s poured %d ml, target %u\xC2\xB1%u (%+d): %s", name, int(roundf(ml)),
                   unsigned(r.ml), unsigned(tol), diff, hit ? "spot on!" : (r.msg[0] ? r.msg : "miss"));
          Games::Rule shown = r;
          if (!hit) shown.color = 0xFF3B30;
          fire(shown, hit ? r.sound : r.sound2, text);
        }
      }
    }

    void setup() override {
      if (!initDone) Games::load();
      initDone = true;
    }

    void connected() override {
      if (apiDone) return;
      apiDone = true;
      server.on(F("/api/games"), HTTP_GET, [this](AsyncWebServerRequest* r) { sendGames(r); });
      server.on(F("/api/games"), HTTP_POST, [this](AsyncWebServerRequest* r) { handlePost(r); });
    }

    void loop() override {
      if (postAction) applyPost();
      if (!enabled) return;
      for (uint8_t i = 0; i < Games::ruleCount; i++) {
        Games::Rule& r = Games::rules[i];
        if (r.type != Games::TIMER || long(millis() - r.next) < 0) continue;
        Games::schedule(r);
        fire(r, r.sound, r.msg[0] ? r.msg : "Everyone drinks!");
      }
    }

    // Pulses the halo (segment 0) in the rule's colour when it goes off.
    void handleOverlayDraw() override {
      if (!flashUntil) return;
      long left = long(flashUntil - millis());
      if (left <= 0) { flashUntil = 0; return; }
      Segment& seg = strip.getSegment(0);
      unsigned n = seg.stop > seg.start ? seg.stop - seg.start : 0;
      bool on = (left / 250) % 2 == 0;           // blinks 4 times a second
      uint32_t c = on ? RGBW32((flashColor >> 16) & 0xFF, (flashColor >> 8) & 0xFF, flashColor & 0xFF, 0) : 0;
      for (unsigned i = 0; i < n; i++) strip.setPixelColor(seg.start + i, c);
    }

    void addToJsonInfo(JsonObject& root) override {
      JsonObject user = root["u"];
      if (user.isNull()) user = root.createNestedObject("u");
      JsonArray info = user.createNestedArray(F("Drinking game"));
      JsonObject g = Games::findGame(Games::activeId());
      info.add(g.isNull() ? "none" : (g["name"] | "?"));
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"] = enabled;
      top["flashMs"] = flashMs;
    }

    bool readFromConfig(JsonObject& root) override {
      JsonObject top = root[FPSTR(_name)];
      bool complete = !top.isNull();
      complete &= getJsonValue(top["enabled"], enabled, true);
      complete &= getJsonValue(top["flashMs"], flashMs, 2000);
      return complete;
    }

    void appendConfigData() override {
      oappend(F("addInfo('DrinkGames:flashMs',1,'ms the halo blinks when a game rule goes off');"));
    }
};

const char DrinkGamesUsermod::_name[] PROGMEM = "DrinkGames";

static DrinkGamesUsermod drink_games;
REGISTER_USERMOD(drink_games);

extern "C" void gamePourCounted(uint8_t pos, float ml, const char* who) { drink_games.pourCounted(pos, ml, who); }
