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

**Get the game**

1. On the [front page](../README.md), choose **Code > Download ZIP**, then unzip it.
2. **Rename the folder** from `pokecard-battle-main` to `pokecard-battle`. Arduino needs the folder and the file inside it to
   have the same name. If it offers to make the folder for you, say no, because it leaves the other files behind.
3. Open the Arduino IDE. Choose **File > Open**, go into that folder, and pick `pokecard-battle.ino`.

**Get Arduino ready** (only needed once)

4. Choose **File > Preferences**, and paste this into *Additional boards manager URLs*:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`
5. Choose **Tools > Board > Boards Manager**, search for `esp8266`, and install it. The game was built with version 3.1.2.
6. Choose **Tools > Manage Libraries**, and install **Adafruit GFX Library**, **Adafruit SSD1306** and **ArduinoJson**
   (version 7). If it asks about installing other libraries they need, say yes.

**Upload it**

7. Plug the ESP into your computer.
8. Under **Tools**, choose these:

| Setting | Value |
|---|---|
| Board | NodeMCU 1.0 (ESP-12E Module) |
| Port | The one that appears when you plug the ESP in |
| Flash Size | 4MB (FS:2MB OTA:~1019KB) |
| Erase Flash | Only Sketch |

9. Press **Upload**, the arrow at the top left. It takes a minute or two.

**It's worked when the little screen says "Scan to start".**

## First use

<img src="pictures/scan-to-start.png" width="240" alt="The little screen, asking you to scan a code to start">

1. Point your phone's camera at the QR code on the little screen. It joins the ESP's own Wi-Fi, `poke1`.
   (If another one is being set up nearby, this one is `poke2`, and so on.)
2. Tap **Sign in to Wi-Fi network** when it appears. If it doesn't, scan the new QR code on the screen.
3. Pick your home Wi-Fi and type its password.
4. Wait a few seconds. The page shows the game's address, a number like `192.168.0.55`, with a button to copy it. If the
   password was wrong, it says so and you can try again.
5. `poke1` then closes by itself, and your phone goes back to your usual Wi-Fi. If it doesn't, choose it in your phone's
   settings.
6. Scan the new QR code on the little screen, or open your browser and type the address.

**Missed the address?** For three minutes it's in your phone's Wi-Fi list too, as a network called something like
`Pokecard 192.168.0.55`. Don't join it, just read the number.

<img src="pictures/connected.png" width="240" alt="The little screen says: Connected! Wait for your phone to go back to: Your home Wi-Fi. Code to play in 9">

After that, `http://pokecard.local` opens the game on most phones while they're on your Wi-Fi. If yours doesn't know it, scan
the QR code or type the number under it.

**Why does it need my Wi-Fi?** So your phone and your rival can talk to each other. They both have to be on the same
network. Your phone also uses it to look up cards on the internet, but the ESP never goes online itself.

The temporary 'set-up' Wi-Fi has no password, so set it up somewhere you'd be happy typing your Wi-Fi password.

## If something doesn't work

**The phone says "timed out" or "can't be reached".** On newer Android phones, Chrome asks to "connect to nearby devices"
before it opens anything on your own network, and the ESP counts. Allow it. To change it later, go to
Settings > Apps > Chrome > Permissions > Nearby devices.

**The little screen stays blank, or keeps an old picture.** Open the Serial Monitor at 115200. It says whether the screen
was found.

**No port appears when you plug the ESP in.** Try another USB cable first, because many only carry power. If that doesn't
help, your computer may need the driver for the board's USB chip. On ours, that's a CH340.

**Arduino says it can't find `page.h`.** The folder wasn't renamed, or only one file was moved. Unzip it again and start
from step 2.

## Changing the Wi-Fi

Hold the FLASH button for 5 seconds to open `poke1`, then follow **First use** again. The ESP keeps your old Wi-Fi until
you save a new one.

If your Wi-Fi goes away, `poke1` opens by itself after 30 seconds, and closes again when the Wi-Fi is back.

## Keeping your cards safe

Cards survive power cuts and uploads. Choosing "All Flash Contents" or a different Flash Size wipes them, so use
**More > Back up to a file** first.
