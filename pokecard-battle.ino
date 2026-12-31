// Pokecard Battle - Pokemon card battles between your phone and an ESP8266 or ESP32.
// Copyright (C) 2026 James Thomsit
// SPDX-License-Identifier: GPL-3.0-only
//
// The phone looks cards up, makes the sprite and shows the battle. The board is the opponent: it
// keeps the score, picks its own moves, draws the OLED and stores the card collection in flash.
//
// BEFORE UPLOADING (Arduino IDE)
//   Pick your board under Tools > Board. This one sketch builds for either (board.h holds the differences).
//   ESP8266:    "NodeMCU 1.0 (ESP-12E Module)"   - an ESP-12F is the same chip
//               Flash Size "4MB (FS:2MB OTA:~1019KB)", where the 2 MB is where the cards live
//               Erase Flash "Only Sketch"        - "All Flash Contents" wipes your cards
//   ESP32:      "ESP32 Dev Module", with the usual settings
//   Libraries:  Adafruit GFX, Adafruit SSD1306, ArduinoJson (version 7)
//
// SCREEN:    optional. Its pins are found automatically at start-up. IdeaSpark ESP8266 v3.2 is SDA=12, SCL=14;
//            HW-364 boards are the other way round. Add a pair to OLED_PINS in board.h for any other board.
//
// FIRST USE: scan the code on the screen, or join the "poke1" Wi-Fi on your phone. Choose your home
//            Wi-Fi (2.4 GHz), go back to it on your phone, then scan the code again to play.
//            If Chrome says the page timed out, allow it to use "nearby devices" (see README.md).
//
// FLASH BUTTON (BOOT on an ESP32): hold 5 seconds (it counts from 4) to open the Wi-Fi setup hotspot again. Battles are run from the phone.

#include "board.h"
#include <WiFiUdp.h>
#include <EEPROM.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <ArduinoJson.h>
#include "page.h"
#include "page_gz.h"

#define FW_VERSION "0.18.0"

#define BUTTON_PIN 0        // the FLASH button, or BOOT on an ESP32

#define HOST_NAME "pokecard"     // http://pokecard.local

// --- Wi-Fi timing ---
#define AP_AFTER_MS       30000   // no Wi-Fi for this long -> open the setup hotspot
#define AP_RETRY_MS       60000   // with the hotspot up, retry the saved network this often
#define AP_LINGER_MS      4000    // on your Wi-Fi this long -> close the hotspot, so the phone goes back to that Wi-Fi too
#define AP_READ_MS        12000   // but first give a phone on the set-up page this long to read the game's address
#define SETTLE_MS         7000    // then wait this long for the phone to change Wi-Fi before showing the code to play
#define AP_NAMED_MS       180000  // after set-up, a hotspot named after the address stays in the phone's Wi-Fi list this long
#define AP_HOLD_MS        180000  // hotspot opened with the button stays up this long
#define JOIN_TIMEOUT_MS   20000
#define SAVE_RETRY_MS     10000
#define SAVE_RETRY_FOR_MS 120000

#define RESULT_MS         60000   // how long "You win" stays before the ready screen comes back
#define SEND_PATIENCE_MS  8000    // how long to wait on a poor Wi-Fi link before giving up on a reply
#define PHONE_GONE_MS     30000   // no word from the phone page for this long -> back to the connect screen
#define BATTLE_WAIT_MS    120000  // the same during a battle, which is kept so any phone can carry on with it

// --- Battle ---
#define MAX_ENERGY   8
#define MAX_ATTACKS  4
#define SPRITE_W     48
#define SPRITE_H     48
#define SPRITE_BYTES (SPRITE_W / 8 * SPRITE_H)   // 288

// How long each step shows. The phone uses the same numbers (page.h, STEP) to stay in time.
#define MS_ENTER 1600
#define MS_SAY   500
#define MS_FX    2000    // attack effect, including the fades. Bigger = slower and longer
#define MS_FADE  300     // how long the target takes to fade down, and back up again
#define MS_BLOW  1300
#define MS_SHAKE 1100    // the wobble after a hit (part of MS_BLOW)
#define MS_KO    1800

// --- Card storage ---
// Cards are 1 KB records, 8 to a file, because a LittleFS file uses at least one 8 KB block.
#define REC_SIZE        1024
#define CARDS_PER_FILE  8
#define MAX_CARDS       1600
#define CARD_MAGIC      0xCA4D0001

enum AttackKind { KIND_FIXED = 0, KIND_PLUS = 1, KIND_TIMES = 2, KIND_SPECIAL = 3 };

// What an attack does apart from its damage. The phone works it out from the card's text, so this list
// matches special() and extra() in page.h. The order matters: 3-6 cost the other side a turn, 7-8 hurt
// it every turn, 9-11 are the price of a big attack, 12 knocks out at once, and 13
// at the end of the other side's next turn. 14 and 15 only knock out if the other side is low on HP,
// or asleep, poisoned and so on.
enum Effect { EF_NONE, EF_HEAL, EF_ENERGY, EF_ASLEEP, EF_PARALYSED, EF_CONFUSED, EF_BLOCKED, EF_POISONED, EF_BURNED,
              EF_HURTS_SELF, EF_DRAINS, EF_RESTS, EF_KO, EF_DOOM, EF_KO_LOW, EF_KO_ILL };
enum Flip { FLIP_NONE, FLIP_HEADS, FLIP_OR_FAIL, FLIP_TAILS };   // on heads, the whole attack fails on tails, on tails

struct Special {
  uint8_t effect;    // Effect
  uint8_t flip;      // Flip
  uint16_t amount;   // HP or energy. EF_RESTS: 0 = no attack next turn, 1 = just not the same one.
                     // EF_KO: how many coins must all be heads, if there are any.
                     // EF_KO_LOW: knocks out at this much HP or less. EF_KO_ILL: 1 = only if asleep
};

struct Attack {
  char name[28];
  uint16_t damage;
  uint8_t cost;      // energy
  uint8_t kind;      // AttackKind
};

// Damage that grows, and energy used up as well as the cost. Matches grows() and burnsUp() in page.h
enum Grows { BY_NOTHING, BY_COINS, BY_COINS_UNTIL_TAILS, BY_COIN_EACH_ENERGY, BY_ENERGY, BY_SPARE_ENERGY, BY_THEIR_ENERGY, BY_ALL_ENERGY };
struct Growth {
  uint8_t by;        // Grows
  uint8_t count;     // BY_COINS: how many
  uint16_t per;      // damage for each heads, or each energy
  uint16_t cap;      // the most it can add, 0 = no limit
  uint8_t uses;      // energy it uses up, besides what it costs
  uint8_t usesOn;    // 0 = always, otherwise FLIP_HEADS or FLIP_TAILS
};

struct CardBody {
  uint32_t magic;
  uint32_t key;      // from id + variant; 0 = empty slot
  uint32_t pence;    // value when last looked up
  uint32_t priceAt;  // unix time of that value
  uint16_t hp, dex, wins, losses;
  int16_t  weakVal, resVal;
  uint8_t  weakMul;  // 1 = multiply by weakVal, 0 = add it
  uint8_t  attackCount;
  char id[28];       // TCGdex id, e.g. base1-58
  char variant[36];  // e.g. "1st edition shadowless"
  char name[40];
  char set[40];
  char number[16];
  char img[48];      // picture path on assets.tcgdex.net
  char type[12], weakType[12], resType[12];
  Attack attacks[MAX_ATTACKS];
  uint8_t sprite[SPRITE_BYTES];
  Special specials[MAX_ATTACKS];    // new fields go at the end, so older cards still load
  char type2[12], weakType2[12], resType2[12];   // a few cards have two of these
  uint8_t rules;     // how much of the card has been read. The page updates cards with an old number
  Growth growths[MAX_ATTACKS];
};

struct Card : CardBody {
  uint8_t spare[REC_SIZE - sizeof(CardBody)];   // room for later fields without changing the layout
};
static_assert(sizeof(Card) == REC_SIZE, "a card record must be exactly REC_SIZE");

struct Fighter {
  Card c;
  bool in;
  int hp;
  int energy;
  uint8_t miss;      // 1 = misses its next turn, 2 = has just missed one, so it can't miss another yet
  uint8_t how;       // why it misses: EF_ASLEEP to EF_BLOCKED. Only counts while miss isn't 0
  int hurt;          // HP it loses every turn, from poison or a burn
  bool burning;      // a burn can heal by itself
  bool doomed;       // knocked out at the end of its next turn
  uint8_t rest;      // next turn: 0 = fine, 255 = can't attack, otherwise attack number rest - 1 can't be used
};

struct Blow {        // what one side did in its turn
  bool charge;
  char name[28];
  int damage, heal;
  int roll;          // KIND_PLUS: 1 heads / 0 tails; KIND_TIMES: number of hits; -1 = no luck involved
  bool weak, resist;
  bool selfOnly;     // healing, or gaining energy
  uint8_t effect;    // what an attack without damage did
  bool worked;       // false = tails, or it made no difference
  bool missed;       // no move at all: asleep, paralysed and so on
  int amount;
  int8_t coin;       // the flip for an effect: 1 heads, 0 tails, -1 none
  uint8_t flip;
  uint8_t by;        // Grows. roll is then the number of heads, or the energy counted
  int used;          // energy used up besides the cost
  bool failed;       // tails, and the whole attack did nothing
  int self;          // change in its own HP: healed, or hurt by its own attack
};

enum Fx { FX_HIT, FX_GRASS, FX_FIRE, FX_WATER, FX_BOLT, FX_PSYCHIC, FX_FIGHT, FX_DARK, FX_METAL, FX_FAIRY,
          FX_DRAGON, FX_HEAL, FX_CHARGE };

enum SceneType { SC_ENTER, SC_SAY, SC_FX, SC_OPP_HP, SC_ME_HP, SC_KO };
// This screen speaks as the rival, so the board is ME and the player is YOU. The page says RIVAL and YOU.
enum Who { WHO_NONE, WHO_ME, WHO_YOU, WHO_ME_HITS, WHO_YOU_HIT };
struct Scene {
  SceneType type;
  uint16_t ms;
  int from, to;      // HP bar moves from -> to
  int fx;            // attack effect, or -1
  bool mine;         // show the player's card instead of the board's
  bool fxOnMe;       // it lands on the player, not the board's card
  uint8_t who;       // Who: whose move the labels show
  uint16_t fxAt, fxMs;   // how far into the effect this step starts, and the effect's full length
  char text[64];     // blue area
  int8_t icon;       // type symbol beside the title, or -1
  char title[28];    // yellow band, black on yellow; blank = the opponent's name and HP
};

struct NodeConfig {
  uint32_t magic;
  char ssid[33];
  char pass[65];
} cfg;
#define CFG_MAGIC 0xCA4DC0F1

enum Phase { PH_IDLE, PH_READY, PH_OVER };   // choosing cards, fighting, finished

const byte DNS_PORT = 53;
// Not the usual 192.168.4.1. Android phones looked up that address but never asked it for a page, so they
// never offered to open the set-up page. They appear to write off a sign-in page at a private address.
#define AP_ADDRESS "4.3.2.1"
IPAddress apIP(4, 3, 2, 1);

Adafruit_SSD1306 display(128, 64, &Wire, -1);
GameServer server(80);
WiFiUDP dnsUdp;

Fighter me, opp;
Card work;                       // scratch record for loading and saving
Phase phase = PH_IDLE;
uint32_t turnNo = 0;             // the move the board expects next. Lets a phone safely ask again
String lastReply;                // the reply to the move before it
uint8_t oledAddr = 0x3C;
bool iWon = false, isDraw = false;

uint32_t slotKey[MAX_CARDS];     // 0 = free
int maxCards = MAX_CARDS;        // what there is room for
int cardCount = 0;
unsigned long pickedAtMs = 0;    // when a card was last chosen for the next battle
uint32_t totalPence = 0;
bool storageOk = false;

#define MAX_SCENES 22           // the longest round: three moves, four lots of poison and burns, and a knock-out
Scene scenes[MAX_SCENES];
int sceneCount = 0, sceneNow = 0;
unsigned long sceneStart = 0;
int shownOppHp = 0, shownMeHp = 0;
bool inverted = false;

unsigned long overAtMs = 0;      // when the result came up
int wifiDrops = 0;               // since starting
uint16_t vccMin = 9999;          // lowest supply voltage seen, mV
unsigned long slowestLoop = 0;

unsigned long phoneSeenMs = 0;   // last time a phone page checked in (it does every 10 s)
unsigned long phoneSinceMs = 0;  // when this visit started

String apName;                   // "poke1", or the next number if there is one nearby. Up to 8 letters fit the QR code
bool apActive = false;
bool mdnsStarted = false;
bool pendingConnect = false;
unsigned long pendingConnectAt = 0;
unsigned long lastConnectedMs = 0;
unsigned long connectedSinceMs = 0;
unsigned long lastApRetryMs = 0;
unsigned long savedAtMs = 0;
unsigned long joinStartedMs = 0;
unsigned long apHoldStartMs = 0;  // hotspot opened with the button (0 = not)
unsigned long toldAtMs = 0;       // when a phone on the hotspot was first told the game's address (0 = not yet)
bool apNamed = false;             // the hotspot's name is the game's address
unsigned long apNamedMs = 0;
int apChannel = 1;
bool hasScreen = false;
String wifiResult = "";
String networksFound;              // names seen just before the hotspot opened, one per line

// ---------------------------------------------------------------------------------------------
// Text helpers
// ---------------------------------------------------------------------------------------------
String jsonEsc(const char* s) {
  String o;
  for (; *s; s++) {
    char ch = *s;
    if (ch == '"' || ch == '\\') { o += '\\'; o += ch; }
    else if ((uint8_t)ch < 0x20) o += ' ';
    else o += ch;
  }
  return o;
}

String htmlEsc(const String& s) {
  String o;
  for (unsigned i = 0; i < s.length(); i++) {
    char ch = s[i];
    if (ch == '&') o += "&amp;"; else if (ch == '<') o += "&lt;"; else if (ch == '>') o += "&gt;";
    else if (ch == '"') o += "&quot;"; else if (ch == '\'') o += "&#39;"; else o += ch;
  }
  return o;
}

// Copy text into a fixed field without leaving half a UTF-8 character at the end
void copyText(char* dst, size_t size, const char* src) {
  if (!src) src = "";
  strlcpy(dst, src, size);
  size_t n = strlen(dst);
  if (n < strlen(src)) {
    while (n && ((uint8_t)dst[n - 1] & 0xC0) == 0x80) n--;
    if (n && (uint8_t)dst[n - 1] >= 0xC0) n--;
    dst[n] = 0;
  }
}

// The OLED font is plain ASCII: turn the few accented characters on cards into something readable
String oledText(const char* s) {
  String o;
  while (*s) {
    uint8_t c = *s;
    if (c < 0x80) { o += (char)c; s++; continue; }
    uint8_t d = s[1], e = d ? s[2] : 0;
    if (c == 0xC3 && d >= 0xA8 && d <= 0xAB) o += 'e';
    else if (c == 0xC3 && d >= 0x88 && d <= 0x8B) o += 'E';
    else if (c == 0xE2 && d == 0x99) o += e == 0x80 ? 'F' : e == 0x82 ? 'M' : '*';
    else if (c == 0xE2 && d == 0x80) o += (e == 0x98 || e == 0x99) ? '\'' : '-';
    s++;
    while (((uint8_t)*s & 0xC0) == 0x80) s++;
  }
  return o;
}

int hexVal(char c) {
  if (c >= '0' && c <= '9') return c - '0';
  if (c >= 'a' && c <= 'f') return c - 'a' + 10;
  if (c >= 'A' && c <= 'F') return c - 'A' + 10;
  return -1;
}

bool hexToBytes(const char* hex, uint8_t* out, size_t n) {
  if (strlen(hex) != n * 2) return false;
  for (size_t i = 0; i < n; i++) {
    int a = hexVal(hex[i * 2]), b = hexVal(hex[i * 2 + 1]);
    if (a < 0 || b < 0) return false;
    out[i] = a << 4 | b;
  }
  return true;
}

String pounds(uint32_t pence) {
  char b[16];
  snprintf(b, sizeof(b), "%lu.%02lu", (unsigned long)(pence / 100), (unsigned long)(pence % 100));
  return b;
}

// ---------------------------------------------------------------------------------------------
// Card storage (LittleFS)
// ---------------------------------------------------------------------------------------------
String filePath(int slot) {
  char p[12];
  snprintf(p, sizeof(p), "/c/%03d", slot / CARDS_PER_FILE);
  return p;
}

uint32_t keyOf(const char* id, const char* variant) {
  uint32_t h = 2166136261u;
  for (const char* s = id; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
  h = (h ^ '|') * 16777619u;
  for (const char* s = variant; *s; s++) h = (h ^ (uint8_t)*s) * 16777619u;
  return h ? h : 1;
}

bool readSlot(int slot, Card& c) {
  if (slot < 0 || slot >= MAX_CARDS || !slotKey[slot]) return false;
  File f = LittleFS.open(filePath(slot), "r");
  if (!f) return false;
  bool ok = f.seek((slot % CARDS_PER_FILE) * REC_SIZE, SeekSet) &&
            f.read((uint8_t*)&c, REC_SIZE) == REC_SIZE && c.magic == CARD_MAGIC;
  f.close();
  return ok;
}

bool writeSlot(int slot, const Card& c) {
  String p = filePath(slot);
  File f = LittleFS.open(p, LittleFS.exists(p) ? "r+" : "w");
  if (!f) return false;
  bool ok = f.seek((slot % CARDS_PER_FILE) * REC_SIZE, SeekSet) &&
            f.write((const uint8_t*)&c, REC_SIZE) == REC_SIZE;
  f.close();
  return ok;
}

void loadIndex() {
  memset(slotKey, 0, sizeof(slotKey));
  cardCount = 0; totalPence = 0;
  for (int slot = 0; slot < MAX_CARDS; slot += CARDS_PER_FILE) {
    File f = LittleFS.open(filePath(slot), "r");
    if (!f) continue;
    int n = min((int)(f.size() / REC_SIZE), CARDS_PER_FILE);
    for (int i = 0; i < n; i++) {
      uint32_t head[3];   // magic, key, pence
      if (!f.seek(i * REC_SIZE, SeekSet) || f.read((uint8_t*)head, sizeof(head)) != sizeof(head)) break;
      if (head[0] != CARD_MAGIC || !head[1]) continue;
      slotKey[slot + i] = head[1];
      cardCount++; totalPence += head[2];
    }
    f.close();
    yield();
  }
}

// Slot holding this card, or -1. Leaves the stored card in `found` when there is one.
int findCard(const char* id, const char* variant, Card& found) {
  uint32_t k = keyOf(id, variant);
  for (int s = 0; s < MAX_CARDS; s++)
    if (slotKey[s] == k && readSlot(s, found) && !strcmp(found.id, id) && !strcmp(found.variant, variant)) return s;
  return -1;
}

// Save a new card or update the one already there. Returns the slot, or -1 when it can't be saved.
int saveCard(const Card& c, uint32_t oldPence, int slot) {
  bool isNew = slot < 0;
  if (isNew) {   // the lowest free slot, so files never have gaps
    for (slot = 0; slot < maxCards && slotKey[slot]; slot++) {}
    if (slot == maxCards) return -1;
  }
  if (!writeSlot(slot, c)) return -1;
  slotKey[slot] = c.key;
  if (isNew) cardCount++;
  totalPence += c.pence - oldPence;
  return slot;
}

void clearCards() {
  for (int slot = 0; slot < MAX_CARDS; slot += CARDS_PER_FILE) {
    String p = filePath(slot);
    if (LittleFS.exists(p)) LittleFS.remove(p);
    yield();
  }
  loadIndex();
}

// ---------------------------------------------------------------------------------------------
// Cards as JSON
// ---------------------------------------------------------------------------------------------
String cardJson(const Card& c, int slot, bool withSprite) {
  String j;
  j.reserve(withSprite ? 1400 : 800);
  j += "{\"slot\":" + String(slot);
  j += ",\"id\":\"" + jsonEsc(c.id) + "\",\"variant\":\"" + jsonEsc(c.variant) + "\"";
  j += ",\"name\":\"" + jsonEsc(c.name) + "\",\"set\":\"" + jsonEsc(c.set) + "\",\"number\":\"" + jsonEsc(c.number) + "\"";
  j += ",\"img\":\"" + jsonEsc(c.img) + "\",\"type\":\"" + jsonEsc(c.type) + "\"";
  j += ",\"hp\":" + String(c.hp) + ",\"dex\":" + String(c.dex);
  j += ",\"weakType\":\"" + jsonEsc(c.weakType) + "\",\"weakVal\":" + String(c.weakVal) + ",\"weakMul\":" + String(c.weakMul);
  j += ",\"resType\":\"" + jsonEsc(c.resType) + "\",\"resVal\":" + String(c.resVal) + ",\"rules\":" + String(c.rules);
  if (c.type2[0]) j += ",\"type2\":\"" + jsonEsc(c.type2) + "\"";
  if (c.weakType2[0]) j += ",\"weakType2\":\"" + jsonEsc(c.weakType2) + "\"";
  if (c.resType2[0]) j += ",\"resType2\":\"" + jsonEsc(c.resType2) + "\"";
  j += ",\"pence\":" + String(c.pence) + ",\"priceAt\":" + String(c.priceAt);
  j += ",\"wins\":" + String(c.wins) + ",\"losses\":" + String(c.losses) + ",\"attacks\":[";
  for (int i = 0; i < c.attackCount && i < MAX_ATTACKS; i++) {
    const Attack& a = c.attacks[i];
    if (i) j += ",";
    j += "{\"name\":\"" + jsonEsc(a.name) + "\",\"cost\":" + String(a.cost) + ",\"kind\":" + String(a.kind) + ",\"damage\":" + String(a.damage);
    const Special& x = c.specials[i];
    if (!a.damage || x.effect || x.flip) j += ",\"effect\":" + String(c.specials[i].effect) + ",\"flip\":" + String(c.specials[i].flip) + ",\"amount\":" + String(c.specials[i].amount);
    const Growth& g = c.growths[i];
    if (g.by) j += ",\"by\":" + String(g.by) + ",\"count\":" + String(g.count) + ",\"per\":" + String(g.per) + ",\"cap\":" + String(g.cap);
    if (g.uses) j += ",\"uses\":" + String(g.uses) + ",\"usesOn\":" + String(g.usesOn);
    j += "}";
  }
  j += "]";
  if (withSprite) {
    const char* d = "0123456789abcdef";
    j += ",\"sprite\":\"";
    for (int i = 0; i < SPRITE_BYTES; i++) { j += d[c.sprite[i] >> 4]; j += d[c.sprite[i] & 15]; }
    j += "\"";
  }
  return j + "}";
}

bool cardFromJson(JsonObjectConst j, Card& c, String& err) {
  memset(&c, 0, sizeof(c));
  c.magic = CARD_MAGIC;
  copyText(c.name, sizeof(c.name), j["name"] | "");
  if (!c.name[0]) { err = "The card has no name"; return false; }
  copyText(c.id, sizeof(c.id), j["id"] | "");
  if (!c.id[0]) copyText(c.id, sizeof(c.id), c.name);
  copyText(c.variant, sizeof(c.variant), j["variant"] | "");
  copyText(c.set, sizeof(c.set), j["set"] | "");
  copyText(c.number, sizeof(c.number), j["number"] | "");
  copyText(c.img, sizeof(c.img), j["img"] | "");
  copyText(c.type, sizeof(c.type), j["type"] | "");
  copyText(c.weakType, sizeof(c.weakType), j["weakType"] | "");
  copyText(c.resType, sizeof(c.resType), j["resType"] | "");
  copyText(c.type2, sizeof(c.type2), j["type2"] | "");
  copyText(c.weakType2, sizeof(c.weakType2), j["weakType2"] | "");
  copyText(c.resType2, sizeof(c.resType2), j["resType2"] | "");
  c.rules = constrain(j["rules"] | 0, 0, 255);
  c.hp = constrain(j["hp"] | 0, 0, 999);
  c.dex = constrain(j["dex"] | 0, 0, 9999);
  c.weakVal = constrain(j["weakVal"] | 0, 0, 200);
  c.weakMul = (j["weakMul"] | 0) ? 1 : 0;
  c.resVal = constrain(j["resVal"] | 0, 0, 200);
  c.pence = j["pence"] | 0UL;
  c.priceAt = j["priceAt"] | 0UL;
  c.wins = j["wins"] | 0;
  c.losses = j["losses"] | 0;
  for (JsonObjectConst m : j["attacks"].as<JsonArrayConst>()) {
    if (c.attackCount == MAX_ATTACKS) break;
    Attack& a = c.attacks[c.attackCount++];
    copyText(a.name, sizeof(a.name), m["name"] | "Attack");
    a.cost = constrain(m["cost"] | 0, 0, MAX_ENERGY);
    a.damage = constrain(m["damage"] | 0, 0, 999);
    a.kind = a.damage ? constrain(m["kind"] | 0, 0, 2) : KIND_SPECIAL;
    Special& x = c.specials[c.attackCount - 1];
    x.effect = constrain(m["effect"] | 0, 0, EF_KO_ILL);
    x.flip = constrain(m["flip"] | 0, 0, FLIP_TAILS);
    x.amount = constrain(m["amount"] | 0, 0, 999);
    Growth& g = c.growths[c.attackCount - 1];
    g.by = constrain(m["by"] | 0, 0, BY_ALL_ENERGY);
    g.count = constrain(m["count"] | 0, 0, 20);
    g.per = constrain(m["per"] | 0, 0, 999);
    g.cap = constrain(m["cap"] | 0, 0, 999);
    g.uses = constrain(m["uses"] | 0, 0, MAX_ENERGY);
    g.usesOn = constrain(m["usesOn"] | 0, 0, FLIP_TAILS);
  }
  const char* hex = j["sprite"] | "";
  if (*hex && !hexToBytes(hex, c.sprite, SPRITE_BYTES)) { err = "The sprite must be 576 hex digits"; return false; }
  c.key = keyOf(c.id, c.variant);
  return true;
}

// ---------------------------------------------------------------------------------------------
// Battle rules
// ---------------------------------------------------------------------------------------------
// - Each side gets 1 energy a turn. An attack uses up the energy it costs.
// - Charging skips the attack for 1 extra energy.
// - "30+" attacks flip a coin for a bonus. "20x" attacks hit 1 to 3 times.
// - Attacks with no damage number do what the card says: heal, gain energy, make the other side miss
//   a turn, or hurt it every turn. If that needs a deck or a bench, they gain a little energy.
// - Attacks with damage can do one of those as well, or have a price: hurting itself, using up all its
//   energy, or resting next turn. "Discard 2 energy" needs no rule, as every attack uses up its cost.
bool canFight(const Card& c) {
  if (!c.hp) return false;
  for (int i = 0; i < c.attackCount; i++) if (c.attacks[i].damage) return true;
  return false;
}

// Full health and starting energy for whoever has been chosen. The battle itself starts with Fight!
void freshCards() {
  me.hp = me.in ? me.c.hp : 0; opp.hp = opp.in ? opp.c.hp : 0;
  me.energy = 1; opp.energy = 0;    // the board gets its first energy when its turn starts
  for (Fighter* f : { &me, &opp }) { f->miss = 0; f->how = 0; f->hurt = 0; f->burning = false; f->rest = 0; f->doomed = false; }
  shownMeHp = me.hp; shownOppHp = opp.hp;
}

Blow newBlow() {
  Blow b = {};
  b.roll = b.coin = -1;
  return b;
}

Blow charge(Fighter& a) {
  Blow b = newBlow();
  b.charge = true;
  a.energy = min(a.energy + 1, MAX_ENERGY);
  return b;
}

// Would EF_KO_LOW or EF_KO_ILL knock it out now? Being blocked isn't one of the card game's Special Conditions.
bool koNow(const Fighter& d, const Special& x) {
  if (d.hp <= 0) return false;
  if (x.effect == EF_KO_LOW) return d.hp <= (int)x.amount;
  if (x.amount) return d.miss && d.how == EF_ASLEEP;
  return d.hurt || (d.miss && d.how != EF_BLOCKED);
}

// Everything an attack does apart from its damage. Any coin has already been flipped.
void applyEffect(Fighter& a, Fighter& d, int i, Blow& b) {
  const Special& x = a.c.specials[i];
  int before = a.hp;
  b.worked = true;
  switch (b.effect) {
    case EF_HEAL: {
      int full = a.c.hp, cost = max((int)a.c.attacks[i].cost, 1);
      a.hp = min(full, a.hp + (x.amount ? x.amount : max(10, full * cost / 100 * 10)));   // unknown: a tenth for each energy
      b.heal = a.hp - before;
      break;
    }
    case EF_ENERGY: {
      int had = a.energy;
      a.energy = min(a.energy + (int)x.amount, MAX_ENERGY);
      b.amount = a.energy - had;
      break;
    }
    case EF_ASLEEP: case EF_PARALYSED: case EF_CONFUSED: case EF_BLOCKED:
      if (d.miss || d.hp <= 0) b.worked = false; else { d.miss = 1; d.how = b.effect; }
      break;
    case EF_POISONED: case EF_BURNED:
      if (d.hurt >= (int)x.amount || d.hp <= 0) b.worked = false;    // already as bad as this
      else { d.hurt = x.amount; d.burning = b.effect == EF_BURNED; }
      break;
    case EF_HURTS_SELF: a.hp = max(0, a.hp - (int)x.amount); break;
    case EF_DRAINS: b.worked = a.energy > 0; a.energy = 0; break;
    case EF_RESTS: a.rest = x.amount ? i + 1 : 255; break;
    case EF_KO: b.worked = d.hp > 0; d.hp = 0; break;
    case EF_KO_LOW: case EF_KO_ILL: b.worked = koNow(d, x); if (b.worked) d.hp = 0; break;
    case EF_DOOM: b.worked = !d.doomed && d.hp > 0; d.doomed = true; break;
  }
  b.self = a.hp - before;
}

// Asleep, paralysed and so on: no move, but it still gains its energy
Blow missTurn(Fighter& a) {
  Blow b = newBlow();
  b.missed = true;
  a.miss = 2; a.rest = 0;
  a.energy = min(a.energy + 1, MAX_ENERGY);
  return b;
}

// Poison and burns hurt after every turn. A burn has an even chance of healing afterwards.
int suffer(Fighter& a) {
  int was = a.hp;
  a.hp = max(0, a.hp - a.hurt);
  if (a.burning && random(2)) { a.hurt = 0; a.burning = false; }
  return was - a.hp;
}

bool isType(const Card& c, const char* t) { return t[0] && (!strcmp(c.type, t) || !strcmp(c.type2, t)); }

int toss(int coins) { int n = 0; while (coins-- > 0) n += random(2); return n; }

// How many heads, or how much energy, for an attack whose damage grows. had = its energy before paying
int howMany(const Growth& g, const Fighter& a, const Fighter& d, int had, const Blow& b) {
  switch (g.by) {
    case BY_COINS:             return g.count == 1 && b.flip ? b.coin : toss(g.count);     // one coin decides everything
    case BY_COINS_UNTIL_TAILS: { int n = 0; while (n < 20 && random(2)) n++; return n; }
    case BY_COIN_EACH_ENERGY:  return toss(had);
    case BY_ENERGY:            return had;
    case BY_SPARE_ENERGY:      return a.energy;
    case BY_THEIR_ENERGY:      return d.energy;
    default:                   return had + d.energy;
  }
}

// "Discard 2 Energy from this Pokemon", perhaps only on heads or tails
void burnUp(Fighter& a, const Growth& g, Blow& b) {
  if (!g.uses) return;
  int coin = b.coin;
  if (g.usesOn && coin < 0) coin = g.by == BY_COINS && g.count == 1 && b.roll >= 0 ? b.roll : (b.coin = random(2));
  if (g.usesOn && (g.usesOn == FLIP_TAILS) == (coin > 0)) return;
  b.used = min(a.energy, (int)g.uses);
  a.energy -= b.used;
}

Blow strike(Fighter& a, Fighter& d, int i) {
  Blow b = newBlow();
  const Attack& m = a.c.attacks[i];
  const Special& x = a.c.specials[i];
  const Growth& g = a.c.growths[i];
  int had = a.energy;
  strlcpy(b.name, m.name, sizeof(b.name));
  a.energy -= m.cost;
  b.effect = !m.damage && !x.effect ? EF_HEAL : x.effect;
  b.selfOnly = !m.damage && b.effect <= EF_ENERGY;
  b.amount = x.amount; b.flip = x.flip;
  if (x.flip) b.coin = random(2);
  if (x.effect == EF_KO) for (int k = 1; k < x.amount; k++) if (!random(2)) b.coin = 0;   // every coin has to be heads
  bool works = b.effect && (!x.flip || (x.flip == FLIP_TAILS ? !b.coin : b.coin));
  if (x.flip == FLIP_OR_FAIL && !b.coin) { b.failed = true; return b; }
  if (!m.damage) { if (works) applyEffect(a, d, i, b); burnUp(a, g, b); return b; }

  int dmg = m.damage;
  if (g.by) {
    b.by = g.by;
    b.roll = howMany(g, a, d, had, b);
    dmg = (m.kind == KIND_TIMES ? 0 : dmg) + min(g.per * b.roll, g.cap ? (int)g.cap : 9999);
  } else if (m.kind == KIND_PLUS) {                  // it grows with something we can't count, so it's down to luck
    b.roll = random(2);
    if (b.roll) dmg += max(10, (dmg / 2 + 9) / 10 * 10);
  } else if (m.kind == KIND_TIMES) {
    b.roll = random(1, 4);
    dmg *= b.roll;
  }
  if (dmg && d.c.weakVal && (isType(a.c, d.c.weakType) || isType(a.c, d.c.weakType2))) {
    b.weak = true;
    dmg = d.c.weakMul ? dmg * d.c.weakVal : dmg + d.c.weakVal;
  }
  if (dmg && d.c.resVal && (isType(a.c, d.c.resType) || isType(a.c, d.c.resType2))) {
    b.resist = true;
    dmg = max(0, dmg - d.c.resVal);
  }
  b.damage = dmg;
  d.hp = max(0, d.hp - dmg);
  if (works) applyEffect(a, d, i, b);
  burnUp(a, g, b);
  return b;
}

// Would this attack be wasted? Healing at full health, for example
bool pointless(const Fighter& a, const Fighter& d, const Special& x) {
  if (x.effect <= EF_HEAL) return a.hp == a.c.hp;
  if (x.effect == EF_ENERGY) return a.energy >= MAX_ENERGY - 1;
  if (x.effect <= EF_BLOCKED) return d.miss;
  if (x.effect == EF_KO) return false;
  if (x.effect == EF_DOOM) return d.doomed;
  if (x.effect >= EF_KO_LOW) return !koNow(d, x);
  return d.hurt >= (int)x.amount;
}

// The board's turn: a random attack it can afford. Sometimes it saves up for a bigger one.
// It never misses the chance of a sure knock-out.
Blow opponentTurn() {
  opp.energy = min(opp.energy + 1, MAX_ENERGY);
  opp.miss = 0;
  int rest = opp.rest; opp.rest = 0;
  int can[MAX_ATTACKS], n = 0, best = 0, later = 0;
  for (int i = 0; i < opp.c.attackCount; i++) {
    const Attack& a = opp.c.attacks[i];
    const Special& x = opp.c.specials[i];
    if (rest == 255 || rest == i + 1) continue;
    if (!a.damage && pointless(opp, me, x)) continue;
    if (x.effect == EF_HURTS_SELF && !x.flip && opp.hp <= (int)x.amount && me.hp > (int)a.damage) continue;   // it would only knock itself out
    if (!a.damage && x.effect >= EF_KO_LOW && a.cost <= opp.energy) return strike(opp, me, i);
    if (a.cost <= opp.energy) { can[n++] = i; best = max(best, (int)a.damage); }
    else later = max(later, !a.damage && x.effect >= EF_KO_LOW ? 999 : (int)a.damage);   // worth saving up for
  }
  if (!n || (later > best && random(100) < 35)) return charge(opp);
  return strike(opp, me, can[random(n)]);
}

void recordResult() {
  if (isDraw) return;
  int s = findCard(me.c.id, me.c.variant, work);
  if (s >= 0) { if (iWon) work.wins++; else work.losses++; writeSlot(s, work); }
  s = findCard(opp.c.id, opp.c.variant, work);
  if (s >= 0) { if (iWon) work.losses++; else work.wins++; writeSlot(s, work); }
}

// ---------------------------------------------------------------------------------------------
// Screen. Rows 0-15 are yellow, 16-63 blue.
// ---------------------------------------------------------------------------------------------
void clearScenes() {
  sceneCount = sceneNow = 0;
  shownOppHp = opp.hp; shownMeHp = me.hp;
}

void addScene(SceneType type, uint16_t ms, int from, int to, const String& text, const String& title = "") {
  if (sceneCount == MAX_SCENES) return;
  if (!sceneCount) sceneStart = millis();
  Scene& s = scenes[sceneCount++];
  s.type = type; s.ms = ms; s.from = from; s.to = to; s.fx = -1; s.icon = -1; s.mine = false; s.who = WHO_NONE;
  strlcpy(s.text, text.c_str(), sizeof(s.text));
  strlcpy(s.title, title.c_str(), sizeof(s.title));
}

void setSceneFx(int fx, bool onMe, int at, int ms) {   // for the step just added
  Scene& s = scenes[sceneCount - 1];
  s.fx = fx; s.fxOnMe = onMe; s.fxAt = at; s.fxMs = ms;
}

// A hit: a damped wobble, like a spring settling. The swings go about 9, -7, 5, -4, 2, -2 pixels,
// and each full swing takes longer than the last (0.21 s, 0.28 s, 0.41 s).
int wobble(int t) {
  if (t < 0 || t >= MS_SHAKE) return 0;
  float s = t / 1000.0f;
  float turns = 4.73f * (1 - expf(-s / 0.9f));                        // slowing down
  return lroundf(10 * expf(-s / 0.42f) * sinf(6.2832f * turns));      // dying away
}

void drawBar(int x, int y, int w, int h, int hp, int full) {
  display.drawRect(x, y, w, h, WHITE);
  if (full > 0 && hp > 0) display.fillRect(x + 1, y + 1, max(1, (int)((long)(w - 2) * hp / full)), h - 2, WHITE);
}

// Word-wrapped text. cols = characters per line.
void drawWrapped(const char* text, int x, int y, int cols, int maxLines) {
  String s = text;
  for (int line = 0; line < maxLines && s.length(); line++) {
    int cut = s.length();
    if (cut > cols) {
      cut = s.lastIndexOf(' ', cols);
      if (cut <= 0) cut = cols;
    }
    display.setCursor(x, y + line * 9);
    display.print(s.substring(0, cut));
    s = s.substring(cut);
    s.trim();
  }
}

// ME or YOU, black on a solid block. Returns how wide it is.
int drawTag(bool me, int x, int y) {
  const char* t = me ? "ME" : "YOU";
  int w = strlen(t) * 6 + 3;
  display.fillRect(x, y, w, 9, WHITE);
  display.setTextColor(BLACK);
  display.setCursor(x + 2, y + 1); display.print(t);
  display.setTextColor(WHITE);
  return w;
}

// Whose move it is, beside the sprite: a label on its own, or ME >> YOU during an attack
void drawWho(uint8_t who) {
  if (who == WHO_NONE) return;
  bool meFirst = who == WHO_ME || who == WHO_ME_HITS;
  int x = 56 + drawTag(meFirst, 56, 17) + 4;
  if (who == WHO_ME || who == WHO_YOU) return;
  int on = millis() / 250 % 3;                     // the arrows light up one after the other
  for (int k = 0; k < 2; k++, x += 8) if (on != k) display.fillTriangle(x, 17, x, 25, x + 5, 21, WHITE);
  drawTag(!meFirst, x + 1, 17);
}

void drawBand(const Fighter& f, int hp) {          // whose, name, HP and bar in the yellow strip
  int w = drawTag(&f == &opp, 0, 0) + 3;
  String h = String(hp);
  display.setCursor(w, 1);
  display.print(oledText(f.c.name).substring(0, (125 - w - h.length() * 6) / 6));
  display.setCursor(128 - h.length() * 6, 1);
  display.print(h);
  drawBar(0, 10, 128, 6, hp, f.c.hp);
}

void drawOpponentBand() { drawBand(opp, shownOppHp); }

// Type symbols, 11x11, one row per number, in the same order as Fx. page.h has the same set (SYMBOLS).
const uint16_t TYPE_ICON[11][11] PROGMEM = {   // Colorless, Grass, Fire, Water, Lightning, Psychic, ...
  {0x020, 0x020, 0x070, 0x070, 0x7FF, 0x3FE, 0x1FC, 0x1FC, 0x38E, 0x306, 0x202},
  {0x006, 0x03E, 0x0FE, 0x1FA, 0x3F6, 0x3EE, 0x3DC, 0x3BC, 0x378, 0x2E0, 0x400},
  {0x020, 0x060, 0x070, 0x0F4, 0x1F6, 0x1FE, 0x3DE, 0x38E, 0x38E, 0x1DC, 0x0F8},
  {0x020, 0x020, 0x070, 0x070, 0x0F8, 0x1FC, 0x1FC, 0x37E, 0x37E, 0x1BC, 0x0F8},
  {0x01E, 0x03C, 0x078, 0x0F0, 0x1FE, 0x03C, 0x078, 0x0F0, 0x1C0, 0x100, 0x200},
  {0x000, 0x0F8, 0x104, 0x272, 0x4D9, 0x489, 0x4D9, 0x272, 0x104, 0x0F8, 0x000},
  {0x000, 0x36C, 0x36D, 0x36D, 0x3FF, 0x3FF, 0x387, 0x3FF, 0x1FF, 0x1FE, 0x1FE},
  {0x0F0, 0x1C0, 0x380, 0x380, 0x780, 0x780, 0x781, 0x3C2, 0x3FE, 0x1FC, 0x070},
  {0x0F8, 0x1FC, 0x3DE, 0x306, 0x707, 0x603, 0x707, 0x306, 0x3DE, 0x1FC, 0x0F8},
  {0x020, 0x020, 0x070, 0x070, 0x1FC, 0x7FF, 0x1FC, 0x070, 0x070, 0x020, 0x020},
  {0x401, 0x623, 0x777, 0x7FF, 0x3FE, 0x1FC, 0x0F8, 0x0F8, 0x070, 0x020, 0x020}
};

void drawTypeIcon(int type, int x, int y, uint16_t ink) {
  for (int r = 0; r < 11; r++) {
    uint16_t bits = pgm_read_word(&TYPE_ICON[type][r]);
    for (int i = 0; i < 11; i++) if (bits & (1024 >> i)) display.drawPixel(x + i, y + r, ink);
  }
}

// Big black letters on solid yellow, wiped in from the left. With a type symbol each side if it fits.
void drawBanner(const char* text, int t, int icon = -1) {
  String n = text;
  n.toUpperCase();
  n = n.substring(0, 21);
  int wide = n.length() <= 10 ? 2 : 1;
  display.fillRect(0, 0, min(128, t * 128 / 250), 16, WHITE);
  display.setTextColor(BLACK);
  display.setTextSize(wide, 2);
  display.setCursor((128 - (int)n.length() * 6 * wide + wide) / 2, 1);
  display.print(n);
  int side = (128 - (int)n.length() * 6 * wide) / 2;   // free space each side
  if (icon >= 0 && side >= 14) { drawTypeIcon(icon, side - 14, 2, BLACK); drawTypeIcon(icon, 128 - side + 3, 2, BLACK); }
  display.setTextSize(1);
  display.setTextColor(WHITE);
}

// One-bit fading: the screen can't do half brightness, so pixels are switched off in an even
// pattern. level 16 = all on, 8 = every other pixel, 0 = all off.
bool ditherOn(int x, int y, int level) {
  static const uint8_t b[] = {0, 8, 2, 10, 12, 4, 14, 6, 3, 11, 1, 9, 15, 7, 13, 5};
  return b[(y & 3) * 4 + (x & 3)] < level;
}

void fadeArea(int x0, int x1, int level) {   // blue area only
  if (level >= 16) return;
  for (int y = 16; y < 64; y++) for (int x = x0; x <= x1; x++) if (!ditherOn(x, y, level)) display.drawPixel(x, y, BLACK);
}

void drawSprite(int dx, int dy, const Fighter& f = opp) {
  display.drawBitmap(dx, 16 + dy, f.c.sprite, SPRITE_W, SPRITE_H, WHITE);
}

// The player's side: a line or two of text, then the HP bar, always in the same place
void drawMyPanel(const String& top) {
  display.setTextColor(WHITE, BLACK);
  drawWrapped(top.c_str(), 56, 28, 12, 2);
  drawBar(56, 47, 70, 6, shownMeHp, me.c.hp);
  drawTag(false, 56, 55);
  display.setTextColor(WHITE, BLACK);
  display.setCursor(81, 56); display.print(shownMeHp);
  display.setTextColor(WHITE);
}

// ---------------------------------------------------------------------------------------------
// Attack effects: one per card type, drawn in a 48x48 box over whoever is being hit.
// page.h has the same shapes (fxShape), so change both together.
// ---------------------------------------------------------------------------------------------
int fxFor(const char* type) {
  static const char* const names[] = {"Colorless", "Grass", "Fire", "Water", "Lightning", "Psychic",
                                      "Fighting", "Darkness", "Metal", "Fairy", "Dragon"};   // same order as Fx
  for (int i = 0; i < 11; i++) if (!strcmp(type, names[i])) return i;
  return FX_HIT;
}

int fxX = 0, fxGrow = 0, fxLevel = 16;
uint16_t fxInk = WHITE;

int fxRnd(uint32_t i, int n) {   // the same "random" number every time for the same i
  i *= 2654435761u; i ^= i >> 15; i *= 2246822519u; i ^= i >> 13;
  return i % n;
}

void fxBox(int x0, int y0, int x1, int y1) {   // clipped to the box
  x0 = max(0, x0 - fxGrow); y0 = max(0, y0 - fxGrow); x1 = min(47, x1 + fxGrow); y1 = min(47, y1 + fxGrow);
  if (x0 > x1 || y0 > y1) return;
  if (fxLevel >= 16) { display.fillRect(fxX + x0, 16 + y0, x1 - x0 + 1, y1 - y0 + 1, fxInk); return; }
  for (int y = y0; y <= y1; y++) for (int x = x0; x <= x1; x++) if (ditherOn(x, y, fxLevel)) display.drawPixel(fxX + x, 16 + y, fxInk);
}

void fxDot(int x, int y, int r) {   // square up to 3 pixels wide, rounded above that
  if (r < 2) { fxBox(x - r, y - r, x + r, y + r); return; }
  fxBox(x - r, y - r + 1, x + r, y + r - 1);
  fxBox(x - r + 1, y - r, x + r - 1, y + r);
}

void fxLine(int x0, int y0, int x1, int y1, int r) {
  int n = max(1, max(abs(x1 - x0), abs(y1 - y0)));
  for (int i = 0; i <= n; i++) fxDot(x0 + (x1 - x0) * i / n, y0 + (y1 - y0) * i / n, r);
}

void fxRay(int cx, int cy, float a, int r0, int r1, int w) {
  float c = cosf(a), s = sinf(a);
  fxLine(cx + (int)(c * r0), cy + (int)(s * r0), cx + (int)(c * r1), cy + (int)(s * r1), w);
}

void fxShape(int fx, int t, int ms) {
  int p = t * 100 / ms;
  switch (fx) {
    case FX_GRASS:                                   // leaves whirl round
      for (int i = 0; i < 10; i++) {
        float a = i * 0.628f + t / 160.0f;
        int r = 22 - (t / 25 + i * 7) % 16, x = 24 + (int)(cosf(a) * r), y = 24 + (int)(sinf(a) * r);
        if (i & 1) fxLine(x - 2, y + 1, x + 1, y - 2, 1); else fxLine(x - 2, y - 2, x + 1, y + 1, 1);
      }
      break;
    case FX_FIRE:                                    // tongues of flame, with embers above
      for (int k = 0; k < 6; k++) {
        int h = (16 + (int)(fabsf(sinf(t / 110.0f + k * 1.9f)) * 18)) * min(t + 60, 220) / 220;
        for (int d = 0; d < h; d++) {
          int x = 4 + k * 8 + (int)(sinf(t / 70.0f + k + d / 5.0f) * 3 * d / h), w = 4 * (h - d) / h;
          fxBox(x - w, 47 - d, x + w, 47 - d);
        }
      }
      for (int i = 0; i < 8; i++) fxDot(3 + fxRnd(i, 42), 30 - (t / 9 + fxRnd(i + 9, 30)) % 30, i & 1);
      break;
    case FX_WATER: {                                 // a wave rolls up over it, drops fall
      int level = 46 - (int)(sinf(p * 0.0314f) * 26);
      for (int x = 0; x < 48; x++) {
        int y = level + (int)(sinf(x / 6.0f - t / 70.0f) * 3);
        fxBox(x, y, x, 47);
        for (int d = 6; !fxGrow && y + d < 47; d += 7)                    // ripples cut out of the wave
          if ((x + d + t / 40) % 12 < 7 && ditherOn(x, y + d, fxLevel)) display.drawPixel(fxX + x, 16 + y + d, BLACK);
      }
      for (int i = 0; i < 7; i++) {
        int y = (t / 7 + fxRnd(i, 60)) % 60 - 6, x = 3 + i * 7;
        if (y < level - 4) { fxLine(x, y - 3, x, y, 0); fxDot(x, y, 1); }
      }
      break;
    }
    case FX_BOLT: {                                  // zigzag strikes, each in a new place
      static const uint8_t at[] = {15, 33, 22, 36};
      int n = min(3, t / 175), x = at[n], len = 14 + (t % 175) / 2;
      const int8_t bolt[][2] = {{8, 0}, {-5, 21}, {6, 19}, {-7, 47}};
      for (int i = 0; i < 3; i++)
        if (bolt[i][1] < len) fxLine(x + bolt[i][0], bolt[i][1], x + bolt[i + 1][0], bolt[i + 1][1], 1);
      x = at[(n + 1) % 4];
      fxLine(x + 4, 4, x - 1, 14, 0); fxLine(x - 1, 14, x + 4, 13, 0); fxLine(x + 4, 13, x - 2, 26, 0);
      if (len > 47) for (int i = 0; i < 4; i++) fxRay(at[n] - 7, 45, 3.5f + i * 0.75f, 5, 9, 0);
      break;
    }
    case FX_PSYCHIC:                                 // rings spread out
      for (int k = 0; k < 3; k++) {
        int r = (t / 14 + k * 12) % 36, x0 = 24 + r, y0 = 24;
        if (r > 2) for (int i = 1; i <= 16; i++) {
          int x = 24 + (int)(cosf(i * 0.3927f) * r), y = 24 + (int)(sinf(i * 0.3927f) * r);
          fxLine(x0, y0, x, y, k == 0 ? 1 : 0);
          x0 = x; y0 = y;
        }
      }
      break;
    case FX_FIGHT: {                                 // three punches
      static const uint8_t px[] = {14, 34, 24}, py[] = {16, 30, 22};
      int n = min(2, t * 3 / ms), u = t - n * ms / 3;
      for (int i = 0; i < 8; i++) fxRay(px[n], py[n], i * 0.785f, u / 25, 5 + u / 14, i & 1 ? 0 : 1);
      break;
    }
    case FX_DARK:                                    // three black claw marks
      for (int k = 0; k < 3; k++) {
        int q = constrain((t - k * 120) * 100 / 220, 0, 100), x = 24 + k * 10;
        if (q) fxLine(x, 2, x - 20 * q / 100, 2 + 42 * q / 100, 1);
      }
      break;
    case FX_METAL: {                                 // two crossing cuts, then sparks
      int a = min(100, t / 2), b = constrain((t - 220) / 2, 0, 100);
      fxLine(4, 6, 4 + 40 * a / 100, 6 + 36 * a / 100, 1);
      if (b) fxLine(44, 6, 44 - 40 * b / 100, 6 + 36 * b / 100, 1);
      if (t > 420) for (int i = 0; i < 8; i++) fxRay(24, 24, i * 0.785f + 0.39f, (t - 420) / 11, (t - 420) / 9, 0);
      break;
    }
    case FX_FAIRY:                                   // twinkling stars
      for (int i = 0; i < 7; i++) {
        int c = t / 5 + i * 37, q = c % 100, s = (q < 50 ? q : 100 - q) / 8, seed = i * 3 + c / 100 * 31;
        int x = 6 + fxRnd(seed, 36), y = 6 + fxRnd(seed + 7, 36);
        fxLine(x - s, y, x + s, y, 0); fxLine(x, y - s, x, y + s, 0);
        if (s > 2) fxDot(x, y, 1);
      }
      break;
    case FX_DRAGON:                                  // meteors
      for (int i = 0; i < 5; i++) {
        static const uint8_t to[] = {10, 30, 18, 38, 24};
        int q = (t - i * 85) * 100 / 300;
        if (q >= 0 && q <= 100) {
          int x = to[i] + 14 - 14 * q / 100, y = 42 * q / 100;
          fxLine(x, y, x + 3, y - 9, 1); fxLine(x + 3, y - 9, x + 6, y - 18, 0); fxDot(x, y, 3);
        } else if (q > 100 && q < 170) {
          for (int k = 0; k < 5; k++) fxRay(to[i], 43, 3.14f + k * 0.785f, (q - 100) / 6, (q - 100) / 5 + 3, 0);
        }
      }
      break;
    case FX_HEAL:                                    // plus signs float up
      for (int i = 0; i < 7; i++) {
        int life = (t / 8 + i * 43) % 100, x = 5 + i * 6, y = 46 - life * 44 / 100, w = i & 1;
        fxLine(x - 2 - w, y, x + 2 + w, y, w); fxLine(x, y - 2 - w, x, y + 2 + w, w);
      }
      break;
    case FX_CHARGE:                                  // sparks rush into a growing ball
      for (int i = 0; i < 12; i++) {
        int d = 4 + (100 - (t / 5 + i * 37) % 100) * 24 / 100;
        fxRay(24, 24, i * 0.5236f, d, d + 5, 0);
      }
      fxDot(24, 24, 1 + p / 20);
      break;
    default: {                                       // a plain thump, twice
      int u = t % (ms / 2);
      for (int i = 0; i < 8; i++) fxRay(24, 24, i * 0.785f, u / 18, 3 + u / 14, i & 1 ? 0 : 1);
    }
  }
}

// Drawn twice: first a fatter outline, then the shape, so it shows up over lit and unlit pixels.
// The target fades down, the effect fades in and plays, then both fade back. The shapes were drawn
// for a faster clock, so they run at half speed.
void drawFx(int fx, bool onMe, int t, int ms) {
  int fade = constrain(min(t, ms - t) * 8 / MS_FADE, 0, 8);
  if (!onMe) fadeArea(0, 47, 16 - fade);
  else if (fx < FX_HEAL) fadeArea(52, 127, 16 - fade);
  fxLevel = constrain(min(t - 150, ms - 150 - t) * 16 / 250, 0, 16);
  if (!fxLevel) return;
  t = (t - 150) / 2; ms = (ms - 300) / 2;
  bool dark = fx == FX_DARK;                         // black marks with a lit edge
  fxX = onMe ? 67 : 0;
  fxGrow = 1; fxInk = dark ? WHITE : BLACK; fxShape(fx, t, ms);
  fxGrow = 0; fxInk = dark ? BLACK : WHITE; fxShape(fx, t, ms);
}

bool phoneHere() { return phoneSeenMs && millis() - phoneSeenMs < PHONE_GONE_MS; }
bool battleWaiting() { return phase == PH_READY && millis() - phoneSeenMs > BATTLE_WAIT_MS; }

void phoneCheckedIn() {
  if (!phoneHere()) { phoneSinceMs = millis(); Serial.println("Phone page open"); }
  phoneSeenMs = max(1UL, millis());
}

// A Poke Ball, radius 20, tilted by `angle` radians
void drawBall(int cx, int cy, float angle) {
  const int c = 64 * cosf(angle), s = 64 * sinf(angle);
  for (int y = -20; y <= 20; y++) for (int x = -20; x <= 20; x++) {
    int r2 = x * x + y * y, side = (y * c - x * s) / 64;     // side < 0 = the top half
    if (r2 > 410) continue;
    bool on = r2 > 330 || side < -2;                         // outline and solid top
    if (r2 <= 64) on = r2 <= 12 || r2 > 40;                  // the button
    if (on) display.drawPixel(cx + x, cy + y, WHITE);
  }
}

// A phone has the page open but there's no battle yet: the ball rocks every 3 seconds
void drawReady() {
  unsigned long t = millis() - phoneSinceMs;
  int w = wobble(t % 3000);
  drawBanner("A challenger appears!", min(t, 1000UL));
  drawBall(26 + w / 3, 40, w * 0.055f);
  drawWrapped(phase == PH_OVER ? "Ready for the next battle?" : "Phone found! Pick a card to start", 56, 18, 12, 4);
  { display.setCursor(56, 56); display.print(String(cardCount) + (cardCount == 1 ? " card" : " cards")); }
}

// Cards are being chosen on the phone. One card: show it and ask for the other. Both: face to face.
void drawSetup() {
  int t = min(millis() - pickedAtMs, 60000UL);
  if (me.in && opp.in) {
    drawBanner("Ready to fight?", t);
    drawSprite(0, 0, me);
    drawSprite(80, 0, opp);
    display.setTextSize(2); display.setTextColor(WHITE, BLACK);
    display.setCursor(53, 33 + (int)(2 * sinf(t / 300.0f))); display.print("VS");
    display.setTextSize(1); display.setTextColor(WHITE);
    return;
  }
  const Fighter& f = me.in ? me : opp;
  drawBand(f, f.c.hp);
  drawSprite(max(0, 60 - t / 8), (millis() / 600) % 2, f);
  if (t > 480) drawWrapped(me.in ? "Now pick me an opponent!" : "Now pick your card to fight me!", 56, 20, 12, 4);
}

// The winner hops about under a banner, with stars, and the screen says what to do next
void drawResult() {
  int t = min(millis() - overAtMs, 60000UL);
  if (isDraw) {
    drawBanner("It's a draw!", t);
    drawSprite(0, 0, me);
    drawSprite(80, 0, opp);
    display.setTextSize(2); display.setTextColor(WHITE, BLACK);
    display.setCursor(59, 33); display.print("=");
    display.setTextSize(1); display.setTextColor(WHITE);
    return;
  }
  const Fighter& w = iWon ? me : opp;
  drawBanner(iWon ? "You win!" : "I win!", t);
  drawSprite(0, abs((int)(4 * sinf(t / 260.0f))), w);
  fxX = 0; fxLevel = 16;
  if (iWon) {
    int star = t / 2 % 5000;                       // twinkle at half speed, as in a battle
    fxGrow = 1; fxInk = BLACK; fxShape(FX_FAIRY, star, 5000);
    fxGrow = 0; fxInk = WHITE; fxShape(FX_FAIRY, star, 5000);
  }
  drawWrapped((oledText(w.c.name).substring(0, 12) + " wins!").c_str(), 56, 18, 12, 2);
  drawWrapped("Next battle: use your phone", 56, 38, 12, 3);
}

// QR codes: the smallest kind (version 1, 21 x 21, level L), which is all this screen has room for.
// It holds 25 characters if they are all capitals, digits or $%*+-./: and otherwise 17.
uint32_t qrRows[21];              // 1 = dark, bit x = column x

uint8_t gfMul(uint8_t a, uint8_t b) {
  uint8_t r = 0;
  for (; b; b >>= 1) { if (b & 1) r ^= a; a = (a << 1) ^ (a & 128 ? 0x1d : 0); }
  return r;
}

bool makeQr(const char* text) {
  static const char AL[] = "0123456789ABCDEFGHIJKLMNOPQRSTUVWXYZ $%*+-./:";
  uint8_t d[26] = {0};
  int bits = 0, n = strlen(text);
  bool caps = true;
  auto put = [&](int v, int len) { while (len--) { if (v >> len & 1) d[bits >> 3] |= 128 >> (bits & 7); bits++; } };
  auto at = [&](int i) { return (int)(strchr(AL, text[i]) - AL); };
  for (int i = 0; i < n; i++) if (!strchr(AL, text[i])) caps = false;
  if (!n || n > (caps ? 25 : 17)) return false;
  put(caps ? 2 : 4, 4); put(n, caps ? 9 : 8);
  if (!caps) for (int i = 0; i < n; i++) put((uint8_t)text[i], 8);
  else { for (int i = 0; i + 1 < n; i += 2) put(at(i) * 45 + at(i + 1), 11); if (n & 1) put(at(n - 1), 6); }
  put(0, min(4, 152 - bits));
  for (int i = (bits + 7) / 8, k = 0; i < 19; i++, k++) d[i] = k & 1 ? 0x11 : 0xEC;

  uint8_t g[8] = {1}, r[26] = {0}, a = 1;           // seven check bytes
  for (int k = 0; k < 7; k++) { for (int i = k + 1; i > 0; i--) g[i] ^= gfMul(g[i - 1], a); a = gfMul(a, 2); }
  memcpy(r, d, 19);
  for (int i = 0; i < 19; i++) { uint8_t f = r[i]; for (int j = 0; j < 8; j++) r[i + j] ^= gfMul(g[j], f); }
  memcpy(d + 19, r + 19, 7);

  uint32_t base[21] = {0}, used[21] = {0}, m[21];
  auto set = [](uint32_t* q, int x, int y, bool on) { if (on) q[y] |= 1UL << x; else q[y] &= ~(1UL << x); };
  for (int k = 0; k < 3; k++) for (int y = -1; y < 8; y++) for (int x = -1; x < 8; x++) {   // the three corner squares
    int X = (k == 1 ? 14 : 0) + x, Y = (k == 2 ? 14 : 0) + y;
    if (X < 0 || Y < 0 || X > 20 || Y > 20) continue;
    set(used, X, Y, true);
    set(base, X, Y, x >= 0 && x <= 6 && y >= 0 && y <= 6 && (x % 6 == 0 || y % 6 == 0 || (x > 1 && x < 5 && y > 1 && y < 5)));
  }
  for (int i = 8; i < 13; i++) { set(used, i, 6, true); set(used, 6, i, true); set(base, i, 6, !(i & 1)); set(base, 6, i, !(i & 1)); }
  for (int i = 0; i < 9; i++) { set(used, 8, i, true); set(used, i, 8, true); }
  for (int i = 13; i < 21; i++) { set(used, 8, i, true); set(used, i, 8, true); }

  long best = -1;
  for (int mask = 0; mask < 8; mask++) {            // try all eight patterns and keep the easiest to read
    memcpy(m, base, sizeof(m));
    int f = 8 | mask, q = f << 10;
    for (int i = 14; i > 9; i--) if (q >> i & 1) q ^= 0x537 << (i - 10);
    f = ((f << 10) | q) ^ 0x5412;
    auto fmt = [&](int i) { return f >> i & 1; };
    for (int i = 0; i < 6; i++) { set(m, i, 8, fmt(14 - i)); set(m, 8, 5 - i, fmt(5 - i)); }
    set(m, 7, 8, fmt(8)); set(m, 8, 8, fmt(7)); set(m, 8, 7, fmt(6));
    for (int i = 0; i < 8; i++) set(m, 20 - i, 8, fmt(i));
    for (int i = 0; i < 7; i++) set(m, 8, 14 + i, fmt(8 + i));
    set(m, 8, 13, true);
    int k = 0; bool up = true;
    for (int x = 20; x > 0; x -= 2, up = !up) {
      if (x == 6) x--;
      for (int s = 0; s < 21; s++) for (int c = x; c > x - 2; c--) {
        int y = up ? 20 - s : s;
        if (used[y] >> c & 1) continue;
        bool v = k < 208 && (d[k >> 3] >> (7 - (k & 7)) & 1), t = false;
        k++;
        switch (mask) {
          case 0: t = (y + c) % 2 == 0; break;
          case 1: t = y % 2 == 0; break;
          case 2: t = c % 3 == 0; break;
          case 3: t = (y + c) % 3 == 0; break;
          case 4: t = (y / 2 + c / 3) % 2 == 0; break;
          case 5: t = y * c % 2 + y * c % 3 == 0; break;
          case 6: t = (y * c % 2 + y * c % 3) % 2 == 0; break;
          case 7: t = ((y + c) % 2 + y * c % 3) % 2 == 0; break;
        }
        set(m, c, y, v != t);
      }
    }
    long bad = 0; int dark = 0;
    auto get = [&](int x, int y) { return m[y] >> x & 1; };
    for (int way = 0; way < 2; way++) for (int y = 0; y < 21; y++) {
      int run = 0, seen = 0;
      for (int x = 0; x < 21; x++) {
        int v = way ? get(y, x) : get(x, y), last = seen & 1;
        run = x && v == last ? run + 1 : 1;
        if (run == 5) bad += 3; else if (run > 5) bad++;
        seen = (seen << 1 | v) & 0x7FF;
        if (x > 9 && (seen == 0x5D0 || seen == 0x05D)) bad += 40;
        if (!way) dark += v;
        if (!way && x && y && v == last && (int)get(x, y - 1) == v && (int)get(x - 1, y - 1) == v) bad += 3;
      }
    }
    bad += 10 * (abs(dark * 100 / 441 - 50) / 5);
    if (best < 0 || bad < best) { best = bad; memcpy(qrRows, m, sizeof(m)); }
  }
  return true;
}

// A dark code on a lit block, the way round that phones expect, on the left of the blue area
void drawQr(const String& text) {
  static String made;
  if (made != text) { if (!makeQr(text.c_str())) return; made = text; }
  display.fillRect(0, 16, 49, 48, WHITE);
  for (int y = 0; y < 21; y++) for (int x = 0; x < 21; x++) if (qrRows[y] >> x & 1) display.fillRect(3 + 2 * x, 19 + 2 * y, 2, 2, BLACK);
}

// Nobody is playing yet: show how to connect. 1: join the board's own Wi-Fi. 2: open the set-up page.
// 3, once it's on the home Wi-Fi: open the game.
void drawWaiting() {
  bool settling = apNamed && millis() - apNamedMs < SETTLE_MS;
  bool joining = !connectedSinceMs && (pendingConnect || (joinStartedMs && savedAtMs && millis() - savedAtMs < SAVE_RETRY_FOR_MS));
  if (joining) {
    drawBanner("Joining...", 1000);
    drawWrapped(oledText(cfg.ssid).c_str(), 0, 28, 21, 2);
  } else if (WiFi.status() == WL_CONNECTED && !apHoldStartMs && justSetUp() && (settling || (apActive && !apNamed))) {
    long left = settling ? SETTLE_MS - (millis() - apNamedMs) : SETTLE_MS + AP_READ_MS - (toldAtMs ? millis() - toldAtMs : 0);
    // Scanning before the phone has left our hotspot would only time out
    drawBanner("Connected!", 1000);
    display.setCursor(0, 18); display.print("Wait for your phone");
    display.setCursor(0, 28); display.print("to go back to:");
    drawWrapped(oledText(cfg.ssid).c_str(), 0, 40, 21, 1);
    display.setCursor(0, 55); display.print("Code to play in "); display.print(max(left, 0L) / 1000 + 1);
  } else if (WiFi.status() == WL_CONNECTED && !(apActive && apHoldStartMs)) {
    String ip = WiFi.localIP().toString();
    String cards = String(cardCount) + (cardCount == 1 ? " card GBP " : " cards GBP ") + pounds(totalPence);
    drawBanner(battleWaiting() ? (millis() / 3000 % 2 ? "Battle waiting!" : "Scan to carry on") : !storageOk ? SET_FLASH : cardCount && millis() / 4000 % 3 == 2 ? cards.c_str() : "Scan to join battle", 1000);
    drawQr("HTTP://" + ip);
    display.setCursor(54, 18); display.print("Use Wi-Fi:");
    drawWrapped(oledText(cfg.ssid).c_str(), 54, 28, 12, 2);
    drawWrapped(ip.c_str(), 54, ip.length() > 12 ? 47 : 54, 12, 2);
  } else if (apActive) {
    bool joined = WiFi.softAPgetStationNum() > 0;
    drawBanner(joined ? "Now scan this" : "Scan to start", 1000);
    drawQr(joined ? String("HTTP://" AP_ADDRESS) : "WIFI:S:" + apName + ";;");
    if (!joined && strlen(cfg.ssid) && wifiResult.length() && millis() / 3000 % 2) {   // why the last try didn't work
      drawWrapped((oledText(cfg.ssid).substring(0, 12) + ": " + wifiResult).c_str(), 54, 18, 12, 5);
    } else {
      display.setCursor(54, 20); display.print(joined ? "Opens the" : "Join my");
      display.setCursor(54, 30); display.print(joined ? "set-up page" : "Wi-Fi:");
      display.setCursor(54, 46); display.print(joined ? AP_ADDRESS : apName.c_str());
    }
  } else {
    drawBanner("Pok\x90" "card Battle", 1000);   // \x90 is a capital E with its accent in the screen's own lettering
    drawWrapped(("Joining " + String(cfg.ssid) + "...").c_str(), 0, 24, 21, 3);
  }
}

void setInvert(bool on) {
  if (on != inverted) { inverted = on; display.invertDisplay(on); }
}

void drawScreen() {
  unsigned long now = millis();
  while (sceneNow < sceneCount && now - sceneStart >= scenes[sceneNow].ms) {   // step finished
    Scene& s = scenes[sceneNow];
    if (s.type == SC_OPP_HP) shownOppHp = s.to;
    if (s.type == SC_ME_HP) shownMeHp = s.to;
    sceneStart += s.ms;
    sceneNow++;
  }
  if (sceneNow >= sceneCount) {
    if (sceneCount) overAtMs = now;                  // the last step has just finished
    sceneCount = sceneNow = 0;
  }

  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(WHITE);
  bool flash = false;

  if (sceneCount) {
    Scene& s = scenes[sceneNow];
    int t = now - sceneStart;
    int dx = 0, dy = 0;
    // HP bars move during the first 700 ms of their step
    if (s.type == SC_OPP_HP) shownOppHp = s.from + (long)(s.to - s.from) * min(t, 700) / 700;
    if (s.type == SC_ME_HP) shownMeHp = s.from + (long)(s.to - s.from) * min(t, 700) / 700;
    if (s.type == SC_ENTER) dx = max(0, 80 - t / 8);
    if (s.type == SC_OPP_HP && s.to < s.from) {
      dx = wobble(t);
      flash = t < 100;
    }
    if (s.type == SC_FX && s.fxOnMe && s.fx < FX_HEAL && t < 500) dx = (int)(7 * sinf(t * 0.00628f));   // lunge
    if (s.type == SC_KO && opp.hp <= 0) dy = min(48, t / 20);

    if (s.title[0]) drawBanner(s.title, s.type == SC_FX ? 250 : t, s.icon); else drawOpponentBand();
    drawSprite(dx, dy, s.mine ? me : opp);
    if (s.type == SC_KO) {
      display.setTextSize(2); display.setCursor(60, 20); display.print("KO!"); display.setTextSize(1);
      display.setCursor(isDraw ? 56 : 56 + drawTag(iWon, 56, 42) + 4, 43);   // iWon = the player won, so ME is out
      display.print(s.text);
    } else {
      bool myPanel = s.type == SC_ME_HP || (s.type == SC_FX && s.fxOnMe);
      bool under = s.fx >= FX_HEAL && myPanel;         // charging and healing play behind the text
      if (under) drawFx(s.fx, s.fxOnMe, t + s.fxAt, s.fxMs);
      if (myPanel) drawMyPanel(s.text);
      else if (s.type != SC_ENTER || dx == 0) drawWrapped(s.text, 56, s.who ? 28 : 17, 12, 4);
      if (s.type != SC_ENTER || dx == 0) drawWho(s.who);
      if (s.fx >= 0 && !under) drawFx(s.fx, s.fxOnMe, t + s.fxAt, s.fxMs);
    }
  } else if (phase == PH_OVER && millis() - overAtMs < RESULT_MS) {
    drawResult();
  } else if (phase == PH_IDLE && (me.in || opp.in) && phoneHere()) {
    drawSetup();
  } else if (battleWaiting()) {
    drawWaiting();
  } else if (phase == PH_READY) {
    drawOpponentBand();
    drawSprite(0, (now / 600) % 2);
    drawMyPanel(oledText(me.c.name));
    drawWho(WHO_YOU);
    display.setCursor(81, 18); display.print("Your go!");
    for (int i = 0; i < me.energy && i < MAX_ENERGY; i++) display.fillRect(101 + i % 4 * 7, 55 + i / 4 * 5, 5, 4, WHITE);   // energy
  } else if (storageOk && phoneHere() && !(apActive && apHoldStartMs)) {
    drawReady();
  } else {
    drawWaiting();
  }

  if (!hasScreen) return;
  setInvert(flash);
  display.display();
}

void drawIfDue() {
  static unsigned long last = 0;
  bool lively = sceneCount || phase == PH_OVER || (phase == PH_IDLE && phoneHere());
  if (millis() - last < (lively ? 33u : 200u)) return;
  last = millis();
  drawScreen();
}

// ---------------------------------------------------------------------------------------------
// Wi-Fi: station first, setup hotspot as the fallback
// ---------------------------------------------------------------------------------------------
// List the networks nearby. Searching takes the radio off the hotspot for a couple of seconds, so
// it's done before the hotspot opens, never while a phone is on it.
void findNetworks() {
  networksFound = "";
  int n = WiFi.scanNetworks(), shown = 0, best = -1000;
  uint32_t taken = 1;                    // poke1, poke2 and so on: other boards setting up nearby
  for (int i = 0; i < n; i++) {
    String s = WiFi.SSID(i);
    // Use the channel of the network it will probably join: the saved one, or the strongest. The radio can
    // only be on one, so changing it later would drop the phone just as it's about to read the address.
    int rank = s.length() && s == cfg.ssid ? 1000 : WiFi.RSSI(i);
    if (rank > best) { best = rank; apChannel = WiFi.channel(i); }
    int k = s.startsWith("poke") ? s.substring(4).toInt() : 0;
    if (k > 0 && k < 32) { taken |= 1UL << k; continue; }
    if (shown >= 15) continue;
    if (!s.length() || ("\n" + networksFound).indexOf("\n" + s + "\n") >= 0) continue;
    networksFound += s + "\n";
    shown++;
  }
  WiFi.scanDelete();
  int mine = 1;
  while (mine < 31 && (taken >> mine & 1)) mine++;
  apName = "poke" + String(mine);
  Serial.printf("%d networks nearby\n", shown);
}

// Tells a phone that every name is at this board's address, so its check for internet lands on the
// set-up page and it offers to open it. The library's DNSServer isn't used because it turns away
// questions from newer phones (they add an EDNS record), and says a name doesn't exist when asked for
// its IPv6 address. Here those get "no IPv6 address", which is true.
void dnsTick() {
  for (int go = 0; go < 4 && dnsUdp.parsePacket() > 0; go++) {
    uint8_t b[320];
    int len = dnsUdp.read(b, 290), q = 12;
    if (len < 17 || (b[2] & 0xF8) || b[4] || b[5] != 1) continue;      // one ordinary question at a time
    while (q < len && b[q]) q += b[q] + 1;
    q += 5;                                                            // the name's end, its type and its class
    if (q > len) continue;
    int type = b[q - 4] << 8 | b[q - 3];
    bool ours = type == 1 || type == 255;
    String name;
    for (int i = 12; b[i]; i += b[i] + 1) { if (name.length()) name += '.'; for (int k = 1; k <= b[i]; k++) name += (char)b[i + k]; }
    Serial.printf("Name lookup: %s, type %d\n", name.c_str(), type);
    b[2] = 0x84 | (b[2] & 1); b[3] = 0x80;                             // an answer, no error
    b[6] = 0; b[7] = ours; b[8] = b[9] = b[10] = b[11] = 0;
    if (ours) {
      const uint8_t a[] = {0xC0, 12, 0, 1, 0, 1, 0, 0, 0, 30, 0, 4, apIP[0], apIP[1], apIP[2], apIP[3]};
      memcpy(b + q, a, sizeof(a));
      q += sizeof(a);
    }
    dnsUdp.beginPacket(dnsUdp.remoteIP(), dnsUdp.remotePort());
    dnsUdp.write(b, q);
    dnsUdp.endPacket();
  }
}

void startAP() {
  findNetworks();
  WiFi.setAutoReconnect(false);          // a station hunting for a missing network disturbs the hotspot
  WiFi.mode(strlen(cfg.ssid) ? WIFI_AP_STA : WIFI_AP);   // hotspot only, until there is a network to join
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
  WiFi.softAP(apName.c_str(), NULL, apChannel);
  dnsUdp.begin(DNS_PORT);
  apActive = true;
  apNamed = false;
  toldAtMs = 0;
  lastApRetryMs = millis();
  Serial.println("Setup hotspot on: " + apName);
}

void stopAP() {
  dnsUdp.stop();
  WiFi.softAPdisconnect(true);
  WiFi.mode(WIFI_STA);
  WiFi.setAutoReconnect(true);
  apActive = apNamed = false;
  apHoldStartMs = 0;
  Serial.println("Setup hotspot off.");
}

// Swaps the set-up hotspot for one named after the game's address. Nobody has to join it: leaving the set-up
// page drops people into their phone's Wi-Fi list, so that's where the address is.
void nameHotspot() {
  if (!apActive) {
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
    dnsUdp.begin(DNS_PORT);
    apActive = true;
  }
  String name = "Pokecard " + WiFi.localIP().toString();
  WiFi.softAP(name.c_str(), NULL, WiFi.channel());
  apNamed = true;
  apNamedMs = millis();
  apHoldStartMs = 0;
  Serial.println("Hotspot renamed: " + name);
}

bool justSetUp() { return savedAtMs && connectedSinceMs && connectedSinceMs - savedAtMs < SAVE_RETRY_FOR_MS; }

void beginStation() {
  if (!strlen(cfg.ssid)) return;
  WiFi.setHostname(HOST_NAME);
  forgetJoinProblem();
  WiFi.begin(cfg.ssid, cfg.pass);
  joinStartedMs = millis();
  wifiResult = "joining";
  Serial.println("Joining " + String(cfg.ssid));
}

void wifiTick() {
  unsigned long now = millis();
  bool up = WiFi.status() == WL_CONNECTED;

  if (pendingConnect) {                              // new settings from the setup page
    if ((long)(now - pendingConnectAt) < 0) return;
    pendingConnect = false;
    lastConnectedMs = now;
    WiFi.disconnect(false);                          // not before now, or the page's reply would be cut off
    beginStation();
    return;
  }

  String why = joinProblem();
  if (why.length() && joinStartedMs) { wifiResult = why; joinStartedMs = 0; Serial.println("Wi-Fi: " + why); }
  if (!up && joinStartedMs && now - joinStartedMs > JOIN_TIMEOUT_MS) { wifiResult = "no answer"; joinStartedMs = 0; }

  if (up) {
    if (!connectedSinceMs) {
      connectedSinceMs = now;
      joinStartedMs = 0;
      wifiResult = "connected";
      Serial.println("On " + String(cfg.ssid) + ": http://" + WiFi.localIP().toString());
      WiFi.setAutoReconnect(true);
      if (!mdnsStarted && MDNS.begin(HOST_NAME)) { MDNS.addService("http", "tcp", 80); mdnsStarted = true; }
    }
    lastConnectedMs = now;
    bool held = apHoldStartMs && now - apHoldStartMs < AP_HOLD_MS;
    static unsigned long shownFor = 0;               // without a screen, show the address at every start too
    if (apNamed) {
      if ((long)(phoneSeenMs - apNamedMs) > 0 || now - apNamedMs > AP_NAMED_MS) stopAP();
    } else if (apActive && !held && now - connectedSinceMs > AP_LINGER_MS && (!toldAtMs || now - toldAtMs > AP_READ_MS)) {
      shownFor = connectedSinceMs;
      if (justSetUp() || !hasScreen) nameHotspot(); else stopAP();
    } else if (!apActive && !hasScreen && shownFor != connectedSinceMs) {
      shownFor = connectedSinceMs;
      nameHotspot();
    }
  } else {
    if (connectedSinceMs) { wifiDrops++; Serial.println("Wi-Fi lost"); }
    if (apNamed) stopAP();                           // the address in its name may no longer be right
    connectedSinceMs = 0;
    if (!apActive && (!strlen(cfg.ssid) || now - lastConnectedMs > AP_AFTER_MS)) startAP();
    // Just after saving, retry every 10 s even with the phone on the hotspot; otherwise every
    // minute and only when no phone is on it.
    bool afterSave = savedAtMs && now - savedAtMs < SAVE_RETRY_FOR_MS;
    bool retryDue = afterSave ? now - lastApRetryMs > SAVE_RETRY_MS
                              : WiFi.softAPgetStationNum() == 0 && now - lastApRetryMs > AP_RETRY_MS;
    if (apActive && strlen(cfg.ssid) && !joinStartedMs && retryDue) {
      lastApRetryMs = now;
      beginStation();
    }
  }
}

// ---------------------------------------------------------------------------------------------
// Web: setup pages
// ---------------------------------------------------------------------------------------------
const char SETUP_HEAD[] PROGMEM = R"=====(<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="viewport" content="width=device-width, initial-scale=1">
<title>Pok&eacute;card Battle setup</title><style>
body{font-family:ui-monospace,Menlo,Consolas,monospace;background:#9bbc0f;color:#0f380f;padding:14px;max-width:440px;margin:auto;font-size:16px;line-height:1.4}
h1{font-size:1.3em}label{display:block;margin-top:16px;font-weight:bold}
input{width:100%;box-sizing:border-box;padding:12px;font:inherit;border:3px solid #0f380f;background:#e3eeb4;color:#0f380f;border-radius:0}
.hint{font-size:.85em;margin-top:4px}button{margin-top:22px;width:100%;padding:14px;font:inherit;font-weight:bold;background:#0f380f;color:#e3eeb4;border:0}
.nets button{width:auto;margin:6px 6px 0 0;padding:9px 11px;font-weight:normal;background:#e3eeb4;color:#0f380f;border:2px solid #0f380f}
.bad{border:3px solid #0f380f;padding:8px}a{color:inherit}
</style></head><body>)=====";

// Goes by the phone's own address, so a phone on the hotspot gets the set-up page whichever address it asks for
bool onHotspot() { IPAddress a = server.client().remoteIP(); return apActive && a[0] == apIP[0] && a[1] == apIP[1] && a[2] == apIP[2]; }

void sendSetupPage() {
  String h = FPSTR(SETUP_HEAD);
  h.reserve(h.length() + 2600);
  h += "<h1>Pok&eacute;card Battle Wi-Fi setup</h1>";
  if (WiFi.status() == WL_CONNECTED) h += "<p>Already on <b>" + htmlEsc(cfg.ssid) + "</b>. The game is at <b>" + WiFi.localIP().toString() + "</b> for phones on that Wi-Fi. To change it, choose another below.</p>";
  else if (strlen(cfg.ssid) && wifiResult.length()) h += "<p class='bad'>Last try to join <b>" + htmlEsc(cfg.ssid) + "</b>: " + wifiResult + "</p>";
  h += "<form method='POST' action='/setup'>";
  h += "<label for='ssid'>Wi-Fi network</label><input id='ssid' name='ssid' required maxlength='32' value='" + htmlEsc(cfg.ssid) + "' autocomplete='off' autocapitalize='none' autocorrect='off' spellcheck='false'>";
  h += networksFound.length() ? "<div class='hint'>Tap one, or type its name:</div><div class='nets'>" : "<div class='hint'>No networks found nearby. Type its name.</div><div class='nets'>";
  for (int a = 0, b; (b = networksFound.indexOf('\n', a)) >= 0; a = b + 1)
    h += "<button type='button' onclick=\"document.getElementById('ssid').value=this.textContent\">" + htmlEsc(networksFound.substring(a, b)) + "</button>";
  h += "</div>";
  h += "<label for='pass'>Password</label><div style='display:flex;gap:8px'><input id='pass' name='pass' type='password' maxlength='64' autocapitalize='none' autocorrect='off' autocomplete='off' spellcheck='false' style='flex:1;min-width:0'>";
  h += "<button type='button' style='width:auto;margin:0;padding:0 16px' onclick=\"var p=document.getElementById('pass'),s=p.type=='password';p.type=s?'text':'password';this.textContent=s?'Hide':'Show'\">Show</button></div>";
  if (strlen(cfg.pass)) h += "<div class='hint'>Leave blank to keep the saved password.</div>";
  h += "<button type='submit'>Save and connect</button></form>";
  h += "<p class='hint'>Your ESP only sees 2.4 GHz Wi-Fi. Names and passwords are case-sensitive.</p>";
  if (!onHotspot()) h += "<p><a href='/'>Back to the game</a></p>";
  h += "</body></html>";
  sendReply(200, "text/html", h.c_str(), h.length());
}

// Keep new Wi-Fi details and join in a moment. A blank password keeps the saved one for the same network.
void saveWifi(const String& ssid, const String& pass) {
  bool ssidChanged = ssid != String(cfg.ssid);
  strlcpy(cfg.ssid, ssid.c_str(), sizeof(cfg.ssid));
  if (pass.length() || ssidChanged) strlcpy(cfg.pass, pass.c_str(), sizeof(cfg.pass));
  EEPROM.put(0, cfg);
  Serial.println(EEPROM.commit() ? "Wi-Fi details saved" : "ERROR: couldn't save the Wi-Fi details");
  connectedSinceMs = 0;
  toldAtMs = 0;
  wifiResult = "joining";
  pendingConnect = true;
  pendingConnectAt = millis() + 1500;   // let the reply reach the phone first
  savedAtMs = millis();
  apHoldStartMs = 0;                    // the button opened the hotspot for this, so it can close now
  lastApRetryMs = pendingConnectAt;
}

// After saving. The sign-in window on a phone isn't its browser, and it shuts when the hotspot does. So this page
// waits until the ESP has really joined, shows the address while there's time to read it, and then lets the phone go.
// %NET% = the network's name, %AP% = 1 for a phone on the hotspot
const char SAVED_PAGE[] PROGMEM = R"=====(<div id="wait"><h1>Joining...</h1><p>Joining <b>%NET%</b>. Keep this page open for a moment.</p></div>
<div id="bad" class="bad" hidden><p>Couldn't join <b>%NET%</b>: <b id="why"></b>.</p><p><a href="/setup">Try again</a></p></div>
<div id="ok" hidden><h1>It's on your Wi-Fi!</h1><p>The game's address is:</p>
<p id="ip" style="font-size:1.7em;font-weight:bold;margin:8px 0;-webkit-user-select:all;user-select:all"></p>
<button type="button" id="copy" style="margin:0">Copy it</button>
<ol><li id="n"></li><li>Open your browser and type the address, or paste it. If your ESP has a screen, you can scan the code on that.</li></ol>
<p class="hint" id="miss">Missed it? For 3 minutes your phone's Wi-Fi list also shows <b>Pokecard <span id="ip2"></span></b>. Don't join it, just read the number.</p></div>
<a id="go" hidden style="padding:14px;text-align:center;font-weight:bold;background:#0f380f;color:#e3eeb4;text-decoration:none">Open the game</a>
<script>
var AP=%AP%,ip='',lost=0;
function $(i){return document.getElementById(i)}
var W=document.querySelector('#wait b').outerHTML;
function link(){$('go').href='http://'+ip;$('go').hidden=false;$('go').style.display='block'}
function left(n){$('n').innerHTML=!AP?'Your phone needs to be on '+W+'.':n>0?'In '+n+(n>1?' seconds':' second')+' this page may close, and your phone goes back to '+W+'.':'Check your phone is back on '+W+'. If not, choose it in its Wi-Fi settings.'}
function tick(){fetch('/setup/status',{cache:'no-store'}).then(function(r){return r.json()}).then(function(s){
lost=0;$('bad').hidden=!s.why;$('why').textContent=s.why;$('wait').hidden=!!(s.on||s.why);
if(s.on){ip=s.ip;$('ok').hidden=false;$('miss').hidden=!AP;$('ip').textContent=$('ip2').textContent=ip;left(s.left);if(!AP)return link()}
setTimeout(tick,1000)}).catch(function(){if(ip&&++lost>1){left(0);link()}else setTimeout(tick,1000)})}
$('copy').onclick=function(){var t=document.createElement('textarea');t.value=ip;document.body.appendChild(t);t.select();document.execCommand('copy');t.remove();this.textContent='Copied'};
setTimeout(tick,1500)
</script></body></html>)=====";

void handleSetupSave() {
  String ssid = server.arg("ssid");
  ssid.trim();
  if (!ssid.length()) { server.send(400, "text/plain", "Enter a Wi-Fi network"); return; }
  String h = FPSTR(SETUP_HEAD);
  h += FPSTR(SAVED_PAGE);
  h.replace("%AP%", onHotspot() ? "1" : "0");
  h.replace("%NET%", htmlEsc(ssid));
  sendReply(200, "text/html", h.c_str(), h.length());
  saveWifi(ssid, server.arg("pass"));
}

// How the joining is going, for the page above
void handleSetupStatus() {
  bool on = WiFi.status() == WL_CONNECTED && !pendingConnect && connectedSinceMs;
  if (on && !toldAtMs && onHotspot()) { toldAtMs = millis(); Serial.println("Phone has the address"); }
  bool bad = !on && wifiResult.length() && wifiResult != "joining" && wifiResult != "connected";
  long left = toldAtMs ? (long)AP_READ_MS - (long)(millis() - toldAtMs) : 0;
  sendJson(200, "{\"on\":" + String(on ? "true" : "false") + ",\"ip\":\"" + (on ? WiFi.localIP().toString() : String("")) +
                "\",\"left\":" + String(max(0L, left / 1000)) + ",\"why\":\"" + (bad ? jsonEsc(wifiResult.c_str()) : String("")) + "\"}");
}

// Wi-Fi setup over USB: a line of  wifi<tab>network<tab>password   (tools/set-wifi.ps1 sends it)
String screenHex() {
  const uint8_t* b = display.getBuffer();
  const char* d = "0123456789abcdef";
  String s;
  s.reserve(2050);
  for (int i = 0; i < 1024; i++) { s += d[b[i] >> 4]; s += d[b[i] & 15]; }
  return s;
}

void serialTick() {
  static String line;
  while (Serial.available()) {
    char c = Serial.read();
    if (c != '\n') { if (c != '\r' && line.length() < 120) line += c; continue; }
    int a = line.indexOf('\t'), b = line.indexOf('\t', a + 1);
    if (line == "forget") {                          // back to a brand new board, but keep the cards
      memset(&cfg, 0, sizeof(cfg)); cfg.magic = CFG_MAGIC;
      EEPROM.put(0, cfg); EEPROM.commit();
      Serial.println("Wi-Fi forgotten, restarting"); delay(200); ESP.restart();
    }
    if (line == "hotspot" && (!apActive || apNamed)) { apHoldStartMs = millis(); startAP(); }   // same as holding the button
    if (line == "screen") Serial.println("screen " + screenHex());
    if (line.startsWith("wifi\t") && b > a + 1) saveWifi(line.substring(a + 1, b), line.substring(b + 1));
    line = "";
  }
}

// ---------------------------------------------------------------------------------------------
// Web: game API
// ---------------------------------------------------------------------------------------------
// Send all of a reply, however slow the link. The web server's own send() gives up after a second
// without an answer from the phone, which on busy Wi-Fi cut replies short. Keeps drawing meanwhile.
bool sendAll(const char* data, size_t len) {
  WiFiClient client = server.client();
  unsigned long quiet = millis();
  char chunk[536];                                  // one full packet: fewer packets, fewer to lose
  for (size_t done = 0; done < len;) {
    size_t n = roomToSend(client, min(len - done, sizeof(chunk)));
    if (n) {
      memcpy_P(chunk, data + done, n);              // works for flash and memory alike
      n = client.write((const uint8_t*)chunk, n);
    }
    if (n) { done += n; quiet = millis(); continue; }
    if (!client.connected() || millis() - quiet > SEND_PATIENCE_MS) {
      Serial.printf("Reply cut short: %u of %u bytes\n", done, len);
      return false;
    }
    drawIfDue();
    delay(1);
  }
  return true;
}

void sendReply(int code, const char* type, const char* data, size_t len) {
  server.setContentLength(len);
  server.send(code, type, "");                      // just the headers
  sendAll(data, len);
}

// Every /api/ request comes through here. Any of them means a phone has the page open
void noteRequest() {
  String url = server.uri();
  if (!url.startsWith("/api/")) return;
  phoneCheckedIn();
  if (url != "/api/ping") Serial.printf("%s %s (%u bytes free)\n", server.method() == HTTP_GET ? "GET" : "POST", url.c_str(), ESP.getFreeHeap());
}

void sendJson(int code, const String& j) {
  noteRequest();
  server.sendHeader("Cache-Control", "no-store");
  sendReply(code, "application/json", j.c_str(), j.length());
}

// The page goes out squashed, unless page.h has changed since tools/pack-page.js last ran
constexpr uint32_t pageSum(const char* s, size_t n) {
  uint32_t h = 2166136261u;
  for (size_t i = 0; i < n; i++) h = (h ^ (uint8_t)s[i]) * 16777619u;
  return h;
}
constexpr uint32_t PAGE_SUM = pageSum(PAGE_HTML, sizeof(PAGE_HTML) - 1);
constexpr bool PAGE_PACKED = PAGE_SUM == PAGE_GZ_SOURCE;

// One piece of a reply whose length isn't known in advance
void sendPiece(const String& s) {
  char size[8];
  snprintf(size, sizeof(size), "%x\r\n", s.length());
  sendAll(size, strlen(size)) && sendAll(s.c_str(), s.length()) && sendAll("\r\n", 2);
}

void sendError(int code, const String& msg) { sendJson(code, "{\"error\":\"" + jsonEsc(msg.c_str()) + "\"}"); }

bool readBody(JsonDocument& doc) {
  if (!deserializeJson(doc, server.arg("plain"))) return true;
  sendError(400, "The ESP couldn't read that request");
  return false;
}

String fighterJson(const Fighter& f, bool withSprite) {
  if (!f.in) return "null";
  return "{\"hp\":" + String(f.hp) + ",\"energy\":" + String(f.energy) + ",\"doom\":" + String(f.doomed ? "true" : "false") + ",\"rest\":" + String(f.rest) + ",\"how\":" + String(f.miss ? f.how : 0) + ",\"hurt\":" + String(f.hurt) + ",\"burn\":" + String(f.burning ? "true" : "false") + ",\"card\":" + cardJson(f.c, -1, withSprite) + "}";
}

// GET /api/state?lite=1 leaves the sprites out, for a phone that already has them
void handleState() {
  bool sprites = server.arg("lite") != "1";
  String j;
  j.reserve(sprites ? 3800 : 1800);
  j += "{\"turn\":" + String(turnNo) + ",\"phase\":\"";
  j += phase == PH_READY ? "ready" : phase == PH_OVER ? "over" : "idle";
  j += "\",\"won\":" + String(iWon ? "true" : "false") + ",\"draw\":" + String(isDraw ? "true" : "false");
  j += ",\"count\":" + String(cardCount) + ",\"max\":" + String(maxCards) + ",\"totalPence\":" + String(totalPence);
  j += ",\"fw\":\"" FW_VERSION "\",\"storage\":" + String(storageOk ? "true" : "false") + ",\"heap\":" + String(ESP.getFreeHeap());
  j += ",\"uptime\":" + String(millis() / 1000) + ",\"started\":\"" + startReason() + "\",\"startCode\":" + String(startCode());
  j += ",\"signal\":" + String(WiFi.RSSI()) + ",\"wifiDrops\":" + String(wifiDrops) + ",\"mv\":" + String(supplyMv());
  j += ",\"mvMin\":" + String(vccMin) + ",\"slowest\":" + String(slowestLoop);
  j += ",\"opp\":" + fighterJson(opp, sprites);
  j += ",\"me\":" + fighterJson(me, sprites) + "}";
  sendJson(200, j);
}

// Choose a card for one side. Body: {"slot":12} for a saved card, or a whole card (a random one is
// never saved). Nothing starts until /api/fight, so either side can still be changed or cleared.
void setFighter(Fighter& f) {
  JsonDocument doc;
  if (!readBody(doc)) return;
  String err = "That card isn't in the collection";
  bool ok = doc["slot"].is<int>() && doc["slot"].as<int>() >= 0 ? readSlot(doc["slot"], work)
                                                               : cardFromJson(doc.as<JsonObjectConst>(), work, err);
  if (!ok) { sendError(400, err); return; }
  if (!canFight(work)) { sendError(400, "That card can't fight: it has no HP or no attacks"); return; }
  f.c = work;
  f.in = true;
  phase = PH_IDLE;
  pickedAtMs = millis();
  freshCards();
  clearScenes();
  handleState();
}

// Body: {"side":"me"} or {"side":"opp"}
void handleClear() {
  JsonDocument doc;
  if (!readBody(doc)) return;
  Fighter& f = strcmp(doc["side"] | "", "me") ? opp : me;
  f.in = false;
  phase = PH_IDLE;
  pickedAtMs = millis();
  freshCards();
  clearScenes();
  handleState();
}

void startFight(const char* line) {
  freshCards();
  phase = PH_READY;
  lastReply = "";
  clearScenes();
  addScene(SC_ENTER, MS_ENTER, 0, 0, "Go!", oledText(me.c.name));
  scenes[sceneCount - 1].mine = true; scenes[sceneCount - 1].who = WHO_YOU;
  addScene(SC_ENTER, MS_ENTER, 0, 0, line, oledText(opp.c.name));
  scenes[sceneCount - 1].who = WHO_ME;
}

void handleFight() {
  if (!me.in || !opp.in) { sendError(409, "Pick both cards first"); return; }
  startFight("enters the battle!");
  handleState();
}

String blowText(const Blow& b) {
  return b.missed ? "Can't move!" : b.charge ? "Saves up energy" : b.effect == EF_ENERGY ? "Powers up" : b.selfOnly ? "Heals" : "Attack!";
}

String blowTitle(const Blow& b) { return b.missed ? String("Misses a turn") : b.charge ? String("Charging") : oledText(b.name); }

int fxOf(const Fighter& a, const Blow& b) {
  return b.charge || b.effect == EF_ENERGY ? FX_CHARGE : b.selfOnly ? FX_HEAL : fxFor(a.c.type);
}

// One side's move: say it, play the effect, then show the result. Charging and healing land on the
// one doing it, and their effect carries on while the result shows, so every move takes as long.
void addBlow(const Fighter& a, const Blow& b, bool byMe, int hpFrom, int hpTo) {
  bool self = b.charge || b.selfOnly, onMe = byMe == self;
  int fx = fxOf(a, b), len = self ? MS_FX + MS_BLOW : MS_FX;
  String text = blowText(b), title = blowTitle(b);
  int first = sceneCount;
  uint8_t who = self || b.missed ? (byMe ? WHO_YOU : WHO_ME) : byMe ? WHO_YOU_HIT : WHO_ME_HITS;
  if (b.missed) {
    addScene(SC_SAY, MS_FX, 0, 0, text, title);
    scenes[sceneCount - 1].mine = byMe; scenes[sceneCount - 1].who = who;
    return;
  }
  addScene(SC_SAY, MS_SAY, 0, 0, text, title);
  if (!self) scenes[sceneCount - 1].icon = fx;       // attack effects are in type order
  addScene(SC_FX, MS_FX, 0, 0, text, title);
  if (!self) scenes[sceneCount - 1].icon = fx;
  setSceneFx(fx, onMe, 0, len);
  addScene(onMe ? SC_ME_HP : SC_OPP_HP, MS_BLOW, hpFrom, hpTo, resultText(b));
  if (self) setSceneFx(fx, onMe, MS_FX, len);
  for (int i = first; i < sceneCount; i++) scenes[i].who = who;
}

// An attack that also changes its own HP gets another step, on its own HP bar
void addSelf(const Blow& b, bool byMe, int hp) {
  if (!b.self || b.selfOnly) return;
  addScene(byMe ? SC_ME_HP : SC_OPP_HP, MS_BLOW, hp - b.self, hp, b.self < 0 ? "Hurts itself! " + String(b.self) + " HP" : "Heals " + String(b.self));
  scenes[sceneCount - 1].who = byMe ? WHO_YOU : WHO_ME;
}

// Time's up for whoever was doomed a turn ago
void addDoom(Fighter& f, bool isMe) {
  addScene(isMe ? SC_ME_HP : SC_OPP_HP, MS_BLOW, f.hp, 0, "Time's up!");
  scenes[sceneCount - 1].who = isMe ? WHO_YOU : WHO_ME;
  f.hp = 0;
}

String resultText(const Blow& b) {
  if (b.charge) return "+1 energy";
  if (b.failed) return "Tails! It fails";
  if (b.damage) {
    static const char* const took[] = {" asleep!", " paralysed!", " confused!", " blocked!", " poisoned!", " burned!"};
    String s = "-" + String(b.damage) + " HP";
    if (b.worked && b.effect >= EF_ASLEEP && b.effect <= EF_BURNED) s += String(",") + took[b.effect - EF_ASLEEP];
    if (b.weak) s += " Super hit!"; else if (b.resist) s += " Resisted";
    return s;
  }
  if (b.by && !b.damage && !(b.effect && b.worked)) return b.by <= BY_COIN_EACH_ENERGY ? "All tails! No damage" : "No energy, no damage";
  if (b.effect == EF_KO_LOW && !b.worked) return "No KO: over " + String(b.amount) + " HP";
  if (b.effect && !b.worked) return b.coin == 0 ? "Tails! No effect" : "No effect";
  switch (b.effect) {
    case EF_ENERGY:    return "+" + String(b.amount) + " energy";
    case EF_ASLEEP:    return "Fell asleep!";
    case EF_PARALYSED: return "Paralysed!";
    case EF_CONFUSED:  return "Confused!";
    case EF_BLOCKED:   return "Blocked!";
    case EF_POISONED:  return "Poisoned!";
    case EF_BURNED:    return "Burned!";
    case EF_KO: case EF_KO_LOW: case EF_KO_ILL: return "Gone!";
    case EF_DOOM:      return "Doomed! One turn left";
  }
  if (b.heal) return "Healed " + String(b.heal);
  return "No effect";
}

// Ends with both sides' HP and energy after the move, the player's first
String blowJson(const Blow& b) {
  return "{\"charge\":" + String(b.charge ? "true" : "false") + ",\"name\":\"" + jsonEsc(b.name) + "\",\"damage\":" + String(b.damage) +
         ",\"heal\":" + String(b.heal) + ",\"roll\":" + String(b.roll) + ",\"weak\":" + String(b.weak ? "true" : "false") +
         ",\"resist\":" + String(b.resist ? "true" : "false") + ",\"selfOnly\":" + String(b.selfOnly ? "true" : "false") +
         ",\"effect\":" + String(b.effect) + ",\"worked\":" + String(b.worked ? "true" : "false") + ",\"missed\":" + String(b.missed ? "true" : "false") + ",\"amount\":" + String(b.amount) +
         ",\"coin\":" + String(b.coin) + ",\"flip\":" + String(b.flip) + ",\"by\":" + String(b.by) + ",\"used\":" + String(b.used) + ",\"failed\":" + String(b.failed ? "true" : "false") + ",\"self\":" + String(b.self) +
         ",\"hp\":[" + String(me.hp) + "," + String(opp.hp) + "],\"en\":[" + String(me.energy) + "," + String(opp.energy) + "]}";
}

// Poison and burns hurt both sides at the same moment, so both can be knocked out together.
// Gives back how much each side lost, as [me,opponent].
String betweenTurns() {
  int lost[2] = { 0, 0 };
  if (opp.hp > 0 && me.hp > 0) for (int side = 1; side >= 0; side--) {
    Fighter& f = side ? opp : me;
    bool burn = f.burning;
    if (!(lost[side] = suffer(f))) continue;
    addScene(side ? SC_OPP_HP : SC_ME_HP, MS_BLOW, f.hp + lost[side], f.hp, String(burn ? "Burn! -" : "Poison! -") + String(lost[side]) + " HP");
    scenes[sceneCount - 1].who = side ? WHO_ME : WHO_YOU;
  }
  return "[" + String(lost[0]) + "," + String(lost[1]) + "]";
}

// Body: {"attack":0} or {"charge":true}. The whole turn is worked out and answered at once; the
// OLED then plays it back, so the phone never waits for an animation.
void handleAttack() {
  JsonDocument doc;
  if (!readBody(doc)) return;
  // Each move is numbered. If a reply went missing the phone sends the same number again, and gets
  // the same reply instead of playing the move twice.
  if (doc["turn"].is<uint32_t>()) {
    uint32_t t = doc["turn"];
    if (t + 1 == turnNo && lastReply.length()) { sendJson(200, lastReply); return; }
    if (t != turnNo) { sendError(409, "That move is out of date"); return; }
  }
  if (phase != PH_READY) { sendError(409, phase == PH_OVER ? "The battle is over" : "Pick both cards first"); return; }
  int i = doc["attack"] | -1;
  bool wantCharge = doc["charge"] | false;
  if (!wantCharge) {
    if (i < 0 || i >= me.c.attackCount) { sendError(400, "No such attack"); return; }
    if (me.c.attacks[i].cost > me.energy) { sendError(409, "Not enough energy for that attack"); return; }
    if (me.rest == 255 || me.rest == i + 1) { sendError(409, "It has to rest from that this turn"); return; }
  }

  clearScenes();
  int oppWas = opp.hp, meWas = me.hp;
  if (me.miss == 2) me.miss = 0;
  me.rest = 0;
  bool myLastTurn = me.doomed;
  const char* doom = "";                            // whose time ran out
  Blow mine = wantCharge ? charge(me) : strike(me, opp, i);
  int meAfterMine = me.hp;
  String mineJson = blowJson(mine), theirJson = "null", extraJson = "null";
  if (mine.charge || mine.selfOnly) addBlow(me, mine, true, meWas, me.hp);
  else addBlow(me, mine, true, oppWas, opp.hp);
  addSelf(mine, true, me.hp);
  if (myLastTurn && opp.hp > 0 && me.hp > 0) { addDoom(me, true); doom = "me"; }

  String hurt = betweenTurns();
  if (opp.hp > 0 && me.hp > 0) {
    bool missed = opp.miss == 1;
    for (int go = 0; go < 2; go++) {                 // a second go only if the player has to miss a turn
      int oppBefore = opp.hp, meBefore = me.hp;
      Blow theirs = missed && !go ? missTurn(opp) : opponentTurn();
      if (me.hp > 0) me.energy = min(me.energy + 1, MAX_ENERGY);
      (go ? extraJson : theirJson) = blowJson(theirs);
      if (theirs.charge || theirs.selfOnly) addBlow(opp, theirs, false, oppBefore, opp.hp);
      else addBlow(opp, theirs, false, meBefore, me.hp);
      addSelf(theirs, false, opp.hp);
      if (opp.doomed && opp.hp > 0 && me.hp > 0) { addDoom(opp, false); doom = "opp"; }
      hurt += "," + betweenTurns();
      if (me.miss != 1 || me.hp <= 0 || opp.hp <= 0) break;
      me.miss = 2; me.rest = 0;
      if (me.doomed) { addDoom(me, true); doom = "me"; break; }     // the turn it misses was its last
      hurt += "," + betweenTurns();                  // the turn it misses still counts as one
      if (me.hp <= 0 || opp.hp <= 0) break;
    }
  }

  if (opp.hp <= 0 || me.hp <= 0) {
    phase = PH_OVER;
    isDraw = opp.hp <= 0 && me.hp <= 0;
    iWon = opp.hp <= 0 && !isDraw;
    addScene(SC_KO, MS_KO, 0, 0, isDraw ? "Both out!" : "is out!", "Knocked out!");
  }

  String j = "{\"opponentHp\":" + String(opp.hp) + ",\"playerHp\":" + String(me.hp);
  j += ",\"playerHpAfterAttack\":" + String(meAfterMine);
  j += ",\"playerEnergy\":" + String(me.energy) + ",\"opponentEnergy\":" + String(opp.energy);
  j += ",\"defeated\":" + String(opp.hp <= 0 ? "true" : "false") + ",\"over\":" + String(phase == PH_OVER ? "true" : "false");
  j += ",\"won\":" + String(phase == PH_OVER && iWon ? "true" : "false") + ",\"draw\":" + String(phase == PH_OVER && isDraw ? "true" : "false");
  j += ",\"attack\":" + mineJson + ",\"counterAttack\":" + theirJson + ",\"extraAttack\":" + extraJson;
  j += ",\"hurt\":[" + hurt + "],\"doom\":\"" + doom + "\"}";
  turnNo++;
  lastReply = j;
  sendJson(200, j);
  if (phase == PH_OVER) recordResult();   // after replying: writing to flash takes a moment
}

void rematch() {
  if (me.in && opp.in) startFight(phase == PH_IDLE ? "enters the battle!" : "is back for more!");
}

void handleRematch() { rematch(); handleState(); }

void handleReset() {
  me.in = opp.in = false;
  me.hp = opp.hp = me.energy = opp.energy = 0;
  phase = PH_IDLE;
  clearScenes();
  handleState();
}

// GET /api/cards?from=0&n=20&sprites=1  ->  {"cards":[...],"next":20}   next = -1 at the end
void handleListCards() {
  int from = max(0, (int)server.arg("from").toInt());
  int n = constrain((int)server.arg("n").toInt(), 1, 50);
  bool sprites = server.arg("sprites") == "1";
  noteRequest();
  server.sendHeader("Cache-Control", "no-store");
  server.setContentLength(CONTENT_LENGTH_UNKNOWN);
  server.send(200, "application/json", "");
  String j;                                         // sent about 1 KB at a time
  j.reserve(2600);
  j = "{\"cards\":[";
  int sent = 0, s = from;
  for (; s < MAX_CARDS && sent < n; s++) {
    if (!slotKey[s] || !readSlot(s, work)) continue;
    if (sent++) j += ',';
    j += cardJson(work, s, sprites);
    if (j.length() > 1000) { sendPiece(j); j = ""; }
    yield();
  }
  int next = -1;
  for (; s < MAX_CARDS; s++) if (slotKey[s]) { next = s; break; }
  sendPiece(j + "],\"next\":" + String(next) + "}");
  server.sendContent("");
}

String savedJson(int slot) {
  return "{\"slot\":" + String(slot) + ",\"count\":" + String(cardCount) + ",\"totalPence\":" + String(totalPence) + "}";
}

// Wins and losses are kept unless the request includes them (restoring a backup does)
void handleSaveCard() {
  if (!storageOk) { sendError(500, "No card storage. Set Flash Size to 4MB (FS:2MB) and upload again"); return; }
  JsonDocument doc;
  if (!readBody(doc)) return;
  static Card fresh;
  String err;
  if (!cardFromJson(doc.as<JsonObjectConst>(), fresh, err)) { sendError(400, err); return; }
  uint32_t oldPence = 0;
  int slot = findCard(fresh.id, fresh.variant, work);
  if (slot >= 0) {
    oldPence = work.pence;
    if (!doc["wins"].is<int>()) { fresh.wins = work.wins; fresh.losses = work.losses; }
    if (!fresh.pence) { fresh.pence = work.pence; fresh.priceAt = work.priceAt; }
  }
  slot = saveCard(fresh, oldPence, slot);
  if (slot < 0) { sendError(507, cardCount >= maxCards ? "The collection is full" : "The ESP couldn't write to its memory"); return; }
  sendJson(200, savedJson(slot));
}

// Body: {"slot":12,"id":"base1-58"} - the id guards against deleting the wrong card
void handleDeleteCard() {
  JsonDocument doc;
  if (!readBody(doc)) return;
  int slot = doc["slot"] | -1;
  if (!readSlot(slot, work) || strcmp(work.id, doc["id"] | "")) { sendError(404, "That card isn't in the collection"); return; }
  uint32_t pence = work.pence;
  memset(&work, 0, sizeof(work));
  if (!writeSlot(slot, work)) { sendError(500, "The ESP couldn't write to its memory"); return; }
  slotKey[slot] = 0;
  cardCount--; totalPence -= pence;
  sendJson(200, savedJson(slot));
}

void handleClearCards() {
  JsonDocument doc;
  if (!readBody(doc)) return;
  if (strcmp(doc["confirm"] | "", "delete all cards")) { sendError(400, "Not confirmed"); return; }
  clearCards();
  sendJson(200, savedJson(-1));
}

// What the little screen is showing: 1024 bytes in hex, in the order the SSD1306 keeps them (8 rows of
// 128 columns, 8 pixels to a byte, top pixel = low bit). For screenshots: node tools/screenshot.js <address>
void handleScreen() { sendJson(200, "{\"screen\":\"" + screenHex() + "\"}"); }

void handleRoot() {
  if (onHotspot()) { Serial.println("Set-up page opened as " + server.hostHeader()); sendSetupPage(); return; }   // no internet here, so no game
  // The phone keeps its copy and asks each time whether it's still the latest one
  char tag[12];
  snprintf(tag, sizeof(tag), "\"%08x\"", PAGE_SUM);
  server.sendHeader("Cache-Control", "no-cache");
  server.sendHeader("ETag", tag);
  if (server.header("If-None-Match").indexOf(tag) >= 0) { server.send(304, "text/html", ""); return; }
  if (PAGE_PACKED) {                                // every phone browser can unpack this
    server.sendHeader("Content-Encoding", "gzip");
    sendReply(200, "text/html", (const char*)PAGE_GZ, sizeof(PAGE_GZ));
  } else {
    sendReply(200, "text/html", PAGE_HTML, sizeof(PAGE_HTML) - 1);
  }
}

void handleNotFound() {
  if (onHotspot()) {   // phones checking for internet get sent to the setup page
    Serial.println("Phone asked for " + server.hostHeader() + server.uri());
    server.sendHeader("Cache-Control", "no-store");
    server.sendHeader("Location", "http://" AP_ADDRESS "/setup", true);
    server.send(302, "text/plain", "");
  } else {
    sendError(404, "Not found");
  }
}

// ---------------------------------------------------------------------------------------------
void buttonTick() {
  static unsigned long downAt = 0;
  static bool longDone = false;
  bool down = digitalRead(BUTTON_PIN) == LOW;
  unsigned long now = millis();
  if (down && !downAt) { downAt = now ? now : 1; longDone = false; }
  if (down && !longDone && now - downAt > 4000) {
    longDone = true;
    apHoldStartMs = now;
    if (!apActive || apNamed) startAP();
    me.in = opp.in = false; phase = PH_IDLE; clearScenes();
  }
  if (!down && downAt) {
    downAt = 0;                                    // a quick press does nothing: the phone runs the battle
  }
}

// Is there a screen on these pins? Sets oledAddr when one answers.
bool screenOn(uint8_t sda, uint8_t scl) {
  startI2c(sda, scl);
  for (uint8_t addr : {0x3C, 0x3D}) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      oledAddr = addr;
      Serial.printf("OLED found: SDA %d, SCL %d, address 0x%02X\n", sda, scl, addr);
      return true;
    }
  }
  return false;
}

// The known boards first, then every other pair of pins that is safe to try
bool findScreen() {
  delay(100);                                     // give the screen time to wake up
  for (auto& p : OLED_PINS) if (screenOn(p[0], p[1])) return true;
  for (uint8_t sda : OLED_MORE) for (uint8_t scl : OLED_MORE) {
    if (sda != scl && screenOn(sda, scl)) return true;
    yield();
  }
  Serial.println("No screen found. The game works without one");
  return false;
}

void setup() {
  Serial.begin(115200);
  Serial.println("\nPokecard Battle " FW_VERSION);
  Serial.println("Last restart: " + startReason());
  randomSeed(hardwareRandom());

  hasScreen = findScreen();
  pinMode(BUTTON_PIN, INPUT_PULLUP);     // after the search, which may borrow this pin
  if (!display.begin(SSD1306_SWITCHCAPVCC, oledAddr, true, false)) Serial.println("OLED: not enough memory");
  display.setTextWrap(false);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.setCursor(19, 0); display.print("POK\x90" "CARD BATTLE");
  display.setCursor(0, 28); display.print("Loading cards...");
  display.display();

  EEPROM.begin(256);
  EEPROM.get(0, cfg);
  if (cfg.magic != CFG_MAGIC) { memset(&cfg, 0, sizeof(cfg)); cfg.magic = CFG_MAGIC; }
  cfg.ssid[32] = cfg.pass[64] = 0;

  storageOk = startStorage();
  if (storageOk) { maxCards = roomForCards(MAX_CARDS); loadIndex(); }
  Serial.printf("%d cards, %u bytes free memory\n", cardCount, ESP.getFreeHeap());

  WiFi.persistent(false);                // the Wi-Fi details are in our own settings
  WiFi.mode(WIFI_STA);
  WiFi.disconnect();                     // forget anything an earlier program left behind
  neverSleep();                          // answer the phone straight away
  WiFi.setAutoReconnect(true);
  watchWifi();
  lastConnectedMs = millis();
  if (strlen(cfg.ssid)) beginStation(); else startAP();

  server.on("/", handleRoot);
  server.on("/setup", HTTP_GET, sendSetupPage);
  server.on("/setup", HTTP_POST, handleSetupSave);
  server.on("/setup/status", HTTP_GET, handleSetupStatus);
  server.on("/api/state", HTTP_GET, handleState);
  server.on("/api/ping", HTTP_GET, []() { sendJson(200, "{}"); });   // the page is still open
  server.on("/api/screen", HTTP_GET, handleScreen);
  server.on("/api/set-opponent", HTTP_POST, []() { setFighter(opp); });
  server.on("/api/set-player", HTTP_POST, []() { setFighter(me); });
  server.on("/api/player-attack", HTTP_POST, handleAttack);
  server.on("/api/fight", HTTP_POST, handleFight);
  server.on("/api/clear", HTTP_POST, handleClear);
  server.on("/api/rematch", HTTP_POST, handleRematch);
  server.on("/api/reset", HTTP_POST, handleReset);
  server.on("/api/cards", HTTP_GET, handleListCards);
  server.on("/api/cards", HTTP_POST, handleSaveCard);
  server.on("/api/cards/delete", HTTP_POST, handleDeleteCard);
  server.on("/api/cards/clear", HTTP_POST, handleClearCards);
  server.onNotFound(handleNotFound);
  keepHeader(server, "If-None-Match");
  server.begin();
}

void loop() {
  unsigned long loopStart = millis();
  if (apActive) dnsTick();
  server.handleClient();
  if (mdnsStarted) updateMdns();
  buttonTick();
  serialTick();

  unsigned long now = millis();
  static unsigned long lastWifi = 0, lastBeat = 0, loops = 0, worst = 0;
  if (now - lastWifi >= 1000) { lastWifi = now; wifiTick(); }
  drawIfDue();

  // A line every 10 s while the hotspot is up, to show the board is keeping up
  static unsigned long lastVcc = 0;
  if (now - lastVcc >= 500) { lastVcc = now; vccMin = min(vccMin, supplyMv()); }

  loops++;
  slowestLoop = max(slowestLoop, millis() - loopStart);
  worst = max(worst, millis() - loopStart);
  if (apActive && now - lastBeat >= 10000) {
    Serial.printf("alive: %lu loops, slowest %lu ms, %d on the hotspot, %u bytes free, Wi-Fi: %s\n", loops, worst, WiFi.softAPgetStationNum(), ESP.getFreeHeap(), wifiResult.length() ? wifiResult.c_str() : "not set");
    lastBeat = now; loops = worst = 0;
  }
}
