# Pokecard Battle

### The whole Pokémon card universe. One tiny opponent.

Battle your real Pokémon TCG cards against a rival that lives inside a tiny Wi-Fi enabled, USB-powered board with a
retro two-colour screen. Look up any of 21,000 cards on your phone, fight with sound and animation on both screens, and
see what your collection is worth. **No app, no account, no paywall.**

![Real cards on the table, the same cards on the phone, and one of them on the little screen](docs/pictures/halo-to-come.svg)

<p align="center">
<img src="docs/pictures/pick-a-card.jpg" width="180" alt="A phone showing a collection of cards and their prices. Above it, the little screen shows Gengar and says: Now pick your card to fight me!">&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;<img src="docs/pictures/one-attack.webp" width="180" alt="A battle playing on both screens. Gengar attacks, then Charizard knocks it out in a burst of flames.">
</p>

There are loads of ways to play:

- **Strictly your own cards.** Add the ones you really own, keep a running total of what they're worth, and battle them
  against each other
- **Your card against the world.** Find it a fair match from every Pokémon card there is, or hit **Surprise me** and take
  your chances
- **The fight you've always wanted.** Choose any card as your rival, whether you own it or not
- **No cards? No problem.** Let the game pick for both sides

Imagine a Tamagotchi that you battle instead of feed. Your phone is the controller, and **your rival lives inside the
ESP board.** It all runs on a Wi-Fi enabled processor smaller than a stamp, which hosts the whole game server *and*
controls how your rival fights back.

## What you get

<p align="center"><img src="docs/pictures/close-up.jpg" width="300" alt="The board close up. Its little yellow and blue screen says: A challenger appears! Phone found! Pick a card to start"></p>

- **Any of 21,000 real cards.** Just type the name. It copes with spelling mistakes
- **Real attacks, read from the card.** Energy, weakness, sleep, poison, coin flips and knock-outs
- **Fair really means fair.** Two cards with the same HP can still be hopelessly one-sided. So your phone plays 300
  lightning-quick practice matches against each possible rival, and picks one you could beat. It takes a second or two
- **What's your collection worth?** Every card shows its current price, with a running total. It's a guide, not a
  valuation, because condition makes a big difference
- **Your rival never forgets.** It keeps up to 1,600 cards, with every win and loss, and remembers them all between
  power-downs

## Make your own

You need an ESP8266 board with a built-in 0.96" yellow and blue screen, sold as **HW-364** or **IdeaSpark ESP8266**,
a USB cable that carries data, and the free [Arduino IDE](https://www.arduino.cc/en/software).

**Check it says ESP8266, not ESP32.** Shops sell both with the same kind of screen, and the game doesn't run on an ESP32
yet. [What the names mean](docs/setup.md#which-board)

1. Download this project into a folder called `pokecard-battle`, and open `pokecard-battle.ino` in the
   Arduino IDE
2. Add ESP8266 support and three libraries, choose your board, and upload
3. Once it boots, scan the QR code on the little screen with your phone, then enter your home Wi-Fi name and password
4. Once your phone is back on the same Wi-Fi, scan the new QR code and start fighting

<p align="center"><img src="docs/scan-to-start.png" width="220" alt="The little screen with a QR code. It says: Scan to start. Join my Wi-Fi: poke1"></p>

**[Full instructions, step by step](docs/setup.md)**

## How it works

The ESP has just 80 KB of working memory (RAM), and 4 MB of storage for the game and your cards. So the phone does the
heavy lifting.

```mermaid
flowchart LR
  T[(TCGdex<br>PokéAPI)] <--> B
  subgraph P[Your phone]
    A[Enter a card<br>to look up] --> B[Fetch its details,<br>picture and sprite]
    B --> C[Shrink the sprite to<br>48x48 dots, one colour]
    U[Battle screen, controls,<br>sounds and settings]
  end
  subgraph E["Your rival, the ESP8266"]
    H[(Saved cards<br>and scores)] <--> F[Rules and rival]
    F --> G[Little screen]
  end
  C -->|once per card| H
  U <-->|every move| F
```

Some of the fun problems along the way:

- **A whole game in 33 KB.** It's one web page, squashed and served by the ESP
- **Sprites that stay readable in one colour.** Three tones from a checkerboard dither, in 288 bytes
- **Fading on a screen that can't dim.** Pixels switch off in an even pattern
- **Bad Wi-Fi never costs you a turn.** Moves are numbered, so the phone can safely ask again
- **Codes to scan, drawn by the ESP,** small enough for a strip of screen 48 dots high
- **Getting "Sign in to Wi-Fi" to pop up.** Phones are fussy about networks they don't know. On ours, the trick was giving
  the ESP the address 4.3.2.1 instead of the usual 192.168.4.1

## How it started

<p align="center"><img src="docs/pictures/hoodie.jpg" width="420" alt="Two hands in front of a Commodore Christmas hoodie, one holding the phone and the other the board. Both screens show Charizard against Genesect"></p>

Christmas Day 2026. A love for all things retro, a Commodore Christmas hoodie, a [Barcode
Battler](https://en.wikipedia.org/wiki/Barcode_Battler) spotted in a charity shop for £10, a young cousin who loves
Pokémon, and a chat with his dad about ESP projects.

The Barcode Battler turned the barcodes on your shopping into fighters. What if this did the same with your cards?

The first battle was won that evening.

## Good to know

- **Tested on one board so far:** an HW-364, with an Android phone. If you get it going on something else, please open an
  issue and say so
- **It isn't the full card game.** There's no deck or bench, so attacks that need one give a little energy instead
- **Your phone needs the internet** to look up new cards and prices. Battles between saved cards work without it
- **Anyone on your Wi-Fi can play with your ESP,** change your cards, etc. Pairing it with one phone, and locking it, is
  on the to-do list, so that your collection is really yours

## Read more

| | |
|---|---|
| [Set it up](docs/setup.md) | Putting the game on your ESP, first use, and what to do if something doesn't work |
| [How to play](docs/how-to-play.md) | The rules, and how they differ from the real card game |
| [Work on it](docs/developing.md) | Running it without an ESP, and what to keep in step |
| [What's changed](CHANGELOG.md) | Version by version |

## How it was made

The idea, product development and testing are mine. Claude, Anthropic's AI, wrote most of the code to my brief.

Getting to this starting point took dozens of rounds of building, testing on the real thing and refining, with its
first player, aged 11, testing the rules, finding flaws and even settling the name along the way. The hard part was
deciding what to build, what to leave out, and what wasn't good enough yet.

I'm looking forward to your [suggestions](https://github.com/jteez/pokecard-battle/issues) and to making it better,
though I can't promise how much time I'll have to make updates.

James Thomsit

## Licence and thanks

Copyright (C) 2026 James Thomsit. Free software under the [GNU GPL, version 3](LICENSE): use it, change it and share
it, but if you share a changed version, share its code under the same licence. If that doesn't suit your
project, get in touch.

This is a non-commercial fan project. It isn't connected with or endorsed by Nintendo, Creatures, GAME FREAK or The
Pokémon Company. Pokémon names, artwork, sounds and cards belong to them. The game comes with no card
pictures, sprites or sounds. The photos here just show it running.

Card details, pictures and prices come from [TCGdex](https://tcgdex.dev), sprites and cries from
[PokéAPI](https://pokeapi.co), and exchange rates from [Frankfurter](https://frankfurter.dev). Prices are Cardmarket's
trend price in pounds. The lettering is Press Start 2P and VT323. Thank you to all of them, and to the people behind the
ESP8266 Arduino core, Adafruit's display libraries and ArduinoJson.
