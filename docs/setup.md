# Set it up

[Back to the front page](../README.md)

## What you need

- An ESP8266 board with a built-in 0.96" yellow and blue OLED, often sold as **HW-364** or **IdeaSpark ESP8266**
- A USB cable that carries data, not just power
- The [Arduino IDE](https://www.arduino.cc/en/software), a phone, and 2.4 GHz Wi-Fi

## Which board?

One board can have three names on it:

| Name | What it is | Where you'll see it |
|---|---|---|
| **HW-364** (ours says HW-364A), **IdeaSpark** | The whole board, with its screen and USB socket | Printed on the board, or in the shop listing |
| **ESP-12F**, **ESP-12E** | The part under the metal cap: the processor, its memory and the Wi-Fi aerial | Printed on the cap |
| **ESP8266** | The processor itself, inside the cap | In the shop listing |

**If the cap says ESP-WROOM-32, or the listing says ESP32, it's the wrong one.** That's a newer processor, and the game
doesn't run on it yet.

So far it's only been tested on an HW-364. IdeaSpark v3.2 boards should work, because the game finds the screen's pins by
itself, but nobody has tried one.

It's been played on Android and iPhone, but only set up from Android so far.

## Put the game on your ESP

1. In the Arduino IDE, add ESP8266 support: **File > Preferences**, and paste this into *Additional boards manager URLs*:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`. Then install **esp8266** in the Boards Manager.
   Built and tested with version 3.1.2.
2. Install three libraries: **Adafruit GFX**, **Adafruit SSD1306** and **ArduinoJson** (version 7).
3. On the front page, choose **Code > Download ZIP** and unzip it. **Rename the folder from `pokecard-battle-main` to
   `pokecard-battle`,** because Arduino needs it to match, then open `pokecard-battle.ino`.
4. Choose these under **Tools**, then upload:

| Setting | Value |
|---|---|
| Board | NodeMCU 1.0 (ESP-12E Module) |
| Flash Size | 4MB (FS:2MB OTA:~1019KB) |
| Erase Flash | Only Sketch |

## First use

<img src="scan-to-start.png" width="240" alt="The little screen, asking you to scan a code to start">

1. Point your phone's camera at the QR code on the little screen. It joins the ESP's own Wi-Fi, `poke1`.
   (If another one is being set up nearby, this one is `poke2`, and so on.)
2. Tap **Sign in to Wi-Fi network** when it appears. If it doesn't, scan the new QR code on the screen.
3. Pick your home Wi-Fi and type its password.
4. `poke1` closes by itself, and your phone goes back to your usual Wi-Fi. If it doesn't, choose it in your phone's
   settings.
5. Tap **Open the game**, or scan the new QR code on the little screen.

<img src="connected.png" width="240" alt="The little screen says: Connected! Wait for your phone to go back to: Your home Wi-Fi. Code to play in 9">

After that, `http://pokecard.local` opens the game on most phones while they're on your Wi-Fi. If yours doesn't know it, scan
the QR code or type the number under it.

**Why does it need my Wi-Fi?** So your phone and your rival can talk to each other. They both have to be on the same
network. Your phone also uses it to look up cards on the internet, but the ESP never goes online itself.

The set-up Wi-Fi has no password, so set it up somewhere you'd be happy typing your Wi-Fi password.

## If something doesn't work

**The phone says "timed out" or "can't be reached".** On newer Android phones, Chrome asks to "connect to nearby devices"
before it opens anything on your own network, and the ESP counts. Allow it. To change it later, go to
Settings > Apps > Chrome > Permissions > Nearby devices.

**The little screen stays blank, or keeps an old picture.** Open the Serial Monitor at 115200. It says whether the screen
was found.

**The computer can't see the ESP.** Try another USB cable. Many only carry power.

## Changing the Wi-Fi

Hold the FLASH button for 4 seconds to open `poke1`, then follow **First use** again. The ESP keeps your old Wi-Fi until
you save a new one.

If your Wi-Fi goes away, `poke1` opens by itself after 30 seconds, and closes again when the Wi-Fi is back.

## Keeping your cards safe

Cards survive power cuts and uploads. Choosing "All Flash Contents" or a different Flash Size wipes them, so use
**More > Back up to a file** first.
