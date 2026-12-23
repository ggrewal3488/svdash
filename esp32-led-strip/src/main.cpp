// WS2812B strip controller for ESP32.
// Control: phone page over Wi-Fi (web.cpp), serial commands at 115200 baud
// (type "help"), or the BOOT button to step through the modes.

#include <Arduino.h>
#include <FastLED.h>

#include "config.h"
#include "control.h"
#include "web.h"

enum class Mode : uint8_t { Solid, Rainbow, Breathe, Chase, Fire, Count };
constexpr uint8_t MODE_COUNT = static_cast<uint8_t>(Mode::Count);
constexpr const char *MODE_NAMES[MODE_COUNT] = {"solid", "rainbow", "breathe",
                                                "chase", "fire"};

static CRGB leds[NUM_LEDS];
static Mode mode = Mode::Rainbow;
static CRGB color = CRGB(255, 140, 40);  // Used by solid, breathe and chase
static uint8_t brightness = DEFAULT_BRIGHTNESS;
static uint8_t speedBpm = 30;  // Animation cycles per minute
static bool powerOn = true;

// ---------- Effects: each draws one frame ----------

static void drawRainbow() {
  fill_rainbow(leds, NUM_LEDS, beat8(speedBpm), 255 / min<int>(NUM_LEDS, 60));
}

static void drawBreathe() {
  fill_solid(leds, NUM_LEDS, color);
  nscale8_video(leds, NUM_LEDS, beatsin8(speedBpm, 10, 255));
}

static void drawChase() {
  fadeToBlackBy(leds, NUM_LEDS, 40);
  leds[(static_cast<uint32_t>(beat16(speedBpm)) * NUM_LEDS) >> 16] = color;
}

static void drawFire() {
  static uint8_t heat[NUM_LEDS];
  for (uint16_t i = 0; i < NUM_LEDS; i++) {
    heat[i] = qsub8(heat[i], random8(0, 550 / NUM_LEDS + 3));
  }
  for (int i = NUM_LEDS - 1; i >= 2; i--) {
    heat[i] = (heat[i - 1] + 2 * heat[i - 2]) / 3;
  }
  if (random8() < 120) {
    const uint16_t spark = random8(min<int>(NUM_LEDS, 7));
    heat[spark] = qadd8(heat[spark], random8(160, 255));
  }
  for (uint16_t i = 0; i < NUM_LEDS; i++) leds[i] = HeatColor(heat[i]);
}

static void drawFrame() {
  if (!powerOn) {
    FastLED.clear();
    return;
  }
  switch (mode) {
    case Mode::Solid:   fill_solid(leds, NUM_LEDS, color); break;
    case Mode::Rainbow: drawRainbow(); break;
    case Mode::Breathe: drawBreathe(); break;
    case Mode::Chase:   drawChase(); break;
    case Mode::Fire:    drawFire(); break;
    case Mode::Count:   break;
  }
}

// ---------- Commands (shared by serial and the phone page) ----------

static void printStatus() {
  Serial.printf("power=%s mode=%s color=%02X%02X%02X bright=%u speed=%u\n",
                powerOn ? "on" : "off", MODE_NAMES[static_cast<uint8_t>(mode)],
                color.r, color.g, color.b, brightness, speedBpm);
}

static void printHelp() {
  Serial.println(
      "Commands:\n"
      "  on | off\n"
      "  mode solid|rainbow|breathe|chase|fire\n"
      "  color RRGGBB     e.g. color FF8800\n"
      "  bright 0-255\n"
      "  speed 1-255      animation cycles per minute\n"
      "  status | help");
}

// Parses all of `text` as a number within [lo, hi].
static bool parseNumber(const char *text, int base, long lo, long hi, long &out) {
  if (!isxdigit(static_cast<unsigned char>(*text))) return false;
  char *end = nullptr;
  const long value = strtol(text, &end, base);
  if (end == text || *end != '\0' || value < lo || value > hi) return false;
  out = value;
  return true;
}

static bool setMode(const char *name) {
  for (uint8_t i = 0; i < MODE_COUNT; i++) {
    if (strcmp(name, MODE_NAMES[i]) == 0) {
      mode = static_cast<Mode>(i);
      return true;
    }
  }
  return false;
}

void stateJson(char *out, size_t size) {
  snprintf(out, size,
           "{\"power\":%s,\"mode\":\"%s\",\"color\":\"%02x%02x%02x\","
           "\"bright\":%u,\"speed\":%u}",
           powerOn ? "true" : "false", MODE_NAMES[static_cast<uint8_t>(mode)],
           color.r, color.g, color.b, brightness, speedBpm);
}

bool applyCommand(char *line) {
  char *save = nullptr;
  const char *cmd = strtok_r(line, " \t", &save);
  if (cmd == nullptr) return false;
  const char *arg = strtok_r(nullptr, " \t", &save);
  if (arg == nullptr) arg = "";

  long value = 0;
  bool ok = true;
  if (strcmp(cmd, "on") == 0) {
    powerOn = true;
  } else if (strcmp(cmd, "off") == 0) {
    powerOn = false;
  } else if (strcmp(cmd, "mode") == 0) {
    ok = setMode(arg);
  } else if (strcmp(cmd, "color") == 0) {
    if (*arg == '#') arg++;
    ok = strlen(arg) == 6 && arg[1] != 'x' &&
         parseNumber(arg, 16, 0, 0xFFFFFF, value);
    if (ok) color = CRGB(static_cast<uint32_t>(value));
  } else if (strcmp(cmd, "bright") == 0) {
    ok = parseNumber(arg, 10, 0, 255, value);
    if (ok) {
      brightness = value;
      FastLED.setBrightness(brightness);
    }
  } else if (strcmp(cmd, "speed") == 0) {
    ok = parseNumber(arg, 10, 1, 255, value);
    if (ok) speedBpm = value;
  } else {
    ok = false;
  }
  return ok;
}

static void handleSerialLine(char *line) {
  if (*line == '\0') return;
  if (strcmp(line, "help") == 0) {
    printHelp();
  } else if (strcmp(line, "status") == 0 || applyCommand(line)) {
    printStatus();
  } else {
    Serial.println("Invalid command. Type 'help'.");
  }
}

static void pollSerial() {
  static char line[48];
  static size_t length = 0;
  static bool overflow = false;

  while (Serial.available() > 0) {
    const char c = static_cast<char>(Serial.read());
    if (c == '\n' || c == '\r') {
      line[length] = '\0';
      if (overflow) {
        Serial.println("Line too long.");
      } else {
        handleSerialLine(line);
      }
      length = 0;
      overflow = false;
    } else if (length < sizeof(line) - 1) {
      line[length++] = static_cast<char>(tolower(static_cast<unsigned char>(c)));
    } else {
      overflow = true;
    }
  }
}

// ---------- Button ----------

static void pollButton() {
  static bool stable = HIGH;
  static bool lastReading = HIGH;
  static uint32_t changedAt = 0;

  const bool reading = digitalRead(BUTTON_PIN);
  if (reading != lastReading) {
    lastReading = reading;
    changedAt = millis();
  }
  if (reading != stable && millis() - changedAt >= 30) {
    stable = reading;
    if (stable == LOW) {
      powerOn = true;
      mode = static_cast<Mode>((static_cast<uint8_t>(mode) + 1) % MODE_COUNT);
      printStatus();
    }
  }
}

// ---------- Arduino entry points ----------

void setup() {
  Serial.begin(115200);
  pinMode(BUTTON_PIN, INPUT_PULLUP);

  FastLED.addLeds<WS2812B, DATA_PIN, GRB>(leds, NUM_LEDS)
      .setCorrection(TypicalLEDStrip);
  FastLED.setMaxPowerInVoltsAndMilliamps(5, MAX_MILLIAMPS);
  FastLED.setBrightness(brightness);
  FastLED.clear(true);

  printHelp();
  printStatus();
  webBegin();
}

void loop() {
  webPoll();
  pollSerial();
  pollButton();

  EVERY_N_MILLISECONDS(16) {  // ~60 frames per second
    drawFrame();
    FastLED.show();
  }
  delay(1);  // Yield to the idle task
}
