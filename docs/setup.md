# Set it up

[Back to the front page](../README.md)

## What you need

- One of these:
  - **An ESP8266 board with a built-in 0.96" yellow and blue screen,** often sold as **HW-364** or **IdeaSpark ESP8266**.
    This is the one it's made and tested on
  - **An ordinary ESP32 board,** with or without a screen. The game is designed to run on one, but it hasn't been tried yet
- A USB cable that carries data, not just power
- The [Arduino IDE](https://www.arduino.cc/en/software), a phone, and 2.4 GHz Wi-Fi

## Which board?

**Look at the metal cap.** ESP-12F or ESP-12E is an **ESP8266**. ESP-WROOM-32 is an **ESP32**. Some of the steps below are
different for each, so it's worth knowing before you start.

[Compatible boards](boards.md) has the full list, what works so far, and what you miss without a screen.

It's been played on Android and iPhone, but only set up from Android so far.

## Put the game on your ESP

**Get the game**

1. On the [project's main page](https://github.com/jteez/pokecard-battle), press the green **Code** button, choose **Download ZIP**,
   then unzip it.
2. **Rename the folder** from `pokecard-battle-main` to `pokecard-battle`. Arduino needs the folder and the file inside it to
   have the same name. If it offers to make the folder for you, say no, because it leaves the other files behind.
3. Open the Arduino IDE. Choose **File > Open**, go into that folder, and pick `pokecard-battle.ino`.

**Get Arduino ready** (only needed once)

4. Choose **File > Preferences**, and paste the address for your board into *Additional boards manager URLs*:

   | Board | Address |
   |---|---|
   | ESP8266 | `https://arduino.esp8266.com/stable/package_esp8266com_index.json` |
   | ESP32 | `https://espressif.github.io/arduino-esp32/package_esp32_index.json` |

5. Choose **Tools > Board > Boards Manager**, and install the one for your board:
   - **ESP8266:** search for `esp8266`, and choose version **3.1.2**
   - **ESP32:** search for `esp32`, pick the one **by Espressif Systems**, and choose version **3.0.7**. It's a big download, so
     give it time
6. Choose **Tools > Manage Libraries**, and install **Adafruit GFX Library**, **Adafruit SSD1306** and **ArduinoJson**
   (version 7). If it asks about installing other libraries they need, say yes.

**Upload it**

7. Plug the ESP into your computer.
8. Under **Tools**, choose these:

| Setting | ESP8266 | ESP32 |
|---|---|---|
| Board | NodeMCU 1.0 (ESP-12E Module) | ESP32 Dev Module |
| Port | The one that appears when you plug it in | The same |
| Flash Size | 4MB (FS:2MB OTA:~1019KB) | Leave it as it is |
| Erase Flash | Only Sketch | Leave it as it is |

9. Press **Upload**, the arrow at the top left. It takes a few minutes the first time.
   **On an ESP32,** if it stops at "Connecting...", hold the **BOOT** button until it carries on.

**It's worked when** the little screen says "Scan to start". Without a screen, look in your phone's Wi-Fi settings for a new
network called `poke1`.

## First use, with a screen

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

## First use, without a screen

1. In your phone's Wi-Fi settings, join **`poke1`**.
2. Tap **Sign in to Wi-Fi network** when it appears. If it doesn't, open your browser and go to `4.3.2.1`.
3. Pick your home Wi-Fi and type its password.
4. Wait a few seconds. The page shows the game's address, a number like `192.168.0.55`. Tap **Copy it**.
5. `poke1` closes by itself, and your phone goes back to your usual Wi-Fi. If it doesn't, choose it in your phone's settings.
6. Open your browser, paste the address, and save it as a bookmark.

**Missed the address, or forgotten it?** Look in your phone's Wi-Fi list for a network called something like
`Pokecard 192.168.0.55`. Don't join it, just read the number. It's there for three minutes each time you switch the ESP on,
until a phone opens the game.

## After that

`http://pokecard.local` opens the game on most phones while they're on your Wi-Fi. If yours doesn't know it, scan the QR code,
or type the number.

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
help, your computer may need the driver for the board's USB chip. On an HW-364, that's a CH340. On an ELEGOO ESP32, it's a
[CP2102](https://www.silabs.com/developers/usb-to-uart-bridge-vcp-drivers).

**`poke1` doesn't appear.** Give it half a minute, because it looks for your Wi-Fi first. Then open the Serial Monitor at
115200 and press the board's reset button (RST or EN). It says what it's doing.

**Arduino says it can't find `page.h`.** The folder wasn't renamed, or only one file was moved. Unzip it again and start
from step 2.

## Changing the Wi-Fi

Hold the FLASH button (BOOT on an ESP32) for 5 seconds to open `poke1`, then follow **First use** again. The ESP keeps your old Wi-Fi until
you save a new one.

If your Wi-Fi goes away, `poke1` opens by itself after 30 seconds, and closes again when the Wi-Fi is back.

## Keeping your cards safe

Cards survive power cuts and uploads. Choosing "All Flash Contents", a different Flash Size or, on an
ESP32, a different Partition Scheme wipes them, so use
**More > Back up to a file** first.
