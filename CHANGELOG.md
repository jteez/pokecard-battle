# Changelog

Built over Christmas 2026. Dates and times are in the commits.

## 0.18.0

Every attack on all 20,254 Pokémon cards was checked against what the game does with it, and the three biggest gaps are filled.

- **Coins are flipped properly.** "Flip 4 coins, 20 damage for each heads" now does exactly that, and so does "until you get tails". It used to make up a bonus
- **Damage for each energy** counts the energy: yours, your rival's, or both. The button works out the real number before you attack
- **Attacks that use up some energy** do. Iron Boulder ex's Power Stomp uses 2 more than it costs, if you have them
- The button says what the damage depends on
- About 6 in 10 attacks now do exactly what's printed, up from about half. Another quarter need a team or a deck
- Cards you've already saved are read again the first time you open Cards. **Refresh the page on your phone first**

## 0.17.0

- **Designed to run on an ESP32 as well,** with or without a screen. It's the same download: choose your board in Arduino, and it
  builds the right version. It hasn't been tried on a real one yet, so please say how it goes
- A new page lists the [compatible boards](docs/boards.md), and the set-up guide covers both

## 0.16.0

Easier to set up, with or without the little screen.

- **The set-up page now waits until the ESP has really joined your Wi-Fi, then shows the game's address,** with a button to copy it. It used to count down, but the phone's sign-in window closes when the set-up Wi-Fi does, so the button at the end was often gone before it could be pressed
- If the password was wrong, the page says so straight away
- **The address is also in your phone's Wi-Fi list for three minutes,** as a network called something like `Pokecard 192.168.0.55`
- Works without a screen: the address is put in the Wi-Fi list each time it starts, until a phone opens the game
- The set-up Wi-Fi picks the channel your own Wi-Fi is likely to use, so your phone is less likely to be dropped while it's joining

## 0.15.0

Closer to the real rules, after a player asked what happens when a burn and a knock-out meet.

- **Poison and burns hurt after every turn,** yours and your rival's. They used to wait until both had attacked, so a burned rival with 20 HP left could still knock you out first. They now do about twice as much over a battle
- **If both are knocked out together, it's a draw.** Neither card gets a win or a loss. You used to win every time
- Fair fights and the prediction before a battle know about both
- **Refresh the page on your phone after updating**

## 0.14.1

Found by playing with real cards, with help from an 11-year-old rules checker.

- **Knock-outs that depend on something now work.** Yveltal ex's Soul Destroyer knocks out a rival with 50 HP or less left, and Mega Darkrai ex's Abyss Eye knocks out one that's asleep, poisoned and so on. They used to give energy instead. The same goes for Lycanroc VMAX, Armaldo, Darkrai-GX and Jynx ex
- The button says what it needs, and shows a black **KO!** when it would work right now
- Your rival waits for the right moment, and never misses it
- Cards you've already saved are read again the first time you open Cards. **Refresh the page on your phone first**, or the old page will say "undefined" on these attacks
- The sort and filter boxes are hidden again until you have some cards

## 0.14.0
Two names for two places: **your collection**, and **the Pokécard universe** for every other card.

When you're choosing a card for a battle, ones that can't fight are greyed out at the end. You can still add one to your
collection, and go straight back to choosing.

## 0.13.9
First public version.

The set-up page has a link to the game, so you can open it without scanning again.

## 0.13.8
The set-up Wi-Fi closes as soon as the ESP is on yours. The little screen then gives your phone a few seconds to go back to
it before showing the code to play.

## 0.13.6
Clearer messages when the connection drops, something goes wrong, or you restore a backup.

## 0.13.5
Messages say "your rival" or "the ESP" instead of "the board".

## 0.13.4
Battles fit on a phone screen without scrolling. The three drop-downs are tucked under one, **Help and log**.

## 0.13.3
A full screen button under **More**, on phones that allow it.

## 0.13.2
A battle left alone for two minutes shows the code to scan, so any phone can carry on where it left off.

## 0.13.1
Random looks at every card there is unless you choose your own, so you can have a good fight with just one card.

## 0.13.0
Called **Pokecard Battle**, named by a young player. Backups made under the old name still work.

Attacks that knock out now do, such as Galarian Slowking V's Word of Ruin, and extra-strong poison is as strong as the
card says. A player spotted the first one, and that led to the second.

## 0.12.1
A fair fight no longer picks a hopeless rival when none of your cards is a good match. It says so, and takes you to the
setting for using every card there is.

## 0.12.0
A new front page, and a new greeting when a phone connects.

## 26 December 2026
- **0.11** Attacks do everything the card says: sleep, poison, healing, and the price of the big ones. Cards with two weaknesses use both
- **0.10** Scan a code to start. The set-up page pops up on modern Android phones
- **0.9** YOU and RIVAL labels, so it's clear who's who
- **0.8** Search by name that forgives spelling, sound effects, and attacks without damage that do what the card says
- **0.7** Pick a card for each side, random fair fights, and coping with bad Wi-Fi

## 25 December 2026
- **0.6** New battle screen: type symbols, real damage on the buttons, and the menu at the top
- **0.5** The first version that was played: card lookup, battles on both screens, attack effects, saved cards and backups
