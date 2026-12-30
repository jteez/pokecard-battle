# Compatible boards

[Back to the front page](../README.md) · [Set it up](setup.md)

There's one version of the game for all of these. You pick your board in Arduino, and it builds the right one.

| Board | Processor | Screen | Status |
|---|---|---|---|
| **HW-364** or HW-364A | ESP8266 | Built in, yellow and blue | **Working.** This is the one it's made on |
| **IdeaSpark ESP8266** v3.2 | ESP8266 | Built in, yellow and blue | Should work. Nobody has tried it yet |
| **ELEGOO ESP-32**, and other ordinary ESP32 boards | ESP32 | None | Designed for it, but **not tried on a real one yet** |
| **IdeaSpark ESP32** with a 0.96" screen | ESP32 | Built in | Designed for it, but **not tried on a real one yet** |

A board is only listed as working once somebody has played a whole battle on it. **If you try one, please
[tell us how it went](https://github.com/jteez/pokecard-battle/issues),** even if it was perfect.

## Which one have I got?

One board can have three names on it:

| Name | What it is | Where you'll see it |
|---|---|---|
| **HW-364**, **IdeaSpark**, **ELEGOO** | The whole board, with its USB socket | Printed on the board, or in the shop listing |
| **ESP-12F**, **ESP-12E**, **ESP-WROOM-32** | The part under the metal cap: the processor, its memory and the Wi-Fi aerial | Printed on the cap |
| **ESP8266**, **ESP32** | The processor itself, inside the cap | In the shop listing |

ESP-12F and ESP-12E mean ESP8266. ESP-WROOM-32 means ESP32. The newer ESP32-S3, C3 and similar are different processors,
and the game hasn't been set up for those.

## Do I need the screen?

No. Everything you need to play is on your phone: both sides, the attacks, the sounds and your collection. The little screen
is where your rival lives, though, so without one you miss:

- your rival's side of the fight, with its own animations
- the codes to scan, so you type an address once instead

## What's different about each one

| | ESP8266 | ESP32 |
|---|---|---|
| Boards manager address | `https://arduino.esp8266.com/stable/package_esp8266com_index.json` | `https://espressif.github.io/arduino-esp32/package_esp32_index.json` |
| Search the Boards Manager for | `esp8266` by ESP8266 Community | `esp32` by Espressif Systems |
| Version it was built with | 3.1.2 | 3.0.7 |
| Board to choose | NodeMCU 1.0 (ESP-12E Module) | ESP32 Dev Module |
| Other settings | Flash Size: 4MB (FS:2MB OTA:~1019KB) | None |
| Button to change the Wi-Fi | FLASH | BOOT |
| USB driver, if no port appears | CH340 on an HW-364 | CP2102 on an ELEGOO |
| Room for | 1,600 cards | About 1,350 cards |
| Screen pins (SDA / SCL) | Found by itself. 14 / 12 on an HW-364, 12 / 14 on an IdeaSpark | Found by itself, if they're 21 / 22 or 5 / 4 |

**Adding your own screen?** It needs to be a 0.96" SSD1306 with four pins, 128 x 64 dots. Connect it to the pins above, and
the game finds it when it starts.
