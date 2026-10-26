#include "wled.h"

#if ESP_IDF_VERSION_MAJOR >= 5
#include <driver/i2s_std.h>
#else
#include <driver/i2s.h>
#endif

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
 */

namespace TapSound {

  const uint8_t MAX_FILES = 20;
  QueueHandle_t queue = nullptr;
  volatile uint8_t volume = 70;       // percent
  volatile uint8_t scale = 100;       // percent of volume, follows the tap while pouring
  volatile bool playing = false;
#if ESP_IDF_VERSION_MAJOR >= 5
  i2s_chan_handle_t tx = nullptr;
#endif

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

  // Streams one WAV file to the amplifier. Stops early if another sound is queued.
  void play(const char* path) {
    File f = WLED_FS.open(path, "r");
    if (!f) return;
    uint8_t hdr[16];
    uint16_t channels = 0, bits = 0;
    uint32_t rate = 0, left = 0;
    if (f.read(hdr, 12) != 12 || memcmp(hdr, "RIFF", 4) || memcmp(hdr + 8, "WAVE", 4)) { f.close(); return; }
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
    if (!left || rate < 8000 || rate > 48000 || channels < 1 || channels > 2 || (bits != 8 && bits != 16)) {
      f.close();
      return;
    }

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
      int32_t v = volume * scale;                     // 0 .. 10000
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
  }

  void task(void*) {
    char path[24];
    for (;;) {
      if (xQueueReceive(queue, path, portMAX_DELAY) == pdTRUE) play(path);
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

  // Queues a random one of the files, never the same one twice in a row. Interrupts a sound that is playing.
  void playRandom(const char* base, uint8_t& last) {
    if (!queue) return;
    uint8_t n = count(base);
    if (!n) return;
    uint8_t pick = random(1, n + 1);
    if (n > 1 && pick == last) pick = pick % n + 1;
    last = pick;
    char path[24];
    snprintf(path, sizeof(path), "/%s%u.wav", base, pick);
    xQueueOverwrite(queue, path);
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
    uint16_t closeDelay = 1500;       // ms closed before going back to idle
    uint8_t pourPreset = 2;
    uint8_t idlePreset = 0;
    uint8_t briMin = 60, briMax = 255;
    uint8_t fxMin = 60, fxMax = 255;
    float curve = 1.0f;               // >1 keeps it calm until the tap is well open

    bool sound = true;
    int8_t bclkPin = 5, lrcPin = 6, doutPin = 7;  // MAX98357A BCLK, LRC, DIN
    uint8_t volume = 70;              // percent
    uint16_t soundGap = 3000;         // ms: no new pull sound sooner than this after the last one
    bool volFollow = true;            // pull sound gets louder the further the tap is open
    uint8_t volMin = 30;              // percent of volume with the tap barely open
    bool closeSound = true;
    bool soundReady = false;
    uint8_t lastPull = 0, lastClose = 0;
    unsigned long lastSound = 0;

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
      if (sound && soundReady && (!lastSound || millis() - lastSound >= soundGap)) {
        TapSound::playRandom("pull", lastPull);
        lastSound = millis();
      }
    }

    void stopPour() {
      pouring = false;
      uint8_t back = idlePreset ? idlePreset : presetBefore;
      if (back) applyPreset(back, CALL_MODE_BUTTON_PRESET);
      if (sound && soundReady && closeSound) TapSound::playRandom("close", lastClose);
    }

    // Pins are taken once at boot; changing them needs a reboot.
    void setupSound() {
      if (!sound || soundReady || bclkPin < 0 || lrcPin < 0 || doutPin < 0) return;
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
      TapSound::scale = volFollow && (open || pouring) ? uint8_t(volMin + (100 - volMin) * level) : 100;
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
      JsonArray snd = user.createNestedArray(F("Tap sounds (pull / close)"));
      if (!sound) snd.add(F("off"));
      else if (!soundReady) snd.add(F("no amplifier, check the pins"));
      else {
        snd.add(TapSound::count("pull"));
        snd.add(String(F(" / ")) + TapSound::count("close") + (TapSound::playing ? F(", playing") : F("")));
      }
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
      top["sound"] = sound;
      top["volume"] = volume;
      top["soundGap"] = soundGap;
      top["closeSound"] = closeSound;
      top["volFollow"] = volFollow;
      top["volMin"] = volMin;
      top["bclkPin"] = bclkPin;
      top["lrcPin"] = lrcPin;
      top["doutPin"] = doutPin;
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
      complete &= getJsonValue(top["sound"], sound, true);
      complete &= getJsonValue(top["volume"], volume, 70);
      complete &= getJsonValue(top["soundGap"], soundGap, 3000);
      complete &= getJsonValue(top["closeSound"], closeSound, true);
      complete &= getJsonValue(top["volFollow"], volFollow, true);
      complete &= getJsonValue(top["volMin"], volMin, 30);
      volMin = min<uint8_t>(volMin, 100);
      complete &= getJsonValue(top["bclkPin"], bclkPin, 5);
      complete &= getJsonValue(top["lrcPin"], lrcPin, 6);
      complete &= getJsonValue(top["doutPin"], doutPin, 7);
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
      oappend(F("addInfo('TapPour:fullRaw',1,'Info page \"Tap raw\" with the tap fully open');"));
      oappend(F("addInfo('TapPour:idlePreset',1,'0 = back to the preset before the pour');"));
      oappend(F("addInfo('TapPour:volume',1,'% (0-100)');"));
      oappend(F("addInfo('TapPour:soundGap',1,'ms between pull sounds');"));
      oappend(F("addInfo('TapPour:volMin',1,'% of volume with the tap barely open');"));
      oappend(F("addInfo('TapPour:bclkPin',1,'MAX98357A pins, reboot after changing');"));
    }
};

const char TapPourUsermod::_name[] PROGMEM = "TapPour";

static TapPourUsermod tap_pour;
REGISTER_USERMOD(tap_pour);
