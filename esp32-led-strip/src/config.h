#pragma once
#include <stdint.h>

// ---- Edit these to match your hardware ----

constexpr uint16_t NUM_LEDS = 60;        // Number of LEDs on the strip
constexpr uint8_t  DATA_PIN = 18;        // GPIO wired to the strip's DIN
constexpr uint8_t  BUTTON_PIN = 0;       // On-board BOOT button

// FastLED dims the strip automatically to stay under this estimated current.
// 600 mA suits a 5V 1A supply that also powers the ESP32 with Wi-Fi on, and is
// within the rating of a 1N4007 feeding the whole strip. Use 300 if the strip
// is powered through the ESP32 board or USB, or 3200 for a 5V 4A supply wired
// directly.
constexpr uint32_t MAX_MILLIAMPS = 600;

constexpr uint8_t DEFAULT_BRIGHTNESS = 80;  // 0-255

// Phone page address on your Wi-Fi: http://ledstrip.local
constexpr char HOSTNAME[] = "ledstrip";

// Used when secrets.h is missing or your Wi-Fi can't be reached.
constexpr char HOTSPOT_NAME[] = "LED-Strip";
constexpr char HOTSPOT_PASSWORD[] = "ledstrip123";  // At least 8 characters
