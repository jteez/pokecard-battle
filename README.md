# Pokecard Battle

**Your real Pokémon cards, up against a rival that lives in a tiny screen.**

Look up a card on your phone, and it goes into battle against a small, cheap board with its own display. The
board plays the other side: it picks its moves, shows the fight in two colours, keeps the score and remembers
your collection.

<img src="docs/scan-to-start.png" width="332" alt="The little screen, asking you to scan a code to start">

It started on Christmas Day 2026, with a young cousin who loves Pokémon and a
[Barcode Battler](https://en.wikipedia.org/wiki/Barcode_Battler) spotted in a charity shop. The first battle was won
that evening, and the name was that cousin's idea.

- **Any of 21,000 real cards** from the Pokémon Trading Card Game. Type a name, and it copes with spelling mistakes
- **Real attacks:** damage, energy costs, weakness, sleep, poison and coin flips, read from the card
- **Fair fights:** your phone plays the match 300 times first, to find a rival you could beat
- **Two screens in step,** with an effect for each of the 11 types, and sounds
- **See what your collection is worth.** Every card shows its current price, with a running total. It's a guide, not a
  valuation, because condition makes a big difference
- **Keeps up to 1,600 cards** on the board, with their wins and losses
- **No app, no account, no paywall.** The board is both your rival and the host: it serves the whole game to your
  phone's browser. Your phone needs the internet to look up new cards and prices, but battles between saved cards work without it

## What you need

- An ESP8266 board with a built-in 0.96" yellow and blue OLED, often sold as **HW-364** or **IdeaSpark ESP8266**
- A USB cable that carries data, not just power
- The [Arduino IDE](https://www.arduino.cc/en/software), a phone, and 2.4 GHz Wi-Fi

> **Tested on one board so far:** an HW-364, with an Android phone. IdeaSpark v3.2 boards should work, because
> the game finds the screen's pins by itself, but nobody has tried one. iPhones haven't been tried either. If you
> get it going on something else, please open an issue and say so.

## Put it on the board

1. In the Arduino IDE, add ESP8266 support: **File > Preferences**, and paste this into *Additional boards manager URLs*:
   `https://arduino.esp8266.com/stable/package_esp8266com_index.json`. Then install **esp8266** in the Boards Manager.
   Built and tested with version 3.1.2.
2. Install three libraries: **Adafruit GFX**, **Adafruit SSD1306** and **ArduinoJson** (version 7).
3. Download this project into a folder called `pokecard-battle` (the name matters to Arduino), and open `pokecard-battle.ino`.
4. Choose these under **Tools**, then upload:

| Setting | Value |
|---|---|
| Board | NodeMCU 1.0 (ESP-12E Module) |
| Flash Size | 4MB (FS:2MB OTA:~1019KB) |
| Erase Flash | Only Sketch |

If the screen stays blank or keeps an old picture, open the Serial Monitor at 115200. It says whether the screen was found.

## First use

1. Point your phone's camera at the code on the little screen. It joins the board's own Wi-Fi, `poke1`.
   (If another board is setting up nearby, this one is `poke2`, and so on.)
2. Tap **Sign in to Wi-Fi network** when it appears. If it doesn't, scan the new code on the screen.
3. Pick your home Wi-Fi and type its password.
4. Put your phone back on your home Wi-Fi, and scan the code again. That opens the game.

**"Timed out" or "can't be reached"?** On newer Android phones, Chrome asks to "connect to nearby devices" before
it opens anything on your own network, and the board counts. Allow it. To change it later, go to
Settings > Apps > Chrome > Permissions > Nearby devices.

**Changing Wi-Fi:** hold the board's FLASH button for 4 seconds. If your Wi-Fi goes away, `poke1` opens by itself
after 30 seconds, and closes again when the Wi-Fi is back.

The set-up Wi-Fi has no password, so set it up somewhere you'd be happy typing your Wi-Fi password.

## How to play

Choose a card for each side, then press **Fight!** Each can come from your cards, be looked up, or be random. You only need one card of
your own to start: the game can find it a fair rival from every card there is.

- You both gain 1 energy a turn. Attacks spend the energy printed on the card
- **Charge** skips your attack for 1 extra energy
- `30+` attacks flip a coin for a bonus. `20×` attacks hit 1 to 3 times
- **Weak** and **resists** turn black when they count in this battle. A button shows what an attack will really do, like `30 ▸ 60`
- Attacks can put the other side to sleep, poison it, heal, or have a price, such as hurting the attacker

Walk away from a battle and the board keeps it. After two minutes it shows the code to scan again, and any phone on
your Wi-Fi can carry on. For now that means anyone on your Wi-Fi can play with it, or change your cards.

It isn't the full card game. There's no deck or bench, so attacks that need one give a little energy instead, and
"more damage for each..." attacks just do their basic damage.

## How it works

```mermaid
flowchart LR
  C[Your card] --> P
  subgraph P[Phone browser]
    A[Looks up the card] --> B[Shrinks the picture to 48x48 dots, one colour]
  end
  T[(TCGdex<br>PokéAPI)] --> A
  B -->|288 bytes| E
  subgraph E[ESP8266 board]
    F[Rules and rival] --> G[Little screen]
    F --> H[(Saved cards)]
  end
  F <-->|every move| P
```

The phone does the heavy lifting, because the chip has about 80 KB of memory. Some of the interesting parts:

- **The whole game is one page**, squashed into 32 KB and served from the board
- **Sprites stay readable in one colour**: three tones, made with a checkerboard dither, in 288 bytes
- **Fading on a screen that can't dim**: pixels switch off in an even pattern
- **A lost reply never costs you a turn.** Moves are numbered, so the phone can safely ask again on bad Wi-Fi
- **QR codes drawn by the board**, small enough for a 48-pixel strip of screen
- **The set-up page pops up on modern Android phones.** That needed a hotspot at 4.3.2.1 instead of 192.168.4.1.
  With the usual address, the phone looked up its internet check but never asked for the page

## Working on it

**No board?** Run `node tools/mock-board.js` and open `http://localhost:8788`. It pretends to be the board, and
`FLAKY=0.3` makes it drop replies like bad Wi-Fi.

**Changing the page:** edit `page.h`, then run `node tools/pack-page.js` before uploading. If you forget, the board
notices and sends the full-size page.

**Keep these in step:**

| What | Where |
|---|---|
| Battle rules | `pokecard-battle.ino`, `tools/mock-board.js`, and `playTurn()` in `page.h` |
| Attack effects (`fxShape`) and type symbols | `pokecard-battle.ino` and `page.h` |
| Animation times | `MS_...` in `pokecard-battle.ino`, `STEP` in `page.h` |

**Pictures of the little screen:** `node tools/screenshot.js <board address> screen.svg`. Add a number to take
several in a row.

**Commands over USB** (Serial Monitor, 115200, newline):

| Type | What it does |
|---|---|
| `forget` | Forgets the Wi-Fi and restarts, as if new. Keeps your cards |
| `hotspot` | Opens the set-up Wi-Fi |
| `screen` | Prints what the little screen is showing |

**Your cards** survive power cuts and uploads. Choosing "All Flash Contents" or a different Flash Size wipes them, so
use **More > Back up to a file** first.

## Where the data comes from

The phone looks these up while you play. None needs an account, and the board itself never goes online.

| Service | For |
|---|---|
| [TCGdex](https://tcgdex.dev) | Card details, pictures and prices |
| [PokéAPI](https://pokeapi.co) | Sprites and cries |
| [Frankfurter](https://frankfurter.dev) | Exchange rates |
| [Google Fonts](https://fonts.google.com) | The lettering: Press Start 2P and VT323 |

Prices are Cardmarket's trend price in pounds. Condition and grading can change them a lot.

## How AI was used

Most of the code was written by Claude, Anthropic's AI model, working in Claude Code. James Thomsit had the idea,
decided what to build and what to leave out, tested it on the real board, and sent plenty of it back to be done again. The commits credit both.

## Licence

Copyright (C) 2026 James Thomsit. Free software under the [GNU GPL, version 3](LICENSE): use it, change it and share
it, but if you share a changed version, share its code under the same licence. If that doesn't suit your
project, get in touch.

This is a non-commercial fan project. It isn't connected with or endorsed by Nintendo, Creatures, GAME FREAK or The
Pokémon Company. Pokémon names, artwork, sounds and cards belong to them. No card pictures, sprites or sounds are
included here.

Thank you to the people behind TCGdex, PokéAPI, the ESP8266 Arduino core, Adafruit's display libraries and ArduinoJson.
