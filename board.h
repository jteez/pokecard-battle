// Everything that differs between an ESP8266 and an ESP32. There's one sketch for both: picking the board in
// Arduino decides which half of this file is used, because it defines ESP32 when an ESP32 board is chosen.
#pragma once
#include <LittleFS.h>
#include <Wire.h>

#ifdef ESP32
// ---------------------------------------------------------------------------------------------
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
typedef WebServer GameServer;

const uint8_t OLED_PINS[][2] = {{21, 22}, {22, 21}, {5, 4}, {4, 5}};   // SDA, SCL to try. A screen is optional
const uint8_t OLED_MORE[] = {};
#define SET_FLASH "Card storage failed"

inline void startI2c(uint8_t sda, uint8_t scl) { Wire.end(); Wire.begin(sda, scl); }   // the pins can't be changed while it's running

// The folder has to exist first, unlike on an ESP8266
inline bool startStorage() { return LittleFS.begin(true) && (LittleFS.exists("/c") || LittleFS.mkdir("/c")); }
// The usual partitions leave less than 2 MB for cards. Files take 8 KB, with a little kept back
inline int roomForCards(int most) { return min(most, (int)(LittleFS.totalBytes() / 8192 - 6) * 8); }

inline uint32_t hardwareRandom() { return esp_random(); }
inline uint16_t supplyMv() { return 0; }                                // it can't measure its own supply
inline int startCode() { return esp_reset_reason(); }
inline String startReason() {
  static const char* const why[] = { "Unknown", "Power on", "Reset pin", "Restarted", "Crash", "Watchdog", "Watchdog", "Watchdog", "Sleep", "Low power", "SDIO" };
  return startCode() < 11 ? why[startCode()] : why[0];
}

inline void updateMdns() {}
inline void neverSleep() { WiFi.setSleep(false); }
inline void keepHeader(GameServer& server, const char* name) { server.collectHeaders(&name, 1); }
inline size_t roomToSend(WiFiClient&, size_t want) { return want; }     // write() waits by itself

// Why the last try to join didn't work. The Wi-Fi task writes it, so it's one byte
static volatile uint8_t joinReason = 0;
inline void forgetJoinProblem() { joinReason = 0; }
inline String joinProblem() {
  uint8_t r = joinReason;
  joinReason = 0;
  switch (r) {
    case WIFI_REASON_NO_AP_FOUND:            return "network not found";
    case WIFI_REASON_AUTH_FAIL:
    case WIFI_REASON_AUTH_EXPIRE:
    case WIFI_REASON_4WAY_HANDSHAKE_TIMEOUT:
    case WIFI_REASON_HANDSHAKE_TIMEOUT:      return "wrong password";
    case WIFI_REASON_ASSOC_FAIL:             return "connect failed";
    default:                                 return "";
  }
}
inline void watchWifi() {
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t e) { joinReason = e.wifi_sta_disconnected.reason; }, ARDUINO_EVENT_WIFI_STA_DISCONNECTED);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) { Serial.println("Phone joined the hotspot"); }, ARDUINO_EVENT_WIFI_AP_STACONNECTED);
  WiFi.onEvent([](arduino_event_id_t, arduino_event_info_t) { Serial.println("Phone left the hotspot"); }, ARDUINO_EVENT_WIFI_AP_STADISCONNECTED);
}

#else
// ---------------------------------------------------------------------------------------------
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
typedef ESP8266WebServer GameServer;

const uint8_t OLED_PINS[][2] = {{12, 14}, {14, 12}};                    // SDA, SCL to try
const uint8_t OLED_MORE[] = {4, 5, 12, 13, 14, 2, 0};                   // then every pair of these, which are safe to try
#define SET_FLASH "Set flash to FS:2MB"

inline void startI2c(uint8_t sda, uint8_t scl) { Wire.begin(sda, scl); }
inline bool startStorage() { return LittleFS.begin(); }                 // formats itself the first time
inline int roomForCards(int most) { return most; }

ADC_MODE(ADC_VCC);                                                      // measure our own supply voltage, to spot a poor cable or charger
inline uint16_t supplyMv() { return ESP.getVcc(); }
inline uint32_t hardwareRandom() { return ESP.random(); }
inline int startCode() { return ESP.getResetInfoPtr()->reason; }
inline String startReason() { return ESP.getResetReason(); }

inline void updateMdns() { MDNS.update(); }
inline void neverSleep() { WiFi.setSleepMode(WIFI_NONE_SLEEP); }
inline void keepHeader(GameServer& server, const char* name) { server.collectHeaders(name); }
inline size_t roomToSend(WiFiClient& client, size_t want) { return min(want, (size_t)client.availableForWrite()); }

inline void forgetJoinProblem() {}
inline String joinProblem() {                                           // once for each change
  static int last = -1;
  int now = WiFi.status();
  if (now == last) return "";
  last = now;
  switch (now) {
    case WL_WRONG_PASSWORD: return "wrong password";
    case WL_NO_SSID_AVAIL:  return "network not found";
    case WL_CONNECT_FAILED: return "connect failed";
    default:                return "";
  }
}
inline void watchWifi() {
  static WiFiEventHandler joined = WiFi.onSoftAPModeStationConnected([](const WiFiEventSoftAPModeStationConnected&) { Serial.println("Phone joined the hotspot"); });
  static WiFiEventHandler left = WiFi.onSoftAPModeStationDisconnected([](const WiFiEventSoftAPModeStationDisconnected&) { Serial.println("Phone left the hotspot"); });
}
#endif
