#pragma once
// =====================================================================
//  StreamServer.h  -  own Wi-Fi access point + web page + WebSocket
//
//  WHY PHONES USED TO DROP THE WI-FI EVERY FEW SECONDS
//  A phone checks every new Wi-Fi for internet (Android: generate_204,
//  iPhone: hotspot-detect.html, Windows: connecttest.txt). The keychain has
//  no internet, so the phone decided "bad Wi-Fi" and switched back to mobile
//  data / disconnected. Laptops don't do that. Fix used here:
//    1. DNS catch-all: every web name resolves to the keychain (192.168.4.1)
//    2. the keychain answers those check requests with the "internet OK"
//       reply, so the phone keeps the Wi-Fi and uses it for the browser.
//
//  Libraries: "WebSockets" by Markus Sattler (Links2004) v2.4+. DNSServer and
//  Preferences come with the ESP32 core.
// =====================================================================
#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <WebSocketsServer.h>
#include <DNSServer.h>
#include <Preferences.h>
#include "config.h"
#include "webpage.h"          // the HTML page (PAGE) that is sent to the phone

class StreamServer {
 public:
  using FrameCb = void (*)(const uint8_t* data);                 // a 1024-byte frame arrived
  using TextCb  = void (*)(uint8_t num, const char* text);       // text message from the page
  using VoidCb  = void (*)();                                    // the uploading phone disappeared

  // Call once in setup(). Does NOT turn Wi-Fi on.
  void init(FrameCb f, TextCb t, VoidCb gone) {
    onFrame_ = f; onText_ = t; onGone_ = gone;
    prefs.begin("keychain", false);
    loadSettings();
    WiFi.onEvent(wifiEventLog);

    // the real page
    web.on("/", HTTP_GET, [this]() {
      web.sendHeader("Cache-Control", "no-store");
      web.send_P(200, "text/html", PAGE);
    });

    // "is there internet?" checks made by phones and laptops -> answer "yes"
    web.on("/generate_204", [this]() { reply204(); });                 // Android, Chrome
    web.on("/gen_204",      [this]() { reply204(); });
    web.on("/hotspot-detect.html", [this]() { replyApple(); });        // iPhone, Mac
    web.on("/canonical.html",      [this]() { replyApple(); });
    web.on("/library/test/success.html", [this]() { replyApple(); });
    web.on("/connecttest.txt", [this]() { web.send(200, "text/plain", "Microsoft Connect Test"); });  // Windows
    web.on("/ncsi.txt",        [this]() { web.send(200, "text/plain", "Microsoft NCSI"); });
    web.on("/success.txt",     [this]() { web.send(200, "text/plain", "success\n"); });               // Firefox
    web.on("/favicon.ico",     [this]() { web.send(204, "image/x-icon", ""); });
    web.onNotFound([this]() {
      String u = web.uri();
      if (u.endsWith("generate_204") || u.endsWith("gen_204")) {
        reply204();
      } else if (u.endsWith("hotspot-detect.html") || u.endsWith("success.html")) {
        replyApple();
      } else {
        // Captive portal fallback: redirect to dashboard root
        web.sendHeader("Location", String("http://") + WiFi.softAPIP().toString() + "/", true);
        web.send(302, "text/plain", "");
      }
    });

    ws.onEvent([this](uint8_t num, WStype_t type, uint8_t* p, size_t len) { handleWs(num, type, p, len); });
  }

  void start() {
    if (up) return;
    WiFi.mode(WIFI_AP);
    IPAddress apIP(192, 168, 4, 1);
    IPAddress netMsk(255, 255, 255, 0);
    WiFi.softAPConfig(apIP, apIP, netMsk);
    WiFi.softAP(AP_SSID, pass_, AP_CHANNEL, 0, AP_MAX_CONN);
    WiFi.setSleep(false);                                   // no radio power-saving: steadier link
    WiFi.setTxPower(WIFI_LOW_TX_POWER ? WIFI_POWER_8_5dBm : WIFI_POWER_17dBm); // 17dBm prevents brownouts on ESP32-C3 SuperMini LDO
    dns.setErrorReplyCode(DNSReplyCode::NoError);
    dns.start(53, "*", WiFi.softAPIP());                    // every name -> the keychain
    web.begin();
    ws.begin();
    ws.enableHeartbeat(15000, 4000, 2);                     // reliable client detection
    streamer = -1;
    up = true;
    Serial.printf("Wi-Fi ON: %s  password: %s  ->  http://%s\n", AP_SSID, pass_, WiFi.softAPIP().toString().c_str());
  }

  void stop() {
    if (!up) return;
    up = false;
    streamer = -1;
    dns.stop();
    ws.close();
    web.stop();
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    Serial.println("Wi-Fi OFF");
  }

  void restart() {                                          // e.g. after a password change
    if (!up) return;
    stop();
    delay(300);
    start();
  }

  void loop() {
    if (!up) return;
    dns.processNextRequest();
    web.handleClient();
    ws.loop();
  }

  bool running() const { return up; }
  IPAddress ip() const { return WiFi.softAPIP(); }
  void broadcast(const char* s) { if (up) ws.broadcastTXT(s); }
  bool sendText(uint8_t num, const char* s) { return up && ws.sendTXT(num, s); }

  // ---- Wi-Fi password (kept in flash, survives power-off) ----
  const char* password() const { return pass_; }

  // ---- 12-Hour vs 24-Hour Clock Mode ----
  bool isTime24H() const { return time24h_; }
  void setTime24H(bool is24) {
    time24h_ = is24;
    prefs.putBool("time24h", is24);
  }

  enum class PassResult : uint8_t {
    OK = 0,
    WRONG_OLD = 1,
    INVALID_NEW = 2,
    FLASH_ERROR = 3
  };

  static bool passwordValid(const char* p) {
    size_t n = strlen(p);
    if (n < (size_t)PASS_MIN_LEN || n > (size_t)PASS_MAX_LEN) return false;
    for (size_t i = 0; i < n; i++) if ((uint8_t)p[i] < 32 || (uint8_t)p[i] > 126) return false;
    return true;
  }

  bool verifyPassword(const char* oldPass) const {
    return (strcmp(pass_, oldPass) == 0);
  }

  PassResult changePasswordWithVerification(const char* oldPass, const char* newPass) {
    if (!verifyPassword(oldPass)) return PassResult::WRONG_OLD;
    if (!passwordValid(newPass)) return PassResult::INVALID_NEW;
    if (prefs.putString("appass", newPass) == 0) return PassResult::FLASH_ERROR;
    snprintf(pass_, sizeof(pass_), "%s", newPass);
    return PassResult::OK;
  }

  bool changePassword(const char* p) {
    if (!passwordValid(p)) return false;
    if (prefs.putString("appass", p) == 0) return false;
    snprintf(pass_, sizeof(pass_), "%s", p);
    return true;
  }

  void resetPassword() {
    prefs.remove("appass");
    snprintf(pass_, sizeof(pass_), "%s", AP_PASS);
  }

 private:
  WebServer web{80};
  WebSocketsServer ws{81};
  DNSServer dns;
  Preferences prefs;
  FrameCb onFrame_ = nullptr;
  TextCb  onText_  = nullptr;
  VoidCb  onGone_  = nullptr;
  bool up = false;
  int16_t streamer = -1;       // which client is currently uploading
  char pass_[PASS_MAX_LEN + 1] = {0};
  bool time24h_ = true;

  void loadSettings() {
    loadPassword();
    time24h_ = prefs.getBool("time24h", TIME_24H);
  }

  void loadPassword() {
    String p = prefs.getString("appass", "");
    snprintf(pass_, sizeof(pass_), "%s", passwordValid(p.c_str()) ? p.c_str() : AP_PASS);
  }

  void reply204() {
    web.sendHeader("Cache-Control", "no-cache");
    web.send(204, "text/plain", "");
  }

  void replyApple() {
    web.send(200, "text/html", "<HTML><HEAD><TITLE>Success</TITLE></HEAD><BODY>Success</BODY></HTML>");
  }

  // prints who joins / leaves, so a drop can be diagnosed in the Serial Monitor
  static void wifiEventLog(arduino_event_id_t event, arduino_event_info_t info) {
    if (event == ARDUINO_EVENT_WIFI_AP_STACONNECTED) {
      const uint8_t* m = info.wifi_ap_staconnected.mac;
      Serial.printf("Wi-Fi: device joined  %02X:%02X:%02X:%02X:%02X:%02X\n", m[0], m[1], m[2], m[3], m[4], m[5]);
    } else if (event == ARDUINO_EVENT_WIFI_AP_STADISCONNECTED) {
      const uint8_t* m = info.wifi_ap_stadisconnected.mac;
      Serial.printf("Wi-Fi: device LEFT    %02X:%02X:%02X:%02X:%02X:%02X\n", m[0], m[1], m[2], m[3], m[4], m[5]);
    }
  }

  void handleWs(uint8_t num, WStype_t type, uint8_t* p, size_t len) {
    switch (type) {
      case WStype_TEXT:
        if (len >= 1) {
          char buf[192];
          size_t n = len < sizeof(buf) - 1 ? len : sizeof(buf) - 1;
          memcpy(buf, p, n);
          buf[n] = 0;
          if (n == 1 && (buf[0] == 'V' || buf[0] == 'I')) streamer = num;
          if (onText_) onText_(num, buf);
        }
        break;
      case WStype_BIN:
        if (len == FRAME_BYTES && onFrame_) {
          onFrame_(p);
          ws.sendTXT(num, "R");                             // Flow control: ACK frame received & displayed
        }
        break;
      case WStype_DISCONNECTED:
        if (up && streamer == (int16_t)num) {
          streamer = -1;
          if (onGone_) onGone_();
        }
        break;
      default:
        break;
    }
  }
};
