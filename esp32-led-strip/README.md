# ESP32 WS2812B LED strip controller

Drives a 5V WS2812B strip from an ESP32 dev board (WROOM-32), controlled from
a phone over Wi-Fi, over USB serial, or with the BOOT button.

## Wiring

| From | To |
|---|---|
| 5V supply + | Strip 5V, and ESP32 5V/VIN |
| 5V supply - | Strip GND, and ESP32 GND (the grounds must be shared) |
| ESP32 GPIO18 | 74AHCT125 input, output through 330 ohm to strip DIN |

- Power the 74AHCT125 from 5V, tie its /OE pin to GND, and connect its GND.
  It lifts the ESP32's 3.3V signal to the level WS2812B expects. A short wire
  straight from GPIO18 through the resistor often works, but is out of spec.
- No level shifter? If the direct wire flickers, cut off the first LED and feed
  its 5V through a 1N4007 (stripe towards the LED). Join DOUT to DIN and GND to
  GND across the cut, but not 5V; the other LEDs get 5V straight from the
  supply. `NUM_LEDS` still counts every LED.
- Put a 1000 uF (6.3V or higher) capacitor across the strip's 5V and GND.
- Connect to the DIN end; the arrows on the strip point away from it.
- Allow up to 60 mA per LED at full white: 60 LEDs is 3.6 A. Do not run that
  through the ESP32 board. For long strips, feed 5V in at both ends.
- Disconnect the ESP32's 5V/VIN wire from the supply before plugging in USB,
  unless your board isolates the two. Leave GND connected.

## Configure and flash

Set `NUM_LEDS` and `MAX_MILLIAMPS` in `src/config.h`. Copy
`src/secrets.example.h` to `src/secrets.h` and enter your Wi-Fi name and
password (2.4 GHz only; git ignores this file). Then with
[PlatformIO](https://platformio.org) installed:

```
pio run -t upload
pio device monitor
```

## Phone control

With the phone on the same Wi-Fi, open `http://ledstrip.local`, or the IP
address shown in the serial monitor if that name doesn't work.

If `secrets.h` is missing or the Wi-Fi can't be reached within 30 seconds, the
ESP32 opens its own hotspot: join `LED-Strip` (password `ledstrip123`, set in
`src/config.h`) and open `http://192.168.4.1`. It retries your Wi-Fi every
3 minutes while nobody is connected to the hotspot.

There is no login: anyone on the same network can control the strip. Do not
expose it to the internet.

## Serial commands (115200 baud)

| Command | Effect |
|---|---|
| `on`, `off` | Turn the strip on or off |
| `mode solid` | Also `rainbow`, `breathe`, `chase`, `fire` |
| `color FF8800` | Colour for solid, breathe and chase |
| `bright 80` | Brightness, 0-255 |
| `speed 30` | Animation cycles per minute, 1-255 |
| `status`, `help` | Show current settings or the command list |

The BOOT button steps through the modes. Settings reset on power-up.

If red and green are swapped, change `GRB` to `RGB` in `src/main.cpp`.
