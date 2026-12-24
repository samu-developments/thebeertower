#include "wled.h"

#if ESP_IDF_VERSION_MAJOR >= 5
#include <driver/i2s_std.h>
#else
#include <driver/i2s.h>
#endif
#include "engine_synth.h"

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
 *
 * Sounds: a MAX98357A I2S amplifier drives the speaker in the column. When the tap opens,
 * one of /pull1.wav, /pull2.wav ... is played at random; when the pour ends (after
 * closeDelay), one of /close1.wav, /close2.wav ... Upload the files with WLED's file
 * editor (http://<tower>/edit). They must be PCM WAV, 8 or 16 bit, mono or stereo.
 * Playback runs in its own task, so the light keeps going while a sound plays.
 * With volFollow on, the volume follows the tap while pouring: volMin % of volume when
 * barely open, full volume when fully open, changing live while the sound plays.
 *
 * Pour stats: three A3144 hall switches in the halo ring, one under each place the cup's
 * marker magnet stops, say which glass position the tap is at (active low, 0 = between).
 * Each pour (open until closeDelay) is counted for that position, for the night and in
 * total. Volume is flowRate (ml/s, fully open) x opening x time; enter a measured pour as
 * calMl to correct flowRate. If a beer level (weight) usermod defines beerLevelMl(), the
 * weight drop is used instead and flowRate follows it; if no beer left the tower (just playing with the lever), the
 * pour isn't counted. A night runs from nightStart o'clock
 * to the same hour next day (needs WLED's time, NTP). Saved to /pours.json after each pour.
 * GET /api/pours returns it all as JSON; POST /api/pours with action=reset or
 * action=calibrate&ml=<measured> changes it; action=play&file=/x.wav
 * (or no file: a beep) plays a sound now to test the speaker. The page /stats.htm (firmware/web) shows it.
 * Switched on: a welcome light show (welcome, welcomeMs) runs over the normal effect, and
 * startSound (default /startup.wav) plays once (a ding without the
 * file, nothing if left empty). tapPlaySound() and tapPlayTone() let other usermods use the speaker.
 * With the glass_pads usermod built in, each pour is also booked to the person whose RFID pad
 * is on that glass plate, and the recent pours carry their name ("who").
 *
 * Wi-Fi speaker (piSound, on by default): every sound is also sent as a small UDP message (JSON, port
 * piPort 21330) to a Raspberry Pi running firmware/pi-speaker/tower_sound.py, which plays the same WAV
 * (fetched from the tower with GET /api/sound?f=/x.wav and cached) on its own speaker, at the same volume, following the
 * lever live. piHost empty = find the Pi by itself: send to the whole network until a Pi answers, then
 * to that Pi only. A hello with the list of WAVs goes out every minute so the Pi can keep its copies fresh.
 * localAmp off skips the MAX98357A in the column (reboot after changing).
 *
 * Engine sound (engine = v8, the default; i4, i6, flat6, or off for the pull/close WAVs): pulling the tap starts
 * a car engine made live in the speaker task (engine_synth.h). Its revs follow the lever like a throttle, with a
 * flywheel's lag, a rev limiter, and crackles when let go at high revs. Other sounds are mixed on top while it
 * runs. When the tap closes the engine cuts out and the close sound plays at once, without waiting for closeDelay.
 * The lights rev along (engineLight): the whole tower flashes with the engine, green to yellow to red with the lever.
 * The Pi gets the lever as {"lever":N,"e":"v8"} and has its own, older version (firmware/pi-speaker/engine.py).
 */

// Defined by the beer level usermod, if it is built in: beer left in ml, NAN while unknown.
extern "C" float beerLevelMl() __attribute__((weak));
// Also from there: the scale has stood still on one reading since the lever closed, so the level can be trusted.
extern "C" bool beerLevelSettled() __attribute__((weak));
// Defined by the glass pads usermod, if it is built in: books each pour to the person whose pad
// (RFID) is on that glass plate. padPourCounted returns their name, or nullptr without a pad.
extern "C" void padPourStarted(uint8_t pos) __attribute__((weak));
extern "C" const char* padPourCounted(float ml, uint32_t t, uint32_t night) __attribute__((weak));
extern "C" void padPourAdjust(float deltaMl) __attribute__((weak));
extern "C" void padStatsReset() __attribute__((weak));
// Defined by the drink_games usermod, if it is built in: told about each counted pour.
extern "C" void gamePourCounted(uint8_t pos, float ml, const char* who) __attribute__((weak));

// Sends the sounds to a Raspberry Pi on the Wi-Fi as well (firmware/pi-speaker). Messages are queued from
// any task and sent from the usermod's loop(), so the web server's task never touches the UDP socket.
namespace RemoteSound {

  const uint8_t SLOTS = 6;
  bool on = true;                     // piSound && sound
  String host = "";                   // empty = find the Pi by itself
  uint16_t port = 21330;
  WiFiUDP udp;
  bool started = false;
  IPAddress hostIp;                   // piHost resolved
  bool hostOk = false;
  unsigned long resolvedAt = 0;
  IPAddress piIp;                     // the Pi that last answered
  char piName[24] = "";
  unsigned long piHeard = 0;          // millis() of its last answer, 0 = never
  char slot[SLOTS][64];
  uint8_t head = 0, count = 0;
  portMUX_TYPE lock = portMUX_INITIALIZER_UNLOCKED;
  uint8_t lastScale = 100;
  unsigned long lastScaleSent = 0, lastHello = 0;

  bool piFresh() { return piHeard && millis() - piHeard < 180000UL; }

  void queue(const char* msg) {
    if (!on) return;
    portENTER_CRITICAL(&lock);
    if (count == SLOTS) { head = (head + 1) % SLOTS; count--; }   // full: drop the oldest
    strlcpy(slot[(head + count) % SLOTS], msg, sizeof(slot[0]));
    count++;
    portEXIT_CRITICAL(&lock);
  }

  // A sound for the Pi: "/x.wav", or a tone "#t880,150" / "#d1320,700" (same specs as the speaker task).
  void play(const char* item, uint8_t volume, uint8_t scale) {
    char msg[64];
    snprintf(msg, sizeof(msg), "{\"play\":\"%s\",\"vol\":%u,\"scale\":%u}", item, volume, scale);
    lastScale = scale;
    queue(msg);
  }

  // While pouring: the Pi turns the sound up and down with the lever.
  void followScale(uint8_t scale) {
    if (!on || abs(int(scale) - int(lastScale)) < 3 || millis() - lastScaleSent < 60) return;
    char msg[24];
    snprintf(msg, sizeof(msg), "{\"scale\":%u}", scale);
    lastScale = scale;
    lastScaleSent = millis();
    queue(msg);
  }

  // The lever itself (0..100 %, 0 = closed), for the Pi's engine sound (firmware/pi-speaker/engine.py):
  // sent while the tap is open, up to 25 times a second, and a 0 once when it closes.
  uint8_t lastLever = 0;
  unsigned long lastLeverSent = 0;
  void followLever(uint8_t lever, const char* engine) {
    if (!on || lever == lastLever) return;
    if (lever && (abs(int(lever) - int(lastLever)) < 2 || millis() - lastLeverSent < 40)) return;
    char msg[48];
    snprintf(msg, sizeof(msg), "{\"lever\":%u,\"e\":\"%.8s\"}", lever, engine);
    lastLever = lever;
    lastLeverSent = millis();
    queue(msg);
  }

  IPAddress target() {
    if (host.length() && hostOk) return hostIp;
    if (!host.length() && piFresh()) return piIp;
    IPAddress me = WiFi.localIP(), mask = WiFi.subnetMask(), b;
    for (uint8_t i = 0; i < 4; i++) b[i] = me[i] | ~mask[i];
    return b;                                                  // whole network
  }

  void sendNow(const char* msg, size_t len) {
    if (!udp.beginPacket(target(), port)) return;
    udp.write((const uint8_t*)msg, len);
    udp.endPacket();
  }

  // Tells the Pi which WAVs the tower has, so it can fetch new or changed ones before they're played.
  void hello() {
    static char msg[1024];
    int n = snprintf(msg, sizeof(msg), "{\"hello\":\"%s\",\"wavs\":{", serverDescription);
    bool first = true;
    File root = WLED_FS.open("/", "r");
    File f = root ? root.openNextFile() : File();
    while (f && n < int(sizeof(msg)) - 48) {
      String name = f.name();
      if (!name.startsWith("/")) name = "/" + name;
      if (name.endsWith(".wav") && name.length() < 24) {
        n += snprintf(msg + n, sizeof(msg) - n, "%s\"%s\":%u", first ? "" : ",", name.c_str(), unsigned(f.size()));
        first = false;
      }
      f = root.openNextFile();
    }
    root.close();
    n += snprintf(msg + n, sizeof(msg) - n, "}}");
    sendNow(msg, min<int>(n, sizeof(msg) - 1));
  }

  // From the usermod's loop(): resolve piHost, send what's queued, read the Pi's answers, say hello.
  void service() {
    if (!on || !WLED_CONNECTED) { portENTER_CRITICAL(&lock); count = 0; portEXIT_CRITICAL(&lock); return; }
    if (!started) started = udp.begin(port);
    if (!started) return;
    if (host.length() && (!resolvedAt || millis() - resolvedAt > (hostOk ? 600000UL : 60000UL))) {
      resolvedAt = millis();
      IPAddress ip;
      String h = host;
      if (ip.fromString(h)) hostOk = true;
      else {
        if (h.endsWith(".local")) {
          h.remove(h.length() - 6);
          ip = MDNS.queryHost(h.c_str(), 300);
          hostOk = uint32_t(ip) != 0;
        } else hostOk = WiFi.hostByName(h.c_str(), ip) == 1 && uint32_t(ip) != 0;
      }
      if (hostOk) hostIp = ip;
    }
    for (;;) {
      char msg[64];
      portENTER_CRITICAL(&lock);
      bool any = count > 0;
      if (any) { memcpy(msg, slot[head], sizeof(msg)); head = (head + 1) % SLOTS; count--; }
      portEXIT_CRITICAL(&lock);
      if (!any) break;
      sendNow(msg, strlen(msg));
    }
    int len;
    while ((len = udp.parsePacket()) > 0) {   // the Pi answers {"pi":"name"}
      char in[96];
      int got = udp.read((uint8_t*)in, min<int>(len, sizeof(in) - 1));
      if (got <= 0) continue;
      in[got] = 0;
      StaticJsonDocument<128> doc;
      if (deserializeJson(doc, in) || !doc["pi"].is<const char*>()) continue;
      strlcpy(piName, doc["pi"], sizeof(piName));
      piIp = udp.remoteIP();
      piHeard = millis();
    }
    if (!lastHello || millis() - lastHello >= 60000UL) { lastHello = millis(); hello(); }
  }

  void restart() {
    if (started) udp.stop();
    started = false;
    hostOk = false;
    resolvedAt = 0;
    lastHello = 0;
  }
}

namespace TapSound {

  const uint8_t MAX_FILES = 20;
  QueueHandle_t queue = nullptr;
  volatile uint8_t volume = 70;       // percent
  volatile uint8_t scale = 100;       // percent of volume, follows the tap while pouring
  volatile bool playing = false;
  volatile bool testing = false;      // test from the stats page: ignore the tap's volume follow
#if ESP_IDF_VERSION_MAJOR >= 5
  i2s_chan_handle_t tx = nullptr;
#endif
  // Engine sound
  volatile float lever = 0.0f;        // 0..1 while the tap is open, else 0
  volatile uint8_t enginePreset = 1;  // EngineSynth::PRESETS index + 1, 0 = off
  volatile uint8_t engineGain = 100;  // percent
  // For the lights, as heard right now: revs and flash, 0..255 each. engineLit = the engine is running.
  volatile bool engineLit = false;
  volatile uint8_t engineRevs = 0, engineFlash = 0;

  bool begin(int8_t bclk, int8_t lrc, int8_t dout) {
#if ESP_IDF_VERSION_MAJOR >= 5
    // AUTO: the AudioReactive mic takes the other I2S port, whichever starts first
    i2s_chan_config_t chan_cfg = I2S_CHANNEL_DEFAULT_CONFIG(I2S_NUM_AUTO, I2S_ROLE_MASTER);
    chan_cfg.dma_desc_num = 8;
    chan_cfg.dma_frame_num = 256;
    chan_cfg.auto_clear = true;       // silence, not a buzz, when a sound ends
    if (i2s_new_channel(&chan_cfg, &tx, nullptr) != ESP_OK) return false;
    i2s_std_config_t std_cfg = {
      .clk_cfg  = I2S_STD_CLK_DEFAULT_CONFIG(22050),
      .slot_cfg = I2S_STD_PHILIPS_SLOT_DEFAULT_CONFIG(I2S_DATA_BIT_WIDTH_16BIT, I2S_SLOT_MODE_STEREO),
      .gpio_cfg = {
        .mclk = I2S_GPIO_UNUSED,
        .bclk = (gpio_num_t)bclk,
        .ws   = (gpio_num_t)lrc,
        .dout = (gpio_num_t)dout,
        .din  = I2S_GPIO_UNUSED,
        .invert_flags = { .mclk_inv = false, .bclk_inv = false, .ws_inv = false },
      },
    };
    if (i2s_channel_init_std_mode(tx, &std_cfg) != ESP_OK || i2s_channel_enable(tx) != ESP_OK) {
      i2s_del_channel(tx);
      tx = nullptr;
      return false;
    }
    return true;
#else
    i2s_config_t cfg = {};
    cfg.mode = (i2s_mode_t)(I2S_MODE_MASTER | I2S_MODE_TX);
    cfg.sample_rate = 22050;
    cfg.bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT;
    cfg.channel_format = I2S_CHANNEL_FMT_RIGHT_LEFT;
    cfg.communication_format = I2S_COMM_FORMAT_STAND_I2S;
    cfg.dma_buf_count = 8;
    cfg.dma_buf_len = 256;
    cfg.tx_desc_auto_clear = true;
    if (i2s_driver_install(I2S_NUM_0, &cfg, 0, nullptr) != ESP_OK) return false;
    i2s_pin_config_t pins = {};
    pins.mck_io_num = I2S_PIN_NO_CHANGE;
    pins.bck_io_num = bclk;
    pins.ws_io_num = lrc;
    pins.data_out_num = dout;
    pins.data_in_num = I2S_PIN_NO_CHANGE;
    if (i2s_set_pin(I2S_NUM_0, &pins) != ESP_OK) { i2s_driver_uninstall(I2S_NUM_0); return false; }
    return true;
#endif
  }

  void setRate(uint32_t rate) {
#if ESP_IDF_VERSION_MAJOR >= 5
    i2s_std_clk_config_t clk = I2S_STD_CLK_DEFAULT_CONFIG(rate);
    i2s_channel_disable(tx);
    i2s_channel_reconfig_std_clock(tx, &clk);
    i2s_channel_enable(tx);
#else
    i2s_set_clk(I2S_NUM_0, rate, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_STEREO);
#endif
  }

  void write(const void* data, size_t bytes) {
    size_t written = 0;
#if ESP_IDF_VERSION_MAJOR >= 5
    i2s_channel_write(tx, data, bytes, &written, portMAX_DELAY);
#else
    i2s_write(I2S_NUM_0, data, bytes, &written, portMAX_DELAY);
#endif
  }

  uint32_t le32(const uint8_t* p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
  uint16_t le16(const uint8_t* p) { return p[0] | p[1] << 8; }

  // Reads a WAV header and leaves the file at the start of the samples. False if it can't be played.
  bool openWav(File& f, uint32_t& rate, uint16_t& channels, uint16_t& bits, uint32_t& left) {
    uint8_t hdr[16];
    channels = bits = 0;
    rate = left = 0;
    if (f.read(hdr, 12) != 12 || memcmp(hdr, "RIFF", 4) || memcmp(hdr + 8, "WAVE", 4)) return false;
    while (f.read(hdr, 8) == 8) {     // walk the chunks to "fmt " and "data"
      uint32_t len = le32(hdr + 4);
      if (!memcmp(hdr, "fmt ", 4) && len >= 16) {
        if (f.read(hdr, 16) != 16 || le16(hdr) != 1) break;   // 1 = plain PCM
        channels = le16(hdr + 2);
        rate = le32(hdr + 4);
        bits = le16(hdr + 14);
        f.seek(len - 16 + (len & 1), SeekCur);
      } else if (!memcmp(hdr, "data", 4)) {
        left = len;
        break;
      } else {
        f.seek(len + (len & 1), SeekCur);
      }
    }
    return left && rate >= 8000 && rate <= 48000 && channels >= 1 && channels <= 2 && (bits == 8 || bits == 16);
  }

  // Streams one WAV file to the amplifier. Stops early if another sound is queued.
  void play(const char* path) {
    File f = WLED_FS.open(path, "r");
    if (!f) return;
    uint16_t channels, bits;
    uint32_t rate, left;
    if (!openWav(f, rate, channels, bits, left)) { f.close(); return; }

    static int16_t in[256 * 2];
    static int16_t out[256 * 2];        // stereo frames, same sample on both sides
    const unsigned frameBytes = channels * bits / 8;
    setRate(rate);
    playing = true;
    int32_t gain = -1;
    while (left && !uxQueueMessagesWaiting(queue)) {
      size_t got = f.read((uint8_t*)in, min<uint32_t>(left, 256 * frameBytes));
      if (!got) break;
      left -= got;
      int32_t v = volume * (testing ? 100 : scale);                     // 0 .. 10000
      int32_t target = v / 100 * (v / 100) * 4096 / 10000;   // squared, so the slider feels even; 4096 = full
      if (gain < 0) gain = target;
      unsigned n = got / frameBytes;
      const uint8_t* b = (const uint8_t*)in;
      for (unsigned i = 0; i < n; i++) {
        int32_t s;
        if (bits == 16) s = channels == 2 ? (in[2 * i] + in[2 * i + 1]) / 2 : in[i];
        else s = ((channels == 2 ? (b[2 * i] + b[2 * i + 1]) / 2 : b[i]) - 128) << 8;
        int32_t g = gain + (target - gain) * int32_t(i) / int32_t(n);   // ramp, so volume changes don't click
        out[2 * i] = out[2 * i + 1] = (s * g) >> 12;
      }
      gain = target;
      write(out, n * 4);
    }
    f.close();
    playing = false;
    testing = false;
  }

  // A generated tone, for sounds that need no file: "#t880,150" plain beep, "#d1320,700" bell (dies away).
  void tone(const char* spec) {
    char kind = spec[1];
    int hz = 0, ms = 0;
    if (sscanf(spec + 2, "%d,%d", &hz, &ms) != 2 || hz < 50 || hz > 8000 || ms < 10 || ms > 3000) return;
    const uint32_t rate = 22050;
    static int16_t out[256 * 2];
    setRate(rate);
    playing = true;
    uint32_t total = rate * ms / 1000, fade = rate / 200;      // 5 ms fades, so it doesn't click
    float phase = 0.0f, step = 2.0f * PI * hz / rate;
    for (uint32_t done = 0; done < total && !uxQueueMessagesWaiting(queue);) {
      int32_t v = volume * (testing ? 100 : scale);
      float gain = float(v / 100 * (v / 100)) / 10000.0f * 0.5f;
      unsigned n = min<uint32_t>(256, total - done);
      for (unsigned i = 0; i < n; i++, done++) {
        float env = kind == 'd' ? expf(-5.0f * done / total) : 1.0f;
        if (done < fade) env *= float(done) / fade;
        if (total - done < fade) env *= float(total - done) / fade;
        float s = sinf(phase) + (kind == 'd' ? 0.3f * sinf(2.76f * phase) : 0.0f);   // bell overtone
        phase += step;
        if (phase > 2.0f * PI) phase -= 2.0f * PI;
        out[2 * i] = out[2 * i + 1] = int16_t(s * env * gain * 32000.0f);
      }
      write(out, n * 4);
    }
    playing = false;
    testing = false;
  }

  // A WAV or tone mixed on top of the engine, resampled to the engine's rate.
  struct Overlay {
    File f;
    bool active = false, isTone = false;
    char kind = 't';
    uint16_t channels = 1, bits = 16;
    uint32_t left = 0, done = 0, total = 0, fade = 1;
    float step = 1.0f, frac = 0.0f, cur = 0.0f, nxt = 0.0f, phase = 0.0f, phStep = 0.0f;
    int16_t buf[256];
    uint16_t have = 0, at = 0;

    void close() { if (f) f.close(); active = false; }

    bool open(const char* item, float outRate) {
      close();
      if (item[0] == '#') {
        int hz = 0, ms = 0;
        if (sscanf(item + 2, "%d,%d", &hz, &ms) != 2 || hz < 50 || hz > 8000 || ms < 10 || ms > 3000) return false;
        isTone = true; kind = item[1];
        total = uint32_t(outRate * ms / 1000); fade = uint32_t(outRate / 200); done = 0;
        phase = 0; phStep = 2.0f * PI * hz / outRate;
        return active = true;
      }
      isTone = false;
      f = WLED_FS.open(item, "r");
      if (!f) return false;
      uint32_t rate;
      if (!openWav(f, rate, channels, bits, left)) { f.close(); return false; }
      step = rate / outRate; frac = 0; have = at = 0; cur = nxt = 0;
      return active = true;
    }

    bool frame(float& s) {
      if (at >= have) {
        static uint8_t raw[1024];
        unsigned fb = channels * bits / 8;
        size_t got = left ? f.read(raw, min<uint32_t>(left, 256 * fb)) : 0;
        if (!got) return false;
        left -= got;
        have = got / fb; at = 0;
        const int16_t* w = (const int16_t*)raw;
        for (unsigned i = 0; i < have; i++)
          buf[i] = bits == 16 ? (channels == 2 ? (w[2 * i] + w[2 * i + 1]) / 2 : w[i])
                              : ((channels == 2 ? (raw[2 * i] + raw[2 * i + 1]) / 2 : raw[i]) - 128) << 8;
        if (!have) return false;
      }
      s = buf[at++] / 32768.0f;
      return true;
    }

    float next() {
      if (!active) return 0.0f;
      if (isTone) {
        if (done >= total) { active = false; return 0.0f; }
        float env = kind == 'd' ? expf(-5.0f * done / total) : 1.0f;
        if (done < fade) env *= float(done) / fade;
        if (total - done < fade) env *= float(total - done) / fade;
        float s = sinf(phase) + (kind == 'd' ? 0.3f * sinf(2.76f * phase) : 0.0f);
        phase += phStep;
        if (phase > 2.0f * PI) phase -= 2.0f * PI;
        done++;
        return s * env * 0.5f;
      }
      frac += step;
      while (frac >= 1.0f) {
        frac -= 1.0f;
        cur = nxt;
        if (!frame(nxt)) { close(); return cur; }
      }
      return cur + (nxt - cur) * frac;
    }
  };

  // The engine: runs while the tap is open. Sounds queued meanwhile are mixed on top. When the tap closes it
  // cuts out at once and leaves the queue alone, so the close sound plays straight after it.
  void engine() {
    static EngineSynth::Engine eng;
    static Overlay ov;
    static float buf[256];
    static int16_t out[256 * 2];
    const float R = 22050.0f;
    eng.setup(enginePreset, R);
    eng.start();
    setRate(22050);
    playing = true;
    char item[24];
    // The amplifier's buffer (8 x 256 samples) plays about 0.08 s after it's filled, so the lights wait as long
    const uint8_t LAG = 7;
    uint8_t revs[LAG] = {}, flash[LAG] = {}, at = 0;
    for (;;) {
      float lv = lever;
      bool on = lv > 0.0f && enginePreset;
      if (on) {
        eng.lever = lv;
        eng.start();
        if (xQueueReceive(queue, item, 0) == pdTRUE && strcmp(item, "#e")) ov.open(item, R);
      } else eng.stop();
      eng.block(buf, 256);
      float v = volume / 100.0f, g = v * v * engineGain / 100.0f;
      float ovv = volume * (testing ? 100 : scale) / 10000.0f, og = ovv * ovv;
      for (unsigned i = 0; i < 256; i++) {
        float s = buf[i] * g + (ov.active ? ov.next() * og : 0.0f);
        s = s > 1.0f ? 1.0f : (s < -1.0f ? -1.0f : s);
        out[2 * i] = out[2 * i + 1] = int16_t(s * 32767.0f);
      }
      write(out, sizeof(out));
      engineRevs = revs[at];
      engineFlash = flash[at];
      engineLit = on;
      revs[at] = eng.revs() * 255.0f;
      flash[at] = eng.flash() * 255.0f;
      at = (at + 1) % LAG;
      if (!ov.active) testing = false;
      if (eng.silent() && (!ov.active || uxQueueMessagesWaiting(queue))) break;
    }
    ov.close();
    engineLit = false;
    playing = false;
    testing = false;
  }

  void task(void*) {
    char path[24];
    for (;;) {
      if (xQueueReceive(queue, path, portMAX_DELAY) != pdTRUE) continue;
      if (!strcmp(path, "#e")) { if (enginePreset) engine(); }
      else if (path[0] == '#') tone(path);
      else play(path);
      testing = false;
    }
  }

  // Tap opened with the engine sound on: start it on the column speaker (it follows `lever` by itself).
  void engineStart() {
    if (queue && enginePreset) {
      char e[24] = "#e";
      xQueueOverwrite(queue, e);
    }
  }

  // Number of files /<base>1.wav, /<base>2.wav ... in a row.
  uint8_t count(const char* base) {
    char path[24];
    uint8_t n = 0;
    while (n < MAX_FILES) {
      snprintf(path, sizeof(path), "/%s%u.wav", base, n + 1);
      if (!WLED_FS.exists(path)) break;
      n++;
    }
    return n;
  }

  // Plays a file or tone spec on the column speaker and on the Pi. Interrupts a sound that is playing.
  bool out(const char* item) {
    if (!queue && !RemoteSound::on) return false;
    uint8_t sc = testing ? 100 : scale;
    if (queue) xQueueOverwrite(queue, item);
    else testing = false;             // no speaker task to clear it
    RemoteSound::play(item, volume, sc);
    return true;
  }

  // Queues a random one of the files, never the same one twice in a row. Interrupts a sound that is playing.
  void playRandom(const char* base, uint8_t& last) {
    uint8_t n = count(base);
    if (!n) return;
    uint8_t pick = random(1, n + 1);
    if (n > 1 && pick == last) pick = pick % n + 1;
    last = pick;
    char path[24];
    snprintf(path, sizeof(path), "/%s%u.wav", base, pick);
    out(path);
  }
}

// True while the tap is open or a pour is still being weighed, so the scale can ignore the lever's push.
volatile bool tapBusy = false;
extern "C" bool tapPouring() { return tapBusy; }
// The lever itself, for the scale: only while it's open does the hand on it push the tower down.
volatile bool leverIsOpen = false;
extern "C" bool tapLeverOpen() { return leverIsOpen; }
// The column speaker is playing: the microphone next to it hears little else, so tower_status looks away meanwhile.
extern "C" bool tapSoundPlaying() { return TapSound::playing; }

// Lets other usermods (drink_games) play a WAV file on the speaker. Interrupts a sound that is playing.
extern "C" bool tapPlaySound(const char* path) {
  if (!path || strlen(path) > 23 || !WLED_FS.exists(path)) return false;
  char p[24];
  strlcpy(p, path, sizeof(p));
  return TapSound::out(p);
}

// A generated tone (no file needed): bell = dies away like a ding, else a plain beep.
extern "C" bool tapPlayTone(uint16_t hz, uint16_t ms, bool bell) {
  char p[24];
  snprintf(p, sizeof(p), "#%c%u,%u", bell ? 'd' : 't', hz, ms);
  return TapSound::out(p);
}

namespace PourStats {

  const uint8_t POSITIONS = 4;        // 0 = between positions / unknown, 1..3 = glass positions
  const uint8_t NIGHTS = 60;
  const uint8_t RECENT = 30;
  const char* FILE_NAME = "/pours.json";

  struct Night { uint32_t date; uint16_t pours[POSITIONS]; float ml[POSITIONS]; };
  struct Pour { uint32_t t; uint8_t pos; float ml; float secs; bool weighed; char who[17]; };   // who: pad owner, "" = none

  uint32_t totalPours[POSITIONS] = {};
  float totalMl[POSITIONS] = {};
  Night nights[NIGHTS] = {};          // newest first
  uint8_t nightCount = 0;
  Pour recent[RECENT] = {};           // newest first
  uint8_t recentCount = 0;

  bool timeKnown() { return localTime > 1700000000UL; }

  // yyyymmdd of the night a moment belongs to, 0 if the clock isn't set.
  uint32_t nightOf(unsigned long t, uint8_t startHour) {
    if (t < 1700000000UL) return 0;
    t -= startHour * 3600UL;
    return year(t) * 10000UL + month(t) * 100UL + day(t);
  }

  Night& night(uint32_t date) {
    if (nightCount && nights[0].date == date) return nights[0];
    memmove(&nights[1], &nights[0], sizeof(Night) * (NIGHTS - 1));
    nights[0] = {};
    nights[0].date = date;
    nightCount = min<uint8_t>(nightCount + 1, NIGHTS);
    return nights[0];
  }

  void add(const Pour& p, uint8_t startHour) {
    uint8_t pos = p.pos < POSITIONS ? p.pos : 0;
    totalPours[pos]++;
    totalMl[pos] += p.ml;
    Night& n = night(nightOf(p.t, startHour));
    n.pours[pos]++;
    n.ml[pos] += p.ml;
    memmove(&recent[1], &recent[0], sizeof(Pour) * (RECENT - 1));
    recent[0] = p;
    recentCount = min<uint8_t>(recentCount + 1, RECENT);
  }

  void clear() {
    memset(totalPours, 0, sizeof(totalPours));
    memset(totalMl, 0, sizeof(totalMl));
    nightCount = recentCount = 0;
  }

  void dateString(uint32_t d, char* out) {
    if (d) snprintf(out, 11, "%04u-%02u-%02u", unsigned(d / 10000), unsigned(d / 100 % 100), unsigned(d % 100));
    else strcpy(out, "unknown");
  }

  // The stats as JSON, used for both the file and /api/pours.
  void toJson(JsonObject root) {
    JsonObject total = root.createNestedObject("total");
    JsonArray tp = total.createNestedArray("pours");
    JsonArray tm = total.createNestedArray("ml");
    for (uint8_t i = 0; i < POSITIONS; i++) { tp.add(totalPours[i]); tm.add(roundf(totalMl[i])); }
    JsonArray ns = root.createNestedArray("nights");
    char date[11];
    for (uint8_t n = 0; n < nightCount; n++) {
      JsonObject o = ns.createNestedObject();
      dateString(nights[n].date, date);
      o["night"] = date;
      JsonArray np = o.createNestedArray("pours");
      JsonArray nm = o.createNestedArray("ml");
      for (uint8_t i = 0; i < POSITIONS; i++) { np.add(nights[n].pours[i]); nm.add(roundf(nights[n].ml[i])); }
    }
    JsonArray rs = root.createNestedArray("recent");
    for (uint8_t n = 0; n < recentCount; n++) {
      JsonObject o = rs.createNestedObject();
      o["t"] = recent[n].t;
      o["pos"] = recent[n].pos;
      o["ml"] = roundf(recent[n].ml);
      o["s"] = roundf(recent[n].secs * 10.0f) / 10.0f;
      o["w"] = recent[n].weighed;
      if (recent[n].who[0]) o["who"] = recent[n].who;
    }
  }

  void fromJson(JsonObject root) {
    clear();
    JsonObject total = root["total"];
    for (uint8_t i = 0; i < POSITIONS; i++) {
      totalPours[i] = total["pours"][i] | 0;
      totalMl[i] = total["ml"][i] | 0.0f;
    }
    for (JsonObject o : root["nights"].as<JsonArray>()) {
      if (nightCount >= NIGHTS) break;
      Night& n = nights[nightCount++];
      const char* d = o["night"] | "";
      unsigned y = 0, m = 0, dd = 0;
      n.date = sscanf(d, "%u-%u-%u", &y, &m, &dd) == 3 ? y * 10000UL + m * 100UL + dd : 0;
      for (uint8_t i = 0; i < POSITIONS; i++) { n.pours[i] = o["pours"][i] | 0; n.ml[i] = o["ml"][i] | 0.0f; }
    }
    for (JsonObject o : root["recent"].as<JsonArray>()) {
      if (recentCount >= RECENT) break;
      Pour& p = recent[recentCount++] = { uint32_t(o["t"] | 0UL), uint8_t(o["pos"] | 0), float(o["ml"] | 0.0f),
                                          float(o["s"] | 0.0f), bool(o["w"] | false), "" };
      strlcpy(p.who, o["who"] | "", sizeof(p.who));
    }
  }

  void save() {
    DynamicJsonDocument doc(24576);   // 60 nights and 30 pours take about 15 kB
    toJson(doc.to<JsonObject>());
    File f = WLED_FS.open(FILE_NAME, "w");
    if (!f) return;
    serializeJson(doc, f);
    f.close();
  }

  void load() {
    File f = WLED_FS.open(FILE_NAME, "r");
    if (!f) return;
    DynamicJsonDocument doc(24576);   // 60 nights and 30 pours take about 15 kB
    if (!deserializeJson(doc, f)) fromJson(doc.as<JsonObject>());
    f.close();
  }
}

class TapPourUsermod : public Usermod {

  private:
    bool enabled = true;
    bool initDone = false;
    int8_t pin = 3;                   // ADC1 pin (ADC1_CH2 on the ESP32-S3)
    int restRaw = -1;                 // closed reading, -1 = measure at boot
    int fullRaw = 1000;               // fully open reading (set from the Info page)
    uint8_t openPercent = 10;         // opening that counts as pouring
    // False-trigger filter (2026-12-17): spikes, slow drift and a bumped lever shouldn't start a pour.
    uint8_t smoothing = 15;           // % of each new (median-of-5) reading taken into the average; lower = calmer.
                                      // A real pull or release is followed faster than this, see readLevel()
    uint8_t hysteresis = 5;           // % points below openPercent before it counts as closed again
    uint16_t openMs = 200;            // ms the tap must stay open before a pour starts
    bool trackRest = true;            // with restRaw -1: let the closed reading follow slow drift while closed
    uint16_t closeDelay = 1500;       // ms closed before going back to idle
    uint8_t pourPreset = 2;
    uint8_t idlePreset = 0;
    uint8_t briMin = 60, briMax = 255;
    uint8_t fxMin = 60, fxMax = 255;
    float curve = 1.0f;               // >1 keeps it calm until the tap is well open
    // Lever map (2026-12-21): raw readings at closed, 1/4, 1/2, 3/4 and fully open, set from the stats page.
    // A hall sensor's reading isn't linear in the lever angle (the field grows fast as the magnet comes close), so
    // with fullRaw alone the tap could read 100 % at 20 % open. With the map, opening is linear in the lever travel.
    String leverMap = "";             // "r0,r25,r50,r75,r100", empty = straight line restRaw..fullRaw
    int lm[5] = {};
    uint8_t lmLast = 4;               // last point the sensor can still tell from the one before; counts as fully open
    bool lmOk = false;

    bool sound = true;
    int8_t bclkPin = 5, lrcPin = 6, doutPin = 7;  // MAX98357A BCLK, LRC, DIN
    uint8_t volume = 70;              // percent
    uint16_t soundGap = 3000;         // ms: no new pull sound sooner than this after the last one
    bool volFollow = true;            // pull sound gets louder the further the tap is open
    uint8_t volMin = 30;              // percent of volume with the tap barely open
    bool closeSound = true;
    String engine = "v8";             // engine sound on the tap: v8, i4, i6, flat6, off = pull/close WAVs
    bool engineOpen = false;          // tap state the engine sound last acted on
    uint8_t engineGain = 100;         // % engine loudness next to the other sounds
    bool engineLight = true;          // all lights rev along: green to yellow to red with the lever
    uint8_t engineFlash = 80;         // % the light drops between flashes, 0 = steady light
    String startSound = "/startup.wav"; // played once when the tower is switched on; empty = none
    bool welcome = true;              // light show when switched on, over the normal effect
    uint16_t welcomeMs = 5000;
    unsigned long welcomeStart = 0;   // set on the first frame drawn after boot
    bool welcomeDone = false;
    bool soundReady = false;
    bool localAmp = true;             // MAX98357A in the column; off = Wi-Fi speaker only
    bool piSound = true;              // also play on a Raspberry Pi (RemoteSound)
    bool remoteStartDone = false;     // startup sound sent to the Pi once Wi-Fi is up
    uint8_t lastPull = 0, lastClose = 0;
    unsigned long lastSound = 0;

    bool stats = true;
    int8_t posPins[3] = { 1, 2, 8 };  // A3144 hall switches under positions 1, 2, 3 (active low)
    String posNames = "1,2,3";        // shown on the stats page, comma separated
    float flowRate = 30.0f;           // ml per second with the tap fully open
    uint16_t minPourMl = 15;          // shorter pours (a bumped lever) aren't counted
    uint8_t nightStart = 12;          // hour a new night starts
    uint16_t weighDelay = 4000;       // ms after a pour before the weight drop is read
    uint8_t position = 0;             // 0 = between positions
    uint8_t posSeen = 0, posStable = 0;
    uint8_t pourPos = 0;
    float pourMl = 0.0f;              // timer estimate of the pour so far
    float levelBefore = NAN;          // beer level when the lever started to move, openMs before the pour is certain
    float levelAtStart = NAN;
    unsigned long pourStart = 0, pourEnd = 0;
    bool pourPending = false;         // pour ended, waiting for the weight to settle
    bool posPinsOk = false, routesDone = false;
    volatile uint8_t postAction = 0;  // from POST /api/pours: 1 reset, 2 calibrate with postMl, 3 lever map postMap
    float postMl = 0.0f;
    int postMap[5] = {};              // all 0 = clear the map
    uint8_t switchNow = 0, switchSeen = 0;   // position switches on now / at some time since boot, bit 0 = position 1

    float filtered = -1.0f;
    float opening = 0.0f;             // 0 closed .. 1 fully open, before the curve
    int8_t lastSide = 0;              // the last reading was well above (1) or below (-1) the average, else 0
    int bootRest = -1;
    float bootSum = 0.0f;
    float restTracked = -1.0f;        // drift-following closed reading (trackRest)
    bool tapOpen = false;             // filtered open state, with hysteresis and openMs
    unsigned long aboveSince = 0;     // when the level first went over openPercent
    uint8_t bootSamples = 0;
    float level = 0.0f;               // 0 closed .. 1 fully open
    bool pouring = false;
    uint8_t presetBefore = 0;
    unsigned long lastRead = 0;
    unsigned long closedSince = 0;

    static const char _name[];

    // How many quarters of the lever's swing the readings can tell apart, 0 = the map can't be used. The magnet can be
    // out of the sensor's range for the last part of the swing: the reading then stands still, and the last point where
    // it still moved counts as fully open. Readings that turn back are a mistake.
    static uint8_t mapReach(const int* m) {
      int s = m[1] > m[0] ? 1 : -1;
      uint8_t last = 0;
      while (last < 4 && (m[last + 1] - m[last]) * s >= 8) last++;                      // 8 raw = noise
      for (uint8_t i = last + 1; i < 5; i++) if ((m[i] - m[last]) * s < -15) return 0;
      return last;
    }

    // "r0,r25,r50,r75,r100" -> five readings
    bool parseMap(const String& m, int* out) {
      int from = 0;
      for (uint8_t i = 0; i < 5; i++) {
        int c = m.indexOf(',', from);
        if (i < 4 && c < 0) return false;
        String n = m.substring(from, i < 4 ? c : m.length());
        n.trim();
        if (!n.length()) return false;
        out[i] = n.toInt();
        from = c + 1;
      }
      if (!mapReach(out)) return false;
      return true;
    }

    float closedNow() { return restRaw >= 0 ? restRaw : (restTracked >= 0 ? restTracked : bootRest); }
    int closedRaw() { return int(lroundf(closedNow())); }

    // The map was made with the tap closed at lm[0]. The closed reading drifts a little since (restRaw -1), and the
    // map moves along with it. A big difference is no drift: the tap was open at boot, so the map is right as it is.
    float mapShift() {
      if (restRaw >= 0 || closedNow() < 0) return 0.0f;
      float d = closedNow() - lm[0];
      return fabsf(d) <= max(10.0f, 0.25f * abs(lm[1] - lm[0])) ? d : 0.0f;
    }

    // Median of 5 quick reads: a single spike from the slip ring or Wi-Fi noise never gets through.
    int readRawMedian() {
      int v[5];
      for (uint8_t i = 0; i < 5; i++) {
        int x = analogRead(pin), j = i;
        while (j > 0 && v[j - 1] > x) { v[j] = v[j - 1]; j--; }
        v[j] = x;
      }
      return v[2];
    }

    float readLevel() {
      int raw = readRawMedian();
      // Smoothed when it only jitters. Two readings in a row well off to the same side are the lever really moving:
      // catch up quickly then, so the sound and light don't trail the hand. One stray reading isn't followed.
      float diff = raw - (filtered < 0 ? raw : filtered);
      float span = lmOk ? abs(lm[lmLast] - lm[0]) : fabsf(fullRaw - closedNow());
      int8_t side = fabsf(diff) < max(15.0f, 0.04f * span) ? 0 : (diff > 0 ? 1 : -1);
      float k = constrain(smoothing, 1, 100) / 100.0f;
      if (side && side == lastSide) k = max(k, 0.6f);
      lastSide = side;
      filtered = filtered < 0 ? raw : filtered + k * (raw - filtered);
      float rest = closedNow();
      float x;
      if (lmOk) {
        float f = filtered - mapShift();
        float s = lm[1] > lm[0] ? 1.0f : -1.0f;
        x = (f - lm[0]) * s <= 0 ? 0.0f : 1.0f;
        for (uint8_t i = 0; i < lmLast; i++) {
          float a = lm[i] * s, b = lm[i + 1] * s, v = f * s;
          if (v >= a && v <= b) { x = (i + (v - a) / (b - a)) / lmLast; break; }
        }
      } else {
        if (rest < 0 || fullRaw == rest) return 0.0f;
        x = (filtered - rest) / float(fullRaw - rest);
      }
      x = constrain(x, 0.0f, 1.0f);
      opening = x;
      return powf(x, curve);
    }

    static float levelNow() { return beerLevelMl ? beerLevelMl() : NAN; }
    static bool weightReady() { return !beerLevelSettled || beerLevelSettled(); }

    // Which hall switch sees the cup's marker magnet: 1..3, or 0 between positions.
    // Must read the same for 5 samples (100 ms) to count.
    void readPosition() {
      if (!posPinsOk) return;
      uint8_t p = 0;
      switchNow = 0;
      for (uint8_t i = 0; i < 3; i++) if (posPins[i] >= 0 && digitalRead(posPins[i]) == LOW) { switchNow |= 1 << i; p = p ? 0xFF : i + 1; }
      if (p == 0xFF) p = 0;           // two at once: a wiring fault, count as unknown
      if (p != posSeen) { posSeen = p; posStable = 0; }
      else if (posStable < 5 && ++posStable == 5) { position = p; switchSeen |= switchNow; }
    }

    void finishPour() {
      pourPending = false;
      float ml = pourMl;
      bool weighed = false;
      float after = weightReady() ? levelNow() : NAN;           // still wobbling: go by the time the tap was open
      if (!isnan(levelAtStart) && !isnan(after)) {
        float drop = levelAtStart - after;
        if (fabsf(drop) < 10.0f) {                               // nothing left the tower: an empty tower, or someone
          ml = 0.0f;                                             // playing with the lever for the engine sound
          weighed = true;
        } else if (drop > 0.0f && drop < 3.0f * pourMl + 100.0f) {   // ignore a nudged or refilled tower
          if (pourMl > 20.0f && drop > pourMl / 3.0f) flowRate = constrain(flowRate * (0.8f + 0.2f * drop / pourMl), 2.0f, 200.0f);
          ml = drop;
          weighed = true;
        }
      }
      if (!stats || ml < minPourMl) return;
      PourStats::Pour p = { PourStats::timeKnown() ? uint32_t(localTime) : 0, pourPos, ml,
                            (pourEnd - pourStart) / 1000.0f, weighed, "" };
      const char* who = padPourCounted ? padPourCounted(ml, p.t, PourStats::nightOf(p.t, nightStart)) : nullptr;
      if (who) strlcpy(p.who, who, sizeof(p.who));
      PourStats::add(p, nightStart);
      PourStats::save();
      if (gamePourCounted) gamePourCounted(pourPos, ml, who);
    }

    void setupStats() {
      posPinsOk = false;
      for (uint8_t i = 0; i < 3; i++) {
        if (posPins[i] < 0) continue;
        if (!PinManager::allocatePin(posPins[i], false, PinOwner::UM_Unspecified)) { posPins[i] = -1; continue; }
        pinMode(posPins[i], INPUT_PULLUP);  // A3144 is open collector: the pull-up keeps it at 3.3 V
        posPinsOk = true;
      }
    }

    // Small and quick, for the page's live lever (polled 4 times a second): the raw sensor too, for calibrating.
    void sendTap(AsyncWebServerRequest* request) {
      char out[280], map[40] = "";
      if (lmOk) snprintf(map, sizeof(map), "%d,%d,%d,%d,%d", lm[0], lm[1], lm[2], lm[3], lm[4]);
      snprintf(out, sizeof(out), "{\"open\":%d,\"level\":%d,\"raw\":%d,\"rest\":%d,\"full\":%d,\"map\":\"%s\","
               "\"pouring\":%s,\"pos\":%u,\"pourMl\":%d,\"vol\":%u,\"switches\":%d,\"switchesSeen\":%u}",
               int(opening * 100.0f + 0.5f), int(level * 100.0f + 0.5f), int(lroundf(filtered)), closedRaw(), fullRaw,
               map, pouring ? "true" : "false", position, int(pourMl + 0.5f), TapSound::scale,
               posPinsOk ? int(switchNow) : -1, switchSeen);
      AsyncWebServerResponse* r = request->beginResponse(200, "application/json", out);
      r->addHeader(F("Cache-Control"), F("no-store"));
      request->send(r);
    }

    void sendStats(AsyncWebServerRequest* request) {
      AsyncJsonResponse* response = new AsyncJsonResponse(32768);
      JsonObject root = response->getRoot().as<JsonObject>();
      root["pos"] = position;
      JsonArray names = root.createNestedArray("names");
      names.add("?");
      int from = 0;
      for (uint8_t i = 0; i < 3; i++) {
        int comma = posNames.indexOf(',', from);
        String n = posNames.substring(from, comma < 0 ? posNames.length() : comma);
        n.trim();
        names.add(n.length() ? n : String(i + 1));
        from = comma < 0 ? posNames.length() : comma + 1;
      }
      root["pouring"] = pouring;
      root["open"] = int(opening * 100.0f);
      root["pourMl"] = roundf(pourMl);
      root["flowRate"] = roundf(flowRate * 10.0f) / 10.0f;
      root["time"] = PourStats::timeKnown() ? uint32_t(localTime) : 0;
      char date[11];
      PourStats::dateString(PourStats::nightOf(localTime, nightStart), date);
      root["tonight"] = date;
      PourStats::toJson(root);
      response->setLength();
      request->send(response);
    }

    // Runs on the web server's task, so the change itself is left to loop().
    void handlePost(AsyncWebServerRequest* request) {
      const char* json = "application/json";
      String action = request->hasParam("action", true) ? request->getParam("action", true)->value() : String();
      if (action == "play") {          // test the speaker: action=play&file=/x.wav, or no file for a beep (no PIN)
        String file = request->hasParam("file", true) ? request->getParam("file", true)->value() : String();
        TapSound::testing = true;
        bool ok = file.length() ? tapPlaySound(file.c_str()) : tapPlayTone(880, 400, true);
        if (!ok) TapSound::testing = false;
        if (ok) request->send(200, json, "{\"ok\":true}");
        else request->send(400, json, file.length() ? "{\"error\":\"no such sound, or the speaker isn't set up\"}"
                                                    : "{\"error\":\"the speaker isn't set up\"}");
        return;
      }
      if (!correctPIN) { request->send(401, json, "{\"error\":\"locked\"}"); return; }
      if (action == "lever") {         // lever map from the stats page: map=r0,r25,r50,r75,r100 (empty clears it)
        String m = request->hasParam("map", true) ? request->getParam("map", true)->value() : String();
        int tmp[5];
        if (m.length() && !parseMap(m, tmp)) {
          request->send(400, json, "{\"error\":\"the readings must change from closed to a quarter open and never turn back\"}");
          return;
        }
        if (m.length()) memcpy(postMap, tmp, sizeof(postMap)); else memset(postMap, 0, sizeof(postMap));
        postAction = 3;
        request->send(200, json, "{\"ok\":true}");
        return;
      }
      if (action == "reset") {
        postAction = 1;
      } else if (action == "calibrate" && request->hasParam("ml", true)) {
        float ml = request->getParam("ml", true)->value().toFloat();
        if (ml <= 0.0f || !PourStats::recentCount || PourStats::recent[0].weighed) {
          request->send(400, json, "{\"error\":\"no timed pour to calibrate\"}");
          return;
        }
        postMl = ml;
        postAction = 2;
      } else {
        request->send(400, json, "{\"error\":\"action must be play, lever, reset or calibrate\"}");
        return;
      }
      request->send(200, json, "{\"ok\":true}");
    }

    // Lever map from the stats page (all 0 = back to the straight line). Its first point is the closed reading now.
    void applyMap() {
      lmOk = postMap[0] != postMap[1];
      leverMap = "";
      if (lmOk) {
        memcpy(lm, postMap, sizeof(lm));
        lmLast = mapReach(lm);
        char m[40];
        snprintf(m, sizeof(m), "%d,%d,%d,%d,%d", lm[0], lm[1], lm[2], lm[3], lm[4]);
        leverMap = m;
        restTracked = lm[0];
      }
      configNeedsWrite = true;
    }

    // Scales flowRate so the last pour's estimate matches what was measured in the glass.
    bool calibrate(float measured) {
      if (!PourStats::recentCount || measured <= 0.0f) return false;
      PourStats::Pour& p = PourStats::recent[0];
      if (p.weighed || p.ml <= 0.0f) return false;
      flowRate = constrain(flowRate * measured / p.ml, 2.0f, 200.0f);
      uint8_t pos = p.pos < PourStats::POSITIONS ? p.pos : 0;
      PourStats::totalMl[pos] += measured - p.ml;
      if (PourStats::nightCount && PourStats::nights[0].date == PourStats::nightOf(p.t, nightStart))
        PourStats::nights[0].ml[pos] += measured - p.ml;
      if (p.who[0] && padPourAdjust) padPourAdjust(measured - p.ml);
      p.ml = measured;
      PourStats::save();
      configNeedsWrite = true;       // keep the new flowRate
      return true;
    }

    void startPour() {
      if (pourPending) finishPour();
      pourPos = position;
      pourMl = 0.0f;
      pourStart = millis();
      levelAtStart = levelBefore;
      if (padPourStarted) padPourStarted(pourPos);
      pouring = true;
      presetBefore = currentPreset;
      if (pourPreset) applyPreset(pourPreset, CALL_MODE_BUTTON_PRESET);
      if (sound && canPlay() && !TapSound::enginePreset && (!lastSound || millis() - lastSound >= soundGap)) {
        TapSound::playRandom("pull", lastPull);
        lastSound = millis();
      }
    }

    void stopPour() {
      pouring = false;
      pourEnd = millis() - closeDelay;
      pourPending = true;
      uint8_t back = idlePreset ? idlePreset : presetBefore;
      if (back) applyPreset(back, CALL_MODE_BUTTON_PRESET);
      TapSound::scale = 100;           // the close sound plays at the normal volume
      if (sound && canPlay() && closeSound && !TapSound::enginePreset) TapSound::playRandom("close", lastClose);
    }

    // Engine sound: on as soon as the tap opens, off as soon as it closes. Not tied to startPour/stopPour, which
    // treat a tap closed for less than closeDelay as the same pour.
    void followEngine(bool open) {
      TapSound::lever = open ? constrain(level, 0.001f, 1.0f) : 0.0f;
      if (open == engineOpen) return;
      engineOpen = open;
      if (!sound || !canPlay() || !TapSound::enginePreset) return;
      if (open) {
        TapSound::engineStart();
        RemoteSound::play("/pull1.wav", TapSound::volume, TapSound::scale);   // the Pi starts its engine too
      } else if (closeSound) TapSound::playRandom("close", lastClose);
    }

    bool canPlay() { return soundReady || RemoteSound::on; }

    // Pins are taken once at boot; changing them needs a reboot.
    void setupSound() {
      if (!sound || !localAmp || soundReady || bclkPin < 0 || lrcPin < 0 || doutPin < 0) return;
      managed_pin_type pins[] = { { bclkPin, true }, { lrcPin, true }, { doutPin, true } };
      if (!PinManager::allocateMultiplePins(pins, 3, PinOwner::UM_Unspecified)) return;
      if (!TapSound::begin(bclkPin, lrcPin, doutPin)) {
        PinManager::deallocateMultiplePins(pins, 3, PinOwner::UM_Unspecified);
        return;
      }
      TapSound::queue = xQueueCreate(1, 24);
      xTaskCreate(TapSound::task, "tapSound", 4096, nullptr, 1, nullptr);
      soundReady = true;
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
      setupSound();
      if (!initDone) {
        setupStats();
        PourStats::load();
        // Switched on: play the startup sound, or a ding if the file isn't there. The Pi gets it once
        // Wi-Fi is up (connected()), so here it's the column speaker only.
        if (soundReady && startSound.length()) {
          char p[24] = "#d880,600";
          if (WLED_FS.exists(startSound) && startSound.length() < 24) strlcpy(p, startSound.c_str(), sizeof(p));
          xQueueOverwrite(TapSound::queue, p);
        }
      }
      initDone = true;
    }

    // WLED's web server is running by now.
    void connected() override {
      if (sound && RemoteSound::on && !remoteStartDone && startSound.length()) {
        remoteStartDone = true;
        bool wav = WLED_FS.exists(startSound) && startSound.length() < 24;
        RemoteSound::play(wav ? startSound.c_str() : "#d880,600", TapSound::volume, 100);
      }
      if (routesDone) return;
      routesDone = true;
      server.on(F("/api/pours"), HTTP_GET, [this](AsyncWebServerRequest* r) { sendStats(r); });
      server.on(F("/api/tap"), HTTP_GET, [this](AsyncWebServerRequest* r) { sendTap(r); });
      server.on(F("/api/pours"), HTTP_POST, [this](AsyncWebServerRequest* r) { handlePost(r); });
      // WAV download for the Pi (GET /api/sound?f=/x.wav). Not the plain file URL: WLED takes any
      // address with "win" in it (like /win.wav) as a light command.
      server.on(F("/api/sound"), HTTP_GET, [](AsyncWebServerRequest* r) {
        String f = r->hasParam("f") ? r->getParam("f")->value() : String();
        if (!f.startsWith("/")) f = "/" + f;
        if (!f.endsWith(".wav") || f.indexOf("..") >= 0 || f.indexOf('/', 1) >= 0 || !WLED_FS.exists(f)) {
          r->send(404, "text/plain", "no such sound");
          return;
        }
        r->send(WLED_FS, f, "audio/wav");
      });
    }

    void loop() override {
      if (sound) RemoteSound::service();
      if (!enabled || millis() - lastRead < 20) return;
      unsigned long dt = lastRead ? millis() - lastRead : 0;
      lastRead = millis();
      readPosition();
      if (pourPending) {
        unsigned long since = millis() - pourEnd - closeDelay;   // no use waiting for a scale that isn't there
        bool scale = beerLevelMl && !isnan(levelAtStart) && !isnan(levelNow());
        if (since >= (scale ? weighDelay : 0UL) && (!scale || weightReady() || since >= weighDelay + 8000UL)) finishPour();
      }
      if (postAction == 1) { PourStats::clear(); PourStats::save(); if (padStatsReset) padStatsReset(); }
      if (postAction == 2) calibrate(postMl);
      if (postAction == 3) applyMap();
      postAction = 0;
      if (pin < 0) return;

      if (bootSamples < 50) {           // first second: learn the closed value
        bootSum += readRawMedian();     // summed as a float: a rounded running average sinks below the real value
        if (++bootSamples == 50) bootRest = int(lroundf(bootSum / 50.0f));
        return;
      }

      level = readLevel();
      // Open only after openMs above openPercent; closed only once it drops hysteresis points below it.
      float pct = level * 100.0f;
      if (pct >= openPercent) {
        if (!aboveSince) { aboveSince = millis(); levelBefore = levelNow(); }
        if (!tapOpen && millis() - aboveSince >= openMs) tapOpen = true;
      } else {
        aboveSince = 0;
        if (pct < float(openPercent) - hysteresis) tapOpen = false;
      }
      // Closed and settled: let the learned closed reading follow slow drift (about a 20 s time constant).
      if (trackRest && restRaw < 0 && bootRest >= 0 && !tapOpen && !pouring && !aboveSince) {
        if (restTracked < 0) restTracked = lmOk && !mapShift() ? lm[0] : bootRest;   // open at boot: start from the map
        restTracked += 0.001f * (filtered - restTracked);
      }
      bool open = leverIsOpen = tapOpen;
      TapSound::scale = volFollow && (open || (pouring && !TapSound::enginePreset)) ? uint8_t(volMin + (100 - volMin) * level) : 100;
      if (sound && (open || pouring)) RemoteSound::followScale(TapSound::scale);
      followEngine(open);
      if (sound) RemoteSound::followLever(uint8_t(TapSound::lever * 100.0f + 0.5f), engine.c_str());
      if (open) {
        closedSince = 0;
        if (!pouring) startPour();
      } else if (pouring) {
        if (!closedSince) closedSince = millis();
        if (millis() - closedSince >= closeDelay) stopPour();
      }
      tapBusy = pouring || pourPending || open;
      if (pouring && open) followTap();
      if (revLights()) strip.trigger();   // draw every frame, also when the effect underneath stands still
      if (pouring && open) pourMl += flowRate * opening * dt / 1000.0f;
    }

    bool revLights() { return engineLight && engineOpen && TapSound::engineLit; }

    // The whole tower in one colour, flashing with the engine: green barely open, yellow half open, red fully open.
    void drawRevs() {
      float r = min(1.0f, 2.0f * level), g = min(1.0f, 2.0f - 2.0f * level);
      g = 0.8f * g * sqrtf(g);          // 0.8: full green makes yellow look lime. The curve makes red come a bit before the end
      unsigned n = 0;
      for (unsigned i = 0; i < strip.getSegmentsNum(); i++) {
        Segment& s = strip.getSegment(i);
        if (s.stop > s.start) n += s.stop - s.start;
      }
      if (!n) return;
      // WLED's current limit would dim the flashes and leave the dark parts as they are, which evens the flashing out.
      // So the flashes are kept just under the limit here.
      Bus* bus = BusManager::getBus(0);
      float limit = float(BusManager::ablMilliampsMax() ? BusManager::ablMilliampsMax() : (bus ? bus->getMaxCurrent() : 0));
      float perLed = bus && bus->getLEDCurrent() ? bus->getLEDCurrent() : 55.0f;
      float peak = 1.0f;
      if (limit > 0.0f) {
        float full = n * perLed / 3.0f * (r + g) * max<uint8_t>(bri, 1) / 255.0f;
        peak = constrain(0.95f * (limit - MA_FOR_ESP - n) / full, 0.02f, 1.0f);
      }
      float dip = engineFlash / 100.0f;
      float k = 255.0f * peak * (0.4f + 0.6f * TapSound::engineRevs / 255.0f) * (1.0f - dip + dip * TapSound::engineFlash / 255.0f);
      uint32_t c = RGBW32(uint8_t(r * k + 0.5f), uint8_t(g * k + 0.5f), 0, 0);
      if (gammaCorrectCol) c = gamma32inv(c);   // k is real light; WLED applies its gamma curve after this
      for (unsigned i = 0; i < strip.getSegmentsNum(); i++) {
        Segment& s = strip.getSegment(i);
        for (unsigned j = s.start; j < s.stop; j++) strip.setPixelColor(j, c);
      }
    }

    // Welcome show when switched on: a gold comet spins round the halo faster and faster, the
    // uplight glows up, the three logos light one by one, then the halo fills and flashes white
    // and everything fades back to the normal effect. Segments: 0 halo, 1 uplight, 2 logos.
    void handleOverlayDraw() override {
      if (revLights()) { drawRevs(); return; }
      if (!welcome || welcomeDone || !welcomeMs) return;
      if (!welcomeStart) welcomeStart = millis();
      float t = float(millis() - welcomeStart) / welcomeMs;
      if (t >= 1.0f) { welcomeDone = true; return; }
      float fadeOut = t > 0.85f ? (1.0f - t) / 0.15f : 1.0f;
      auto put = [](unsigned i, float r, float g, float b, float k) {
        k = constrain(k, 0.0f, 1.0f);
        strip.setPixelColor(i, RGBW32(uint8_t(r * k), uint8_t(g * k), uint8_t(b * k), 0));
      };
      unsigned segs = strip.getSegmentsNum();
      if (segs > 0) {                                          // halo
        Segment& h = strip.getSegment(0);
        unsigned n = h.stop > h.start ? h.stop - h.start : 0;
        for (unsigned i = 0; i < n; i++) {
          float k = 0.0f;
          if (t < 0.6f) {                                      // comet, 3 turns, speeding up
            float head = (t / 0.6f) * (t / 0.6f) * 3.0f * n;
            float behind = fmodf(head - i + 3.0f * n, float(n));
            k = behind < 12.0f ? 1.0f - behind / 12.0f : 0.0f;
            put(h.start + i, 255, 170, 20, k);
          } else if (t < 0.8f) {                               // fills from LED 0 both ways
            float reach = (t - 0.6f) / 0.2f * n / 2.0f;
            float d = min(float(i), float(n - i));
            put(h.start + i, 255, 170, 20, d <= reach ? 1.0f : 0.0f);
          } else {                                             // white flash, then fade
            float w = t < 0.85f ? 1.0f : fadeOut;
            put(h.start + i, 255, 240, 200, w);
          }
        }
      }
      if (segs > 1) {                                          // uplight glows up
        Segment& u = strip.getSegment(1);
        float k = (t < 0.2f ? 0.0f : min(1.0f, (t - 0.2f) / 0.5f)) * fadeOut;
        for (unsigned i = u.start; i < u.stop; i++) put(i, 255, 150, 30, k);
      }
      if (segs > 2) {                                          // logos one by one
        Segment& l = strip.getSegment(2);
        unsigned n = l.stop > l.start ? l.stop - l.start : 0, per = max(1u, (n + 2) / 3);
        for (unsigned i = 0; i < n; i++) {
          float on = 0.35f + 0.1f * (i / per);
          put(l.start + i, 255, 255, 255, (t < on ? 0.0f : min(1.0f, (t - on) / 0.05f)) * fadeOut);
        }
      }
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
      JsonArray pos = user.createNestedArray(F("Glass position"));
      pos.add(posPinsOk ? (position ? String(position) : String(F("between"))) : String(F("no sensors")));
      if (stats) {
        JsonArray tonight = user.createNestedArray(F("Pours tonight"));
        uint32_t today = PourStats::nightOf(localTime, nightStart);
        unsigned n = 0;
        float ml = 0.0f;
        if (PourStats::nightCount && PourStats::nights[0].date == today)
          for (uint8_t i = 0; i < PourStats::POSITIONS; i++) { n += PourStats::nights[0].pours[i]; ml += PourStats::nights[0].ml[i]; }
        tonight.add(n);
        tonight.add(String(F(", ")) + String(ml / 1000.0f, 2) + F(" l (stats at /stats.htm)"));
      }
      JsonArray snd = user.createNestedArray(F("Tap sounds (pull / close)"));
      if (!sound) snd.add(F("off"));
      else if (!soundReady && !RemoteSound::on) snd.add(localAmp ? F("no amplifier, check the pins") : F("speaker off"));
      else {
        snd.add(TapSound::count("pull"));
        snd.add(String(F(" / ")) + TapSound::count("close") + (TapSound::playing ? F(", playing") : F("")));
      }
      if (sound && RemoteSound::on) {
        JsonArray pi = user.createNestedArray(F("Wi-Fi speaker (Pi)"));
        if (RemoteSound::piHeard) {
          pi.add(String(RemoteSound::piName) + F(" (") + RemoteSound::piIp.toString() + F(")"));
          pi.add(RemoteSound::piFresh() ? String(F(", answering")) : String(F(", not heard for ")) + (millis() - RemoteSound::piHeard) / 60000UL + F(" min"));
        } else {
          pi.add(F("not found yet"));
          pi.add(RemoteSound::host.length() ? String(F(", sending to ")) + RemoteSound::host : String(F(", sending to the whole network")));
        }
      }
    }

    void addToConfig(JsonObject& root) override {
      JsonObject top = root.createNestedObject(FPSTR(_name));
      top["enabled"] = enabled;
      top["pin"] = pin;
      top["restRaw"] = restRaw;
      top["fullRaw"] = fullRaw;
      top["openPercent"] = openPercent;
      top["smoothing"] = smoothing;
      top["hysteresis"] = hysteresis;
      top["openMs"] = openMs;
      top["trackRest"] = trackRest;
      top["closeDelay"] = closeDelay;
      top["pourPreset"] = pourPreset;
      top["idlePreset"] = idlePreset;
      top["briMin"] = briMin;
      top["briMax"] = briMax;
      top["fxMin"] = fxMin;
      top["fxMax"] = fxMax;
      top["curve"] = curve;
      top["leverMap"] = leverMap;
      top["sound"] = sound;
      top["volume"] = volume;
      top["soundGap"] = soundGap;
      top["closeSound"] = closeSound;
      top["engine"] = engine;
      top["engineGain"] = engineGain;
      top["engineLight"] = engineLight;
      top["engineFlash"] = engineFlash;
      top["startSound"] = startSound;
      top["welcome"] = welcome;
      top["welcomeMs"] = welcomeMs;
      top["volFollow"] = volFollow;
      top["volMin"] = volMin;
      top["localAmp"] = localAmp;
      top["piSound"] = piSound;
      top["piHost"] = RemoteSound::host;
      top["piPort"] = RemoteSound::port;
      top["bclkPin"] = bclkPin;
      top["lrcPin"] = lrcPin;
      top["doutPin"] = doutPin;
      top["stats"] = stats;
      JsonArray pp = top.createNestedArray("posPins");
      for (uint8_t i = 0; i < 3; i++) pp.add(posPins[i]);
      top["posNames"] = posNames;
      top["flowRate"] = flowRate;
      top["calMl"] = 0;
      top["minPourMl"] = minPourMl;
      top["nightStart"] = nightStart;
      top["weighDelay"] = weighDelay;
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
      complete &= getJsonValue(top["smoothing"], smoothing, 15);
      complete &= getJsonValue(top["hysteresis"], hysteresis, 5);
      complete &= getJsonValue(top["openMs"], openMs, 200);
      complete &= getJsonValue(top["trackRest"], trackRest, true);
      smoothing = constrain(smoothing, 1, 100);
      complete &= getJsonValue(top["closeDelay"], closeDelay, 1500);
      complete &= getJsonValue(top["pourPreset"], pourPreset, 2);
      complete &= getJsonValue(top["idlePreset"], idlePreset, 0);
      complete &= getJsonValue(top["briMin"], briMin, 60);
      complete &= getJsonValue(top["briMax"], briMax, 255);
      complete &= getJsonValue(top["fxMin"], fxMin, 60);
      complete &= getJsonValue(top["fxMax"], fxMax, 255);
      complete &= getJsonValue(top["curve"], curve, 1.0f);
      complete &= getJsonValue(top["leverMap"], leverMap, String(""));
      lmOk = leverMap.length() && parseMap(leverMap, lm);
      if (lmOk) lmLast = mapReach(lm);
      complete &= getJsonValue(top["sound"], sound, true);
      complete &= getJsonValue(top["volume"], volume, 70);
      complete &= getJsonValue(top["soundGap"], soundGap, 3000);
      complete &= getJsonValue(top["closeSound"], closeSound, true);
      complete &= getJsonValue(top["engine"], engine, "v8");
      engine.trim();
      engine.toLowerCase();
      complete &= getJsonValue(top["engineGain"], engineGain, 100);
      complete &= getJsonValue(top["engineLight"], engineLight, true);
      complete &= getJsonValue(top["engineFlash"], engineFlash, 80);
      engineFlash = min<uint8_t>(engineFlash, 100);
      TapSound::enginePreset = EngineSynth::presetIndex(engine.c_str());   // "off" or unknown = 0
      TapSound::engineGain = min<uint8_t>(engineGain, 200);
      complete &= getJsonValue(top["startSound"], startSound, "/startup.wav");
      complete &= getJsonValue(top["welcome"], welcome, true);
      complete &= getJsonValue(top["welcomeMs"], welcomeMs, 5000);
      complete &= getJsonValue(top["volFollow"], volFollow, true);
      complete &= getJsonValue(top["volMin"], volMin, 30);
      volMin = min<uint8_t>(volMin, 100);
      complete &= getJsonValue(top["localAmp"], localAmp, true);
      bool piWas = RemoteSound::on;
      String hostWas = RemoteSound::host;
      uint16_t portWas = RemoteSound::port;
      complete &= getJsonValue(top["piSound"], piSound, true);
      complete &= getJsonValue(top["piHost"], RemoteSound::host, "");
      RemoteSound::host.trim();
      complete &= getJsonValue(top["piPort"], RemoteSound::port, 21330);
      RemoteSound::on = sound && piSound;
      if (initDone && (piWas != RemoteSound::on || hostWas != RemoteSound::host || portWas != RemoteSound::port))
        RemoteSound::restart();
      complete &= getJsonValue(top["bclkPin"], bclkPin, 5);
      complete &= getJsonValue(top["lrcPin"], lrcPin, 6);
      complete &= getJsonValue(top["doutPin"], doutPin, 7);
      complete &= getJsonValue(top["stats"], stats, true);
      int8_t oldPos[3] = { posPins[0], posPins[1], posPins[2] };
      for (uint8_t i = 0; i < 3; i++) complete &= getJsonValue(top["posPins"][i], posPins[i], int8_t(i == 2 ? 8 : i + 1));
      complete &= getJsonValue(top["posNames"], posNames, "1,2,3");
      complete &= getJsonValue(top["flowRate"], flowRate, 30.0f);
      flowRate = constrain(flowRate, 2.0f, 200.0f);
      float calMl = 0.0f;
      getJsonValue(top["calMl"], calMl, 0.0f);
      if (initDone && calMl > 0.0f) calibrate(calMl);   // entered once, then back to 0
      complete &= getJsonValue(top["minPourMl"], minPourMl, 15);
      complete &= getJsonValue(top["nightStart"], nightStart, 12);
      nightStart = min<uint8_t>(nightStart, 23);
      complete &= getJsonValue(top["weighDelay"], weighDelay, 4000);
      if (initDone && memcmp(oldPos, posPins, sizeof(oldPos))) {
        for (uint8_t i = 0; i < 3; i++) if (oldPos[i] >= 0) PinManager::deallocatePin(oldPos[i], PinOwner::UM_Unspecified);
        setupStats();
      }
      volume = min<uint8_t>(volume, 100);
      TapSound::volume = volume;
      if (initDone) setupSound();     // sound switched on after boot
      if (initDone && pin != oldPin) {
        if (oldPin >= 0) PinManager::deallocatePin(oldPin, PinOwner::UM_Unspecified);
        setup();
      }
      return complete;
    }

    void appendConfigData() override {
      oappend(F("addInfo('TapPour:restRaw',1,'-1 = learn at boot (tap closed)');"));
      oappend(F("addInfo('TapPour:fullRaw',1,'Info page \"Tap raw\" with the tap fully open (not used with leverMap)');"));
      oappend(F("addInfo('TapPour:leverMap',1,'raw at closed,1/4,1/2,3/4,open: set it on the stats page (Sensors)');"));
      oappend(F("addInfo('TapPour:smoothing',1,'% (1-100), lower = calmer, slower');"));
      oappend(F("addInfo('TapPour:hysteresis',1,'% points under openPercent to count as closed');"));
      oappend(F("addInfo('TapPour:openMs',1,'ms open before a pour starts');"));
      oappend(F("addInfo('TapPour:trackRest',1,'closed reading follows slow drift (restRaw -1 only)');"));
      oappend(F("addInfo('TapPour:idlePreset',1,'0 = back to the preset before the pour');"));
      oappend(F("addInfo('TapPour:volume',1,'% (0-100)');"));
      oappend(F("addInfo('TapPour:soundGap',1,'ms between pull sounds');"));
      oappend(F("addInfo('TapPour:engine',1,'engine sound on the tap: v8, i4, i6, flat6, off = pull WAVs');"));
      oappend(F("addInfo('TapPour:engineGain',1,'% engine loudness (100)');"));
      oappend(F("addInfo('TapPour:engineLight',1,'lights rev along: green, yellow, red');"));
      oappend(F("addInfo('TapPour:engineFlash',1,'% the light drops between flashes, 0 = steady');"));
      oappend(F("addInfo('TapPour:startSound',1,'WAV played when switched on, empty = none');"));
      oappend(F("addInfo('TapPour:welcomeMs',1,'ms of the welcome light show when switched on');"));
      oappend(F("addInfo('TapPour:volMin',1,'% of volume with the tap barely open');"));
      oappend(F("addInfo('TapPour:bclkPin',1,'MAX98357A pins, reboot after changing');"));
      oappend(F("addInfo('TapPour:localAmp',1,'speaker in the column (reboot after changing)');"));
      oappend(F("addInfo('TapPour:piSound',1,'also play on a Raspberry Pi (firmware/pi-speaker)');"));
      oappend(F("addInfo('TapPour:piHost',1,'Pi IP or name.local, empty = find it by itself');"));
      oappend(F("addInfo('TapPour:piPort',1,'UDP port, same as on the Pi');"));
      oappend(F("addInfo('TapPour:posPins[]',0,'hall switches under glass positions 1, 2, 3');"));
      oappend(F("addInfo('TapPour:posNames',1,'names for positions 1,2,3');"));
      oappend(F("addInfo('TapPour:flowRate',1,'ml/s fully open');"));
      oappend(F("addInfo('TapPour:calMl',1,'ml measured in the glass for the last pour, then save');"));
      oappend(F("addInfo('TapPour:minPourMl',1,'ml, smaller pours are not counted');"));
      oappend(F("addInfo('TapPour:nightStart',1,'hour a new night starts (0-23)');"));
      oappend(F("addInfo('TapPour:weighDelay',1,'ms, only with a beer level sensor');"));
    }
};

const char TapPourUsermod::_name[] PROGMEM = "TapPour";

static TapPourUsermod tap_pour;
REGISTER_USERMOD(tap_pour);
