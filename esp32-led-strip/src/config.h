#pragma once
#include <stdint.h>

// ---- Edit these to match your hardware ----

constexpr uint16_t NUM_LEDS = 60;        // Number of LEDs on the strip
constexpr uint8_t  DATA_PIN = 18;        // GPIO wired to the strip's DIN
constexpr uint8_t  BUTTON_PIN = 0;       // On-board BOOT button

// FastLED dims the strip automatically to stay under this estimated current.
// 500 mA is a cautious default. Raise it to about 80% of your 5V supply's
// rating (for example 3200 for a 4 A supply).
constexpr uint32_t MAX_MILLIAMPS = 500;

constexpr uint8_t DEFAULT_BRIGHTNESS = 80;  // 0-255
