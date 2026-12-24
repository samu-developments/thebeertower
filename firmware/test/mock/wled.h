#pragma once
// Just enough of Arduino, ESP-IDF and WLED for the tower's usermods to compile and run on a PC, with a clock and
// pins the tests control. Nothing here talks to hardware. ArduinoJson is WLED's own copy (see run.sh).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <functional>
#include <map>
#include <string>
#include <strings.h>
#include <vector>

struct String : std::string {
  using std::string::string;
  String() {}
  String(const std::string& s) : std::string(s) {}
  String(const char* s) : std::string(s ? s : "") {}
  explicit String(int v, int base = 10) { char b[40]; snprintf(b, sizeof b, base == 16 ? "%x" : "%d", v); assign(b); }
  explicit String(unsigned v) : std::string(std::to_string(v)) {}
  explicit String(unsigned long v, int = 10) : std::string(std::to_string(v)) {}
  explicit String(float v, int d = 2) { char b[40]; snprintf(b, sizeof b, "%.*f", d, v); assign(b); }
  bool concat(const char* s) { append(s); return true; }
  bool startsWith(const char* s) const { return rfind(s, 0) == 0; }
  bool endsWith(const char* s) const { size_t n = strlen(s); return size() >= n && !compare(size() - n, n, s); }
  int indexOf(const char* s, int from = 0) const { size_t p = find(s, from); return p == npos ? -1 : int(p); }
  int indexOf(char c, int from = 0) const { size_t p = find(c, from); return p == npos ? -1 : int(p); }
  String substring(int a, int b) const { return String(substr(a, b - a)); }
  String substring(int a) const { return String(substr(a)); }
  int toInt() const { return atoi(c_str()); }
  float toFloat() const { return atof(c_str()); }
  void remove(int a) { erase(a); }
  void trim() { while (size() && isspace(back())) pop_back(); while (size() && isspace(front())) erase(0, 1); }
  private: using std::string::const_iterator;   // so ArduinoJson takes it for an Arduino String, not a container
  public:
  void toLowerCase() { for (char& c : *this) c = tolower(c); }
};
struct StringSumHelper : String { using String::String; };
inline String operator+(const String& a, const String& b) { return String(static_cast<const std::string&>(a) + static_cast<const std::string&>(b)); }
inline String operator+(const String& a, const char* b) { return String(static_cast<const std::string&>(a) + b); }
inline String operator+(const char* a, const String& b) { return String(a + static_cast<const std::string&>(b)); }
inline String operator+(const String& a, int b) { return a + String(b); }
inline String operator+(const String& a, unsigned long b) { return a + String(b); }
inline String operator+(const String& a, uint8_t b) { return a + String(int(b)); }

#define ARDUINOJSON_ENABLE_ARDUINO_STRING 1
#define ARDUINOJSON_ENABLE_PROGMEM 0
#include "ArduinoJson-v6.h"

#define F(x) x
#define FPSTR(x) x
#define PROGMEM
#define PI 3.14159265f
#define ESP_IDF_VERSION_MAJOR 4
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define INPUT_PULLUP 2
#define USERMOD_ID_AUDIOREACTIVE 0
using std::max; using std::min; using std::isnan;
#define constrain(x, a, b) ((x) < (a) ? (a) : ((x) > (b) ? (b) : (x)))
#if !defined(__GLIBC__) || !__GLIBC_PREREQ(2, 38)
inline size_t strlcpy(char* d, const char* s, size_t n) { if (n) { strncpy(d, s, n - 1); d[n - 1] = 0; } return strlen(s); }
#endif

namespace sim {                       // what the tests set and look at
  inline unsigned long ms = 0;
  inline std::map<int, int> pin;      // digitalRead
  inline std::function<int(int)> adc = [](int) { return 0; };
  inline std::function<void(int, int)> onWrite = [](int, int) {};
  inline std::function<int(int)> onRead;
  inline std::vector<std::string> sounds;   // everything queued for the speaker
  inline std::map<std::string, std::string> files;
  inline std::vector<uint32_t> leds = std::vector<uint32_t>(127);
}
inline unsigned long millis() { return sim::ms; }
inline void delayMicroseconds(int) {}
inline void pinMode(int, int) {}
inline void digitalWrite(int p, int v) { sim::onWrite(p, v); }
inline int digitalRead(int p) { return sim::onRead ? sim::onRead(p) : sim::pin.count(p) ? sim::pin[p] : HIGH; }
inline int analogRead(int p) { return sim::adc(p); }
inline long random(long a, long b) { return a + rand() % (b - a); }
inline long random(long b) { return rand() % b; }

typedef int portMUX_TYPE;
#define portMUX_INITIALIZER_UNLOCKED 0
#define portENTER_CRITICAL(x) (void)(x)
#define portEXIT_CRITICAL(x) (void)(x)
#define portMAX_DELAY 0xffffffff
#define pdTRUE 1
typedef void* QueueHandle_t;
inline QueueHandle_t xQueueCreate(int, int) { return (void*)1; }
inline int xQueueReceive(QueueHandle_t, void*, uint32_t) { return 0; }
inline int uxQueueMessagesWaiting(QueueHandle_t) { return 0; }
inline void xQueueOverwrite(QueueHandle_t, const void* p) { sim::sounds.push_back((const char*)p); }
inline void xTaskCreate(void (*)(void*), const char*, int, void*, int, void*) {}

struct i2s_config_t { int mode, sample_rate, bits_per_sample, channel_format, communication_format, dma_buf_count, dma_buf_len; bool tx_desc_auto_clear; };
struct i2s_pin_config_t { int mck_io_num, bck_io_num, ws_io_num, data_out_num, data_in_num; };
typedef int i2s_mode_t;
enum { I2S_MODE_MASTER, I2S_MODE_TX, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_FMT_RIGHT_LEFT, I2S_COMM_FORMAT_STAND_I2S, I2S_NUM_0, I2S_PIN_NO_CHANGE, I2S_CHANNEL_STEREO, ESP_OK = 0 };
inline int i2s_driver_install(int, void*, int, void*) { return ESP_OK; }
inline int i2s_set_pin(int, void*) { return ESP_OK; }
inline void i2s_driver_uninstall(int) {}
inline void i2s_set_clk(int, uint32_t, int, int) {}
inline void i2s_write(int, const void*, size_t n, size_t* w, uint32_t) { *w = n; }

enum { SeekCur = 1 };
struct File {
  std::string name_, data; size_t at = 0; bool ok = false, w = false;
  explicit operator bool() const { return ok; }
  size_t read(uint8_t* b, size_t n) { n = min(n, data.size() - at); memcpy(b, data.data() + at, n); at += n; return n; }
  int read() { return at < data.size() ? uint8_t(data[at++]) : -1; }
  size_t readBytes(char* b, size_t n) { return read((uint8_t*)b, n); }
  size_t write(uint8_t c) { sim::files[name_] += char(c); return 1; }
  size_t write(const uint8_t* b, size_t n) { sim::files[name_].append((const char*)b, n); return n; }
  void seek(size_t n, int) { at = min(at + n, data.size()); }
  void close() { ok = false; }
  const char* name() const { return name_.c_str(); }
  size_t size() const { return data.size(); }
  File openNextFile() { return File(); }
};
struct FS {
  File open(const String& n, const char* mode) {
    File f; f.name_ = n;
    if (*mode == 'w') { sim::files[n] = ""; f.ok = f.w = true; }
    else if (sim::files.count(n)) { f.data = sim::files[n]; f.ok = true; }
    return f;
  }
  bool exists(const String& n) { return sim::files.count(n); }
};
inline FS WLED_FS;

struct IPAddress {
  uint32_t v = 0;
  operator uint32_t() const { return v; }
  uint8_t& operator[](int i) { return ((uint8_t*)&v)[i]; }
  bool fromString(const String&) { return false; }
  String toString() { return String("0.0.0.0"); }
};
struct WiFiUDP {
  bool begin(int) { return true; } void stop() {}
  bool beginPacket(IPAddress, int) { return true; } void write(const uint8_t*, size_t) {} void endPacket() {}
  int parsePacket() { return 0; } int read(uint8_t*, int) { return 0; } IPAddress remoteIP() { return {}; }
};
struct { IPAddress localIP() { return {}; } IPAddress subnetMask() { return {}; } int hostByName(const char*, IPAddress&) { return 0; } } inline WiFi;
struct { IPAddress queryHost(const char*, int) { return {}; } } inline MDNS;
inline bool WLED_CONNECTED = false;
inline char serverDescription[] = "tower";

struct managed_pin_type { int8_t pin; bool out; };
enum class PinOwner { UM_Unspecified };
struct PinManager {
  static bool allocatePin(int, bool, PinOwner) { return true; }
  static bool allocateMultiplePins(const managed_pin_type*, int, PinOwner) { return true; }
  static void deallocatePin(int, PinOwner) {}
  static void deallocateMultiplePins(const managed_pin_type*, int, PinOwner) {}
};

struct Segment { unsigned start, stop; uint8_t speed = 0, intensity = 0; bool isActive() { return true; } bool isSelected() { return true; } };
struct um_data_t { size_t u_size; void** u_data; };
namespace sim { inline um_data_t* audio = nullptr; }
struct UsermodManager { static bool getUMData(um_data_t** d, uint8_t) { *d = sim::audio; return sim::audio; } };
inline uint32_t analogReadMilliVolts(int) { return 2000; }
enum { ADC_11db };
inline void analogSetPinAttenuation(int, int) {}
struct Strip {
  Segment seg[3] = { { 0, 88 }, { 88, 112 }, { 112, 127 } };
  Segment& getSegment(int i) { return seg[i]; }
  unsigned getSegmentsNum() { return 3; }
  void setPixelColor(unsigned i, uint32_t c) { sim::leds[i] = c; }
  void trigger() {}
};
#define MA_FOR_ESP 120
struct Bus { uint16_t getMaxCurrent() { return 700; } uint16_t getLEDCurrent() { return 55; } };
struct BusManager { static uint16_t ablMilliampsMax() { return 700; } static Bus* getBus(int) { static Bus b; return &b; } };
inline bool gammaCorrectCol = true;
inline uint32_t gamma32inv(uint32_t c) {
  uint32_t out = 0;
  for (int i = 0; i < 32; i += 8) out |= uint32_t(lround(255 * pow((c >> i & 255) / 255.0, 1 / 2.2))) << i;
  return out;
}
inline Strip strip;
inline uint32_t RGBW32(uint8_t r, uint8_t g, uint8_t b, uint8_t w) { return uint32_t(w) << 24 | r << 16 | g << 8 | b; }
inline uint8_t bri = 128, currentPreset = 1;
enum { CALL_MODE_BUTTON_PRESET, CALL_MODE_NO_NOTIFY };
inline void applyPreset(uint8_t p, int) { currentPreset = p; }
inline void stateUpdated(int) {}
inline bool configNeedsWrite = false, correctPIN = true;
inline unsigned long localTime = 1797885000UL;
inline int year(unsigned long) { return 2026; } inline int month(unsigned long) { return 12; } inline int day(unsigned long) { return 21; }
struct { struct T { uint32_t sec; }; T getTime() { return { uint32_t(localTime) }; } } inline toki;
inline void oappend(const char*) {}

template <typename D> bool getJsonValue(const JsonVariant& e, D& d) { if (e.isNull()) return false; d = e.as<D>(); return true; }
template <typename D, typename V> bool getJsonValue(const JsonVariant& e, D& d, const V v) { if (!getJsonValue(e, d)) { d = v; return false; } return true; }

// Web server: the tests call the handlers with call("POST /api/pours", {{"action","lever"}}) and get the body back.
enum { HTTP_GET, HTTP_POST };
struct AsyncWebParameter { String v; const String& value() const { return v; } };
struct AsyncWebServerResponse { std::string body; int code = 200; void addHeader(const char*, const char*) {} virtual void finish() {} virtual ~AsyncWebServerResponse() {} };
struct AsyncJsonResponse : AsyncWebServerResponse {
  DynamicJsonDocument doc;
  AsyncJsonResponse(bool) : doc(8192) { doc.to<JsonObject>(); }
  AsyncJsonResponse(int n) : doc(n) { doc.to<JsonObject>(); }
  JsonVariant getRoot() { return doc.as<JsonVariant>(); }
  void setLength() { body.clear(); serializeJson(doc, body); }
};
struct AsyncWebServerRequest {
  std::map<std::string, AsyncWebParameter> p; std::string body; int code = 0;
  bool hasParam(const char* k, bool = false) { return p.count(k); }
  AsyncWebParameter* getParam(const char* k, bool = false) { return &p[k]; }
  AsyncWebServerResponse* beginResponse(int c, const char*, const char* b) { auto* r = new AsyncWebServerResponse; r->code = c; r->body = b; return r; }
  void send(AsyncWebServerResponse* r) { body = r->body; code = r->code; delete r; }
  void send(int c, const char*, const char* b) { code = c; body = b; }
  void send(FS&, const String&, const char*) { code = 200; }
};
struct Server {
  std::map<std::string, std::function<void(AsyncWebServerRequest*)>> routes;
  void on(const char* u, int m, std::function<void(AsyncWebServerRequest*)> f) { routes[(m == HTTP_GET ? "GET " : "POST ") + std::string(u)] = f; }
};
inline Server server;
inline AsyncWebServerRequest call(const std::string& route, std::map<std::string, std::string> params = {}) {
  AsyncWebServerRequest r;
  for (auto& kv : params) r.p[kv.first].v = String(kv.second);
  server.routes.at(route)(&r);
  return r;
}

struct Usermod {
  virtual void setup() {} virtual void loop() {} virtual void connected() {} virtual void handleOverlayDraw() {}
  virtual void addToJsonInfo(JsonObject&) {} virtual void addToConfig(JsonObject&) {} virtual bool readFromConfig(JsonObject&) { return true; }
  virtual void appendConfigData() {} virtual ~Usermod() {}
};
#define REGISTER_USERMOD(x) Usermod& usermod_##x = x
