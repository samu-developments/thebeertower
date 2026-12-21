// Saving, picking and deleting games must not disturb the other games.
#include "../usermods/drink_games/drink_games.cpp"
#include "check.h"
#include <string>
extern "C" bool tapPlaySound(const char* p) { sim::sounds.push_back(p); return true; }
static DynamicJsonDocument games() { DynamicJsonDocument d(24576); deserializeJson(d, call("GET /api/games").body); return d; }
static void post(std::map<std::string, std::string> p) { CHECK(call("POST /api/games", p).code == 200, "POST %s", p["action"].c_str()); usermod_drink_games.loop(); }
int main() {
  usermod_drink_games.setup(); usermod_drink_games.connected();
  post({{"action", "save"}, {"game", "{\"id\":\"mine\",\"name\":\"Mine\",\"rules\":[{\"type\":\"target\",\"ml\":250,\"tol\":20,\"sound\":\"/win.wav\",\"msg\":\"Miss\"}]}"}});
  { volatile char junk[6000]; for (auto& c : junk) c = 'x'; }      // reuse the stack, like the ESP32 does
  auto g = games();
  JsonObject mine; for (JsonObject o : g["games"].as<JsonArray>()) if (o["id"] == "mine") mine = o;
  CHECK(mine["rules"][0]["type"] == "target", "a saved rule keeps its type");
  post({{"action", "select"}, {"id", "roulette"}});
  post({{"action", "select"}, {"id", "mine"}});
  CHECK(Games::ruleCount == 1, "picking it again gives its rule (%d)", Games::ruleCount);
  post({{"action", "delete"}, {"id", "sip-minute"}});
  CHECK(std::string(Games::activeId()) == "mine" && Games::ruleCount == 1, "deleting another game leaves this one on: '%s'", Games::activeId());
  bool all = true;
  for (int i = 0; i < 300; i++) {
    call("POST /api/games", {{"action", "save"}, {"game", "{\"id\":\"mine\",\"name\":\"Mine\",\"rules\":[{\"type\":\"target\",\"ml\":250,\"tol\":20,\"msg\":\"A fairly long message " + std::to_string(i) + "\"}]}"}});
    usermod_drink_games.loop(); all &= Games::ruleCount == 1;
  }
  CHECK(all && games()["games"].size() == 4, "300 edits lose nothing (%d games)", int(games()["games"].size()));
  sim::sounds.clear(); gamePourCounted(1, 255, "Ola");
  CHECK(Games::scoreCount == 1 && Games::scores[0].hits == 1, "255 ml hits 250 +- 20");
  return done();
}
