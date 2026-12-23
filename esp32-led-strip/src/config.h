#pragma once
#include <stdint.h>

// ---- Edit these to match your hardware ----

constexpr uint16_t NUM_LEDS = 60;        // Number of LEDs on the strip
constexpr uint8_t  DATA_PIN = 18;        // GPIO wired to the strip's DIN
constexpr uint8_t  BUTTON_PIN = 0;       // On-board BOOT button

// FastLED dims the strip automatically to stay under this estimated current.
// 3200 mA is 80% of a 5V 4A supply. Use 500 if the strip is powered through
// the ESP32 board or USB, and 700 if a 1N4007 feeds the whole strip.
constexpr uint32_t MAX_MILLIAMPS = 3200;

constexpr uint8_t DEFAULT_BRIGHTNESS = 80;  // 0-255
