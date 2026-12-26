# Card Battle

Pokémon card battles between your phone and a small ESP8266 board with a two-colour OLED. You type a
card's number on your phone and tap its picture. The board plays the opponent, keeps the score and
stores your collection.

## Put it on the board

Open `card-battle.ino` in the Arduino IDE. `page.h` opens with it as a second tab.

| Setting | Value |
|---|---|
| Board | NodeMCU 1.0 (ESP-12E Module) |
| Flash Size | 4MB (FS:2MB OTA:~1019KB) |
| Erase Flash | Only Sketch |

Libraries: Adafruit GFX, Adafruit SSD1306 and ArduinoJson (version 7).

The game finds the screen's two pins by itself. It tries IdeaSpark ESP8266 v3.2 boards (SDA 12, SCL 14)
and HW-364 / HW-36A boards (the two swapped) first, then every other likely pair. If the screen stays blank or keeps an
old picture, the Serial Monitor (115200) says whether it was found.

## First use

1. Point your phone's camera at the code on the little screen. It joins the board's own Wi-Fi, `poke1`.
   (If there's another board setting up nearby, this one is `poke2`, and so on.)
2. The setup page should pop up. If not, scan the new code on the screen, or open `http://4.3.2.1`.
3. Pick your home Wi-Fi (2.4 GHz only) and type its password.
4. Put your phone back on your home Wi-Fi, then scan the code or open the address on the little screen.
   `http://cardbattle.local` works on most phones too.

**"Timed out" or "can't be reached"?** On newer Android phones Chrome asks to "connect to nearby devices"
before it will open anything on your own network, and the board counts. Allow it. To change it later, go to
the phone's Settings > Apps > Chrome > Permissions > Nearby devices.

**Wi-Fi setup over USB:** with the board plugged into a PC, run `tools/set-wifi.ps1` in PowerShell and type the
network and password.

While a phone has the page open, the screen says **Pokemon ready!** It goes back to the connect screen when
it hasn't heard from a phone for 30 seconds.

## Setting up a battle

Choose a card for each side, then press **Fight!** Each one can come from your cards, be added by number, or be random:

- **A fair fight** finds a card with similar HP. The phone plays the match 300 times to check that either side could win.
- **Surprise me** can be anything at all.

Random picks from your own cards. Under **More** you can let it use every Pokemon card there is. Those, and
opponents you find online, aren't added to your cards.

## Rules

- You both gain 1 energy a turn. Attacks spend the energy printed on the card.
- **Charge** skips your attack for 1 extra energy.
- `30+` attacks flip a coin for a bonus. `20×` attacks hit 1 to 3 times.
- Attacks with no damage number do what the card says: heal, gain energy, make the other side miss a turn
  (asleep, paralysed, confused or blocked), or hurt it every turn (poison and burns). If that needs a deck or a
  bench, the Pokemon gains a little energy instead.
- Attacks with damage can do one of those as well, or have a price: hurting itself, using up all its energy, or
  resting next turn. "Discard 2 energy" needs no rule, because every attack here uses up its cost.
- Weakness and resistance work as printed. On the phone, **weak** and **resists** turn black when they count in
  this battle, and an attack shows its real damage, like `30 ▸ 60`. You can hide this under **More**.
- Each card type has its own attack effect, on the little screen and on the phone.

To make the attack effects longer or shorter, change `MS_FX` in the sketch and `STEP.fx` in `page.h` to
the same number (thousandths of a second).

Hold the FLASH button for 4 seconds to open the Wi-Fi setup again. Battles are run from the phone.

## Your cards

Every card you play is saved on the board, up to 1,600. They survive power-off and new uploads.
Choosing "All Flash Contents" under Erase Flash, or a different Flash Size, wipes them, so use
**More > Back up to a file** first.

Values are Cardmarket's trend price in pounds. Condition and grading can change them a lot.

## Services the phone uses

| Service | For |
|---|---|
| TCGdex | Card details, pictures, prices |
| PokéAPI sprites on GitHub | Sprites |
| Frankfurter | Exchange rates |
| Google Fonts | The pixel lettering |

None of them needs an account. The board itself never goes online.

## Testing without the board

`node tools/mock-board.js`, then open `http://localhost:8788`. It serves the page from `page.h` and
copies the board's rules, so if you change the rules in the sketch, change them there too. The
attack effects (`fxShape`) and type symbols (`TYPE_ICON`, `SYMBOLS`) are in both `card-battle.ino` and `page.h`.

## Commands over USB

In the Serial Monitor (115200, newline):

| Type | What it does |
|---|---|
| `forget` | Forgets the Wi-Fi and restarts, as if new. Keeps your cards |
| `hotspot` | Opens the setup Wi-Fi, the same as holding the FLASH button for 4 seconds |
| `screen` | Prints what the little screen is showing |

## Pictures of the little screen

`node tools/screenshot.js <board address> screen.svg` saves exactly what it's showing, in its real colours.
Add a number to take several in a row, for catching an animation.

## Changing the phone page

Edit `page.h`, then run `node tools/pack-page.js` before uploading. It squashes the page into `page_gz.h` so
it loads faster. If you skip it, the board notices and sends the full-size page, which still works.

## Licence

Copyright (C) 2026 James Thomsit. The code is free software under the [GNU GPL, version 3](LICENSE): use it,
change it and share it, but if you release a changed version, release its code under the same licence.

This is a non-commercial hobby project. It isn't connected with or endorsed by Nintendo or The Pokemon Company.
Pokemon names, artwork and cards belong to their owners. None are included here: the phone looks them up when
someone plays.
