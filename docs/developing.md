# Work on it

[Back to the front page](../README.md)

**No ESP?** Run `node tools/mock-board.js` and open `http://localhost:8788`. It pretends to be one, and
`FLAKY=0.3` makes it drop replies like bad Wi-Fi.

**Changing the page:** edit `page.h`, then run `node tools/pack-page.js` before uploading. If you forget, the ESP
notices and sends the full-size page.

## Keep these in step

| What | Where |
|---|---|
| Battle rules | `pokecard-battle.ino`, `tools/mock-board.js`, and `playTurn()` in `page.h` |
| Attack effects (`fxShape`) and type symbols | `pokecard-battle.ino` and `page.h` |
| Animation times | `MS_...` in `pokecard-battle.ino`, `STEP` in `page.h` |

If `toBattle()` in `page.h` learns to read more from a card, add one to `RULES`, and saved cards are read again.

## Commands over USB

In the Serial Monitor, at 115200 with newline:

| Type | What it does |
|---|---|
| `forget` | Forgets the Wi-Fi and restarts, as if new. Keeps your cards |
| `hotspot` | Opens the set-up Wi-Fi |
| `screen` | Prints what the little screen is showing |

## Pictures of the little screen

`node tools/screenshot.js <its address> screen.svg` saves exactly what it's showing. Add a number to take several in a row.

## The set-up Wi-Fi

Android only shows "Sign in to Wi-Fi network" if its internet check gets redirected. With the ESP at the usual 192.168.4.1,
our phone looked up the check's address but never asked for the page. At 4.3.2.1 it did.
