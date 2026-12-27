// =====================================================================
//  ESP32-C3 Robo Keychain
//
//  TOUCH SENSOR
//    1 tap            -> shows the time (DS3231) for 5 s
//    2 taps           -> next reaction (love, wink, cool, ...). Stays until you
//                        double-tap again; after 30 s without a touch -> default eyes
//    hold (>0.4 s)    -> cute happy face
//    3 taps           -> upload mode: own Wi-Fi + web page
//
//  WEB PAGE (http://192.168.4.1 after joining the keychain Wi-Fi)
//    upload video/image, type text for the OLED, set the clock, change the Wi-Fi password
//    Video -> plays, then back to eyes.   Image / text -> stay until 3 taps.
//    The Wi-Fi stays on for 5 minutes after you leave upload mode, then switches off.
//
//  SERIAL MONITOR (115200, line ending = Newline)
//    TIME | SET YYYY-MM-DD HH:MM:SS | WIFI | PASS <new password> | RESETPASS | HELP
//
//  FORGOT THE WI-FI PASSWORD?  Hold the touch sensor while powering on for 3 s,
//  or type WIFI in the Serial Monitor.
//
//  Libraries (Library Manager): U8g2, WebSockets (Markus Sattler)
//  Board: "ESP32C3 Dev Module", USB CDC On Boot = Enabled
//  Files (all in this folder): config.h  RobotEyes.h  TouchInput.h  RtcClock.h
//                              TextLayout.h  webpage.h  StreamServer.h
// =====================================================================
#include <Wire.h>
#include <U8g2lib.h>
#include <string.h>
#include <strings.h>
#include "config.h"
#include "RobotEyes.h"
#include "TouchInput.h"
#include "RtcClock.h"
#include "TextLayout.h"
#include "webpage.h"          // the web page; StreamServer.h sends it to the phone
#include "StreamServer.h"

#if defined(OLED_SH1106)
U8G2_SH1106_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
#else
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
#endif

RobotEyes    eyes;
TouchInput   touch;
RtcClock     rtc;
StreamServer net;

enum class Mode : uint8_t { EYES, TIME, WAIT_UPLOAD, VIDEO, IMAGE, TEXT };
static Mode     mode = Mode::EYES;
static bool     happyActive = false;
static uint32_t happyUntil = 0;
static uint32_t timeUntil = 0, lastTimeDraw = 0;
static uint32_t waitStart = 0;
static bool     wifiOffPending = false;
static uint32_t wifiOffAt = 0;
static bool     restartPending = false;
static uint32_t restartAt = 0;

// double-tap reactions (order = what you see on each double-tap)
static const RobotEyes::Emotion REACTIONS[] = {
  RobotEyes::HAPPY,        RobotEyes::LOVE,       RobotEyes::EXCITED,  RobotEyes::WINK,
  RobotEyes::COOL,         RobotEyes::SURPRISED,  RobotEyes::CONFUSED, RobotEyes::SUSPICIOUS,
  RobotEyes::WORRIED,      RobotEyes::SAD,        RobotEyes::CRYING,   RobotEyes::ANGRY,
  RobotEyes::SLEEPY,       RobotEyes::ANIME_WINK, RobotEyes::ANIME_JOY, RobotEyes::CURIOUS,
  RobotEyes::MUSIC_DJ};
static const uint8_t REACTION_COUNT = sizeof(REACTIONS) / sizeof(REACTIONS[0]);
static bool     reactActive = false;
static uint8_t  reactIndex = 0;
static uint32_t reactUntil = 0;

// text typed on the web page
static char    textBuf[160];
static uint8_t textSize = 1;

static bool reached(uint32_t now, uint32_t t) { return (int32_t)(now - t) >= 0; }

// ---------------- screens ----------------
static void drawCentered(const char* s, int y) {
  u8g2.drawStr((SCREEN_W - u8g2.getStrWidth(s)) / 2, y, s);
}

static void drawUploadScreen() {
  char line[32], pw[24];
  const char* p = net.password();
  if (strlen(p) > 19) snprintf(pw, sizeof(pw), "%.17s..", p);
  else snprintf(pw, sizeof(pw), "%s", p);
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  u8g2.setFont(u8g2_font_7x13B_tf);
  u8g2.drawStr(4, 12, "Upload your video");
  u8g2.drawStr(4, 26, "or image");
  u8g2.setFont(u8g2_font_5x8_tf);
  snprintf(line, sizeof(line), "WiFi: %s", AP_SSID);
  u8g2.drawStr(0, 40, line);
  snprintf(line, sizeof(line), "Pass: %s", pw);
  u8g2.drawStr(0, 50, line);
  snprintf(line, sizeof(line), "Open http://%s", net.ip().toString().c_str());
  u8g2.drawStr(0, 60, line);
  u8g2.sendBuffer();
}

static void drawTimeScreen() {
  static const char* DAYS[7]    = {"Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat"};
  static const char* MONTHS[12] = {"Jan", "Feb", "Mar", "Apr", "May", "Jun",
                                   "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"};
  DateTime dt;
  bool ok = rtc.present() && rtc.read(dt);
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);

  if (!ok) {
    u8g2.setFont(u8g2_font_7x13B_tf);
    drawCentered("RTC not found", 22);
    u8g2.setFont(u8g2_font_6x10_tf);
    drawCentered("Check DS3231 wiring", 38);
    drawCentered("SDA=GPIO4 SCL=GPIO5", 52);
    u8g2.sendBuffer();
    return;
  }

  int h = dt.hour;
  const char* ampm = "";
  if (!net.isTime24H()) { ampm = (h >= 12) ? "PM" : "AM"; h = h % 12; if (h == 0) h = 12; }
  char hh[4], mm[4], ss[4], date[24];
  snprintf(hh, sizeof(hh), "%02d", h);
  snprintf(mm, sizeof(mm), "%02d", dt.minute);
  snprintf(ss, sizeof(ss), "%02d", dt.second);

  // big HH:MM with a blinking colon, small seconds on the right
  u8g2.setFont(u8g2_font_logisoso32_tf);
  int w2 = u8g2.getStrWidth("00");
  int wc = u8g2.getStrWidth(":");
  const int secW = 12;
  int total = 2 * w2 + wc + 3 + secW;
  int x0 = (SCREEN_W - total) / 2;
  if (x0 < 0) x0 = 0;
  const int base = 42;
  u8g2.drawStr(x0, base, hh);
  if ((millis() / 500) % 2 == 0) u8g2.drawStr(x0 + w2, base, ":");
  u8g2.drawStr(x0 + w2 + wc, base, mm);

  u8g2.setFont(u8g2_font_6x10_tf);
  int sx = x0 + 2 * w2 + wc + 3;
  u8g2.drawStr(sx, base, ss);
  if (*ampm) u8g2.drawStr(sx, base - 14, ampm);

  if (rtc.lostPower()) {
    drawCentered("Time not set!", 61);
  } else {
    snprintf(date, sizeof(date), "%s %02d %s %04d", DAYS[dt.weekday % 7], dt.day,
             MONTHS[(dt.month - 1) % 12], dt.year);
    drawCentered(date, 61);
  }
  u8g2.sendBuffer();
}

// ---------------- typed text (word wrap) ----------------
// layoutText() / TextLayout live in TextLayout.h (a type defined inside the .ino
// would be missed by Arduino's automatic function prototypes).
static void drawTextScreen() {
  static const uint8_t COLS[4]  = {0, 21, 18, 12};
  static const uint8_t ROWS[4]  = {0, 6, 4, 3};
  static const uint8_t PITCH[4] = {0, 10, 14, 21};
  uint8_t sz = (textSize >= 1 && textSize <= 3) ? textSize : 1;
  u8g2.clearBuffer();
  u8g2.setDrawColor(1);
  if (sz == 1) u8g2.setFont(u8g2_font_6x10_tf);
  else if (sz == 2) u8g2.setFont(u8g2_font_7x13_tf);
  else u8g2.setFont(u8g2_font_10x20_tf);

  TextLayout L;
  layoutText(textBuf, COLS[sz], ROWS[sz], L);
  int n = L.count < ROWS[sz] ? L.count : ROWS[sz];
  int asc = u8g2.getAscent(), desc = u8g2.getDescent();   // desc is negative
  int blockH = (n - 1) * PITCH[sz] + (asc - desc);
  int top = (SCREEN_H - blockH) / 2;
  if (top < 0) top = 0;
  for (int i = 0; i < n; i++) {
    int w = u8g2.getStrWidth(L.line[i]);
    u8g2.drawStr((SCREEN_W - w) / 2, top + asc + i * PITCH[sz], L.line[i]);
  }
  u8g2.sendBuffer();
}

// ---------------- mode changes ----------------
static void showTime(uint32_t now) {
  if (!rtc.present()) rtc.begin();          // maybe it was plugged in later
  happyActive = false;
  mode = Mode::TIME;
  timeUntil = now + TIME_SHOW_MS;
  lastTimeDraw = now - 1000;                // force an immediate redraw
}

static void nextReaction(uint32_t now) {
  reactIndex = reactActive ? (uint8_t)((reactIndex + 1) % REACTION_COUNT) : 0;
  reactActive = true;
  reactUntil = now + REACT_TIMEOUT_MS;
  happyActive = false;                      // a reaction replaces the hold-happy face
  if (mode == Mode::TIME) mode = Mode::EYES;
  eyes.setReaction(REACTIONS[reactIndex], now);
  Serial.printf("Reaction %u/%u: %s\n", reactIndex + 1, REACTION_COUNT, RobotEyes::name(REACTIONS[reactIndex]));
}

static void enterWaitUpload(uint32_t now) {
  Serial.println("Mode 3: waiting for upload");
  net.start();                     // does nothing if Wi-Fi is already on
  wifiOffPending = false;          // cancel the 5-minute shutdown
  waitStart = now;
  happyActive = false;
  reactActive = false;
  touch.clearEvents();
  mode = Mode::WAIT_UPLOAD;
  drawUploadScreen();
}

static void exitToEyes(uint32_t now, bool keepWifi, bool notifyPage) {
  Serial.println("Back to eyes");
  mode = Mode::EYES;
  happyActive = false;
  reactActive = false;
  touch.clearEvents();
  eyes.begin(now);
  if (notifyPage) net.broadcast("X");
  if (net.running()) {
    if (keepWifi) { wifiOffPending = true; wifiOffAt = now + WIFI_OFF_DELAY_MS; }
    else          { wifiOffPending = false; net.stop(); }
  }
}

// ---------------- clock helpers (web page + serial) ----------------
static void printTimeSerial() {
  DateTime dt;
  char buf[24];
  if (!rtc.present()) rtc.begin();
  if (!rtc.present() || !rtc.read(dt)) { Serial.println("RTC not found. Check DS3231 wiring (SDA=GPIO4, SCL=GPIO5)."); return; }
  RtcClock::format(dt, buf, sizeof(buf));
  Serial.printf("RTC time: %s%s\n", buf, rtc.lostPower() ? "  (NOT SET - use: SET YYYY-MM-DD HH:MM:SS)" : "");
}

static bool setTimeFromText(const char* text, const char* source) {   // true if accepted
  DateTime dt;
  if (!rtc.present()) rtc.begin();
  if (!rtc.present()) { Serial.println("Cannot set time: RTC not found."); return false; }
  if (!RtcClock::parse(text, dt) || !rtc.write(dt)) {
    Serial.println("Invalid time. Use: SET YYYY-MM-DD HH:MM:SS  (years 2000-2099)");
    return false;
  }
  char buf[24];
  RtcClock::format(dt, buf, sizeof(buf));
  Serial.printf("Time set from %s: %s\n", source, buf);
  return true;
}

static void sendTimeTo(uint8_t num) {
  DateTime dt;
  char out[48], buf[24];
  net.sendText(num, net.isTime24H() ? "H:24" : "H:12");
  if (!rtc.present() || !rtc.read(dt)) { net.sendText(num, "T:NORTC"); return; }
  RtcClock::format(dt, buf, sizeof(buf));
  snprintf(out, sizeof(out), "T:%s %s", rtc.lostPower() ? "UNSET" : "OK", buf);
  net.sendText(num, out);
}

// ---------------- Wi-Fi password helpers ----------------
static void applyNewPassword() {          // Wi-Fi restarts so the new password takes effect
  restartPending = true;
  restartAt = millis() + 1500;            // give the page time to receive the "OK" first
}

// ---------------- serial commands ----------------
static void handleSerialLine(char* line) {
  while (*line == ' ') line++;
  if (!*line) return;
  if (!strcasecmp(line, "TIME") || !strcasecmp(line, "GET")) printTimeSerial();
  else if (!strncasecmp(line, "SET ", 4)) { if (setTimeFromText(line + 4, "serial")) printTimeSerial(); }
  else if (!strcasecmp(line, "WIFI")) Serial.printf("Wi-Fi name: %s   password: %s\n", AP_SSID, net.password());
  else if (!strncasecmp(line, "PASS ", 5)) {
    if (net.changePassword(line + 5)) { Serial.println("Wi-Fi password changed."); if (net.running()) applyNewPassword(); }
    else Serial.printf("Password must be %d-%d normal characters.\n", PASS_MIN_LEN, PASS_MAX_LEN);
  }
  else if (!strcasecmp(line, "RESETPASS")) {
    net.resetPassword();
    Serial.printf("Wi-Fi password reset to default: %s\n", AP_PASS);
    if (net.running()) applyNewPassword();
  }
  else if (!strcasecmp(line, "HELP") || !strcmp(line, "?"))
    Serial.println("Commands:  TIME | SET YYYY-MM-DD HH:MM[:SS] | WIFI | PASS <new password> | RESETPASS | HELP");
  else Serial.println("Unknown command. Type HELP");
}

static void pollSerial() {
  static char buf[80];
  static uint8_t len = 0;
  while (Serial.available()) {
    char c = (char)Serial.read();
    if (c == '\n' || c == '\r') {
      if (len) { buf[len] = 0; len = 0; handleSerialLine(buf); }
    } else if (len < sizeof(buf) - 1) {
      buf[len++] = c;
    }
  }
}

// ---------------- callbacks from the Wi-Fi page ----------------
static void onFrame(const uint8_t* data) {
  if (mode != Mode::VIDEO && mode != Mode::IMAGE) return;
  memcpy(u8g2.getBufferPtr(), data, FRAME_BYTES);   // same page layout the page produces
  u8g2.sendBuffer();
}

static void showTypedText(const char* sizeAndText) {   // "<1|2|3><text>"
  textSize = (uint8_t)(sizeAndText[0] - '0');
  size_t n = 0;
  for (const char* s = sizeAndText + 1; *s && n < sizeof(textBuf) - 1; s++) {
    uint8_t c = (uint8_t)*s;
    textBuf[n++] = (c == '\n') ? '\n' : (c < 32 ? ' ' : (c > 126 ? '?' : (char)c));
  }
  textBuf[n] = 0;
  wifiOffPending = false;
  happyActive = false;
  reactActive = false;
  mode = Mode::TEXT;
  drawTextScreen();
}

// ---------------- live draw pad handlers (OLED_DrawPad protocol) ----------------
static void drawPadDot(int x, int y, int size) {
  int r = size / 2;
  if (r <= 0) u8g2.drawPixel(x, y);
  else u8g2.drawDisc(x, y, r);
}

static void drawPadThickLine(int x0, int y0, int x1, int y1, int size) {
  x0 = constrain(x0, 0, SCREEN_W - 1);
  x1 = constrain(x1, 0, SCREEN_W - 1);
  y0 = constrain(y0, 0, SCREEN_H - 1);
  y1 = constrain(y1, 0, SCREEN_H - 1);

  if (size <= 1) {
    u8g2.drawLine(x0, y0, x1, y1);
    return;
  }
  int r = size / 2;
  int dx = abs(x1 - x0), sx = (x0 < x1) ? 1 : -1;
  int dy = -abs(y1 - y0), sy = (y0 < y1) ? 1 : -1;
  int err = dx + dy, e2;
  while (true) {
    u8g2.drawDisc(x0, y0, r);
    if (x0 == x1 && y0 == y1) break;
    e2 = 2 * err;
    if (e2 >= dy) { err += dy; x0 += sx; }
    if (e2 <= dx) { err += dx; y0 += sy; }
  }
}

static void handleDrawCommand(char* cmd) {
  if (!cmd || !*cmd) return;
  if (strncmp(cmd, "CLR", 3) == 0) {
    u8g2.clearBuffer();
    u8g2.sendBuffer();
    mode = Mode::IMAGE;
    wifiOffPending = false;
  } else if (cmd[0] == 'P' && cmd[1] == ',') {
    char* a = strtok(cmd + 2, ",");
    char* b = strtok(NULL, ",");
    char* c = strtok(NULL, ",");
    if (a && b && c) {
      drawPadDot(atoi(a), atoi(b), atoi(c));
      u8g2.sendBuffer();
      mode = Mode::IMAGE;
      wifiOffPending = false;
    }
  } else if (cmd[0] == 'L' && cmd[1] == ',') {
    char* a = strtok(cmd + 2, ",");
    char* b = strtok(NULL, ",");
    char* c = strtok(NULL, ",");
    char* d = strtok(NULL, ",");
    char* e = strtok(NULL, ",");
    if (a && b && c && d && e) {
      drawPadThickLine(atoi(a), atoi(b), atoi(c), atoi(d), atoi(e));
      u8g2.sendBuffer();
      mode = Mode::IMAGE;
      wifiOffPending = false;
    }
  }
}

static void handleDrawBatch(const char* payload) {
  static char buf[512];
  strncpy(buf, payload, sizeof(buf) - 1);
  buf[sizeof(buf) - 1] = '\0';
  char* saveptr;
  char* token = strtok_r(buf, ";", &saveptr);
  while (token) {
    handleDrawCommand(token);
    token = strtok_r(NULL, ";", &saveptr);
  }
}

static void onText(uint8_t num, const char* t) {
  switch (t[0]) {
    case 'V': if (t[1] == 0) { wifiOffPending = false; mode = Mode::VIDEO; } break;
    case 'I': if (t[1] == 0) { wifiOffPending = false; mode = Mode::IMAGE; } break;
    case 'E': if (t[1] == 0 && mode == Mode::VIDEO) exitToEyes(millis(), true, false); break;
    case 'G': sendTimeTo(num); break;                                   // page asks for the time
    case 'D':                                                           // Live Draw Pad command(s) (D:CLR or D:L,...)
      handleDrawBatch(t + 1);
      break;
    case 'C':                                                           // CLR direct command from DrawPad
      if (strncmp(t, "CLR", 3) == 0) handleDrawCommand((char*)t);
      break;
    case 'L':                                                           // L,x0,y0,x1,y1,s line command
      if (t[1] == ',') handleDrawBatch(t);
      break;
    case 'P':                                                           // P,x,y,s point command
      if (t[1] == ',') handleDrawBatch(t);
      break;
    case 'H':                                                           // toggle 12-hour (H:12) vs 24-hour (H:24) format
      if (t[1] == ':' && t[2] == '1' && t[3] == '2') {
        net.setTime24H(false);
        net.broadcast("H:12");
        Serial.println("OLED clock format: 12-Hour (AM/PM)");
      } else if (t[1] == ':' && t[2] == '2' && t[3] == '4') {
        net.setTime24H(true);
        net.broadcast("H:24");
        Serial.println("OLED clock format: 24-Hour");
      }
      break;
    case 'T':                                                           // page sets the time
      if (setTimeFromText(t + 1, "web page")) sendTimeTo(num);
      else net.sendText(num, rtc.present() ? "T:FAIL" : "T:NORTC");
      break;
    case 'M':                                                           // page sends text for the OLED
      if (t[1] == 0 || t[2] == 0) { if (mode == Mode::TEXT) exitToEyes(millis(), true, false); }   // empty -> eyes
      else showTypedText(t + 1);
      break;
    case 'W': {                                                         // page/app changes the Wi-Fi password (requires old + new password)
      const char* payload = t + 1;
      if (*payload == ':') payload++;
      const char* sep = strchr(payload, '|');
      if (!sep) {
        net.sendText(num, "W:WRONG_OLD");
        Serial.println("Wi-Fi password change rejected: old password required (format: <old>|<new>).");
        break;
      }
      char oldPass[PASS_MAX_LEN + 1] = {0};
      char newPass[PASS_MAX_LEN + 1] = {0};
      size_t oldLen = sep - payload;
      if (oldLen > PASS_MAX_LEN) oldLen = PASS_MAX_LEN;
      strncpy(oldPass, payload, oldLen);
      oldPass[oldLen] = '\0';
      strncpy(newPass, sep + 1, PASS_MAX_LEN);
      newPass[PASS_MAX_LEN] = '\0';

      StreamServer::PassResult res = net.changePasswordWithVerification(oldPass, newPass);
      if (res == StreamServer::PassResult::OK) {
        net.sendText(num, "W:OK");
        Serial.println("Wi-Fi password verified & updated from client.");
        applyNewPassword();
      } else if (res == StreamServer::PassResult::WRONG_OLD) {
        net.sendText(num, "W:WRONG_OLD");
        Serial.println("Wi-Fi password change failed: incorrect old password.");
      } else if (res == StreamServer::PassResult::INVALID_NEW) {
        net.sendText(num, "W:BAD_NEW");
        Serial.println("Wi-Fi password change failed: invalid new password (8-63 chars).");
      } else {
        net.sendText(num, "W:FLASH_ERROR");
        Serial.println("Wi-Fi password change failed: flash memory write error.");
      }
      break;
    }
    default: break;
  }
}

static void onStreamerGone() {
  if (mode == Mode::VIDEO) exitToEyes(millis(), true, false);   // phone left mid-video
}

// ---------------- boot-time password rescue ----------------
static void checkPasswordReset() {
  delay(200);
  uint32_t t0 = millis();
  touch.update(t0);
  if (!touch.touched()) return;
  u8g2.clearBuffer();
  u8g2.setFont(u8g2_font_6x10_tf);
  drawCentered("Keep holding to reset", 26);
  drawCentered("the Wi-Fi password...", 40);
  u8g2.sendBuffer();
  while (touch.touched()) {
    uint32_t now = millis();
    touch.update(now);
    if (now - t0 >= PASS_RESET_HOLD_MS) {
      net.resetPassword();
      u8g2.clearBuffer();
      drawCentered("Wi-Fi password", 22);
      drawCentered("reset to default:", 36);
      drawCentered(AP_PASS, 52);
      u8g2.sendBuffer();
      Serial.printf("Wi-Fi password reset to default: %s\n", AP_PASS);
      delay(2500);
      while (touch.touched()) { touch.update(millis()); delay(10); }
      return;
    }
    delay(10);
  }
}

// ---------------- Arduino ----------------
void setup() {
  Serial.begin(115200);
  randomSeed((uint32_t)(ESP.getEfuseMac() ^ micros()));

  Wire.begin(PIN_SDA, PIN_SCL);     // C3 pins; must be before u8g2.begin()
  u8g2.setBusClock(400000);
  u8g2.begin();
  u8g2.clearDisplay();              // wipe any random power-on pixels

  touch.begin();
  rtc.begin();
  net.init(onFrame, onText, onStreamerGone);
  checkPasswordReset();
  touch.clearEvents();
  eyes.begin(millis());

  Serial.println("Robo Keychain ready");
  Serial.println("  tap = time | 2 taps = reactions | hold = happy | 3 taps = upload mode");
  Serial.println("  Serial: TIME | SET ... | WIFI | PASS <new> | RESETPASS | HELP");
  printTimeSerial();
}

void loop() {
  uint32_t now = millis();
  touch.update(now);
  net.loop();
  pollSerial();

  // new Wi-Fi password -> restart the access point
  if (restartPending && reached(now, restartAt)) {
    restartPending = false;
    if (mode == Mode::VIDEO) exitToEyes(now, true, false);
    net.restart();
    if (mode == Mode::WAIT_UPLOAD) drawUploadScreen();
  }

  bool triple = touch.tripleTap();
  bool dbl    = touch.doubleTap();
  bool tap    = touch.tapEvent();
  bool hold   = touch.holdEvent();

  switch (mode) {
    case Mode::EYES:
    case Mode::TIME:
      if (triple) { enterWaitUpload(now); break; }

      // touch and hold -> cute face
      if (hold || touch.holding()) {
        happyActive = true;
        happyUntil = now + HAPPY_HOLD_MS;
        if (mode == Mode::TIME) { mode = Mode::EYES; if (!reactActive) eyes.begin(now); }
      } else if (happyActive && reached(now, happyUntil)) {
        happyActive = false;
      }

      if (tap) showTime(now);                    // single tap -> time
      if (dbl) nextReaction(now);                // two taps  -> next reaction

      // reaction mode: any touch keeps it alive, 30 s without a touch -> default eyes
      if (reactActive) {
        if (tap || hold || dbl || touch.holding()) reactUntil = now + REACT_TIMEOUT_MS;
        else if (reached(now, reactUntil)) {
          reactActive = false;
          eyes.clearReaction(now);
          Serial.println("Reaction timeout -> default eyes");
        }
      }

      if (mode == Mode::EYES) {
        eyes.setHappy(happyActive, now);
        eyes.run(now, u8g2);
      } else {                                   // Mode::TIME
        if (reached(now, timeUntil)) {
          mode = Mode::EYES;
          if (!reactActive) eyes.begin(now);     // else keep the current reaction
        } else if (now - lastTimeDraw >= 250) {
          lastTimeDraw = now;
          drawTimeScreen();
        }
      }

      // Wi-Fi 5-minute shutdown after mode 3
      if (wifiOffPending && reached(now, wifiOffAt)) {
        wifiOffPending = false;
        net.stop();
      }
      break;

    case Mode::WAIT_UPLOAD:
      if (triple) exitToEyes(now, true, true);                                            // cancelled
      else if (now - waitStart >= WAIT_UPLOAD_TIMEOUT_MS) exitToEyes(now, false, false);  // nobody came
      break;

    case Mode::VIDEO:   // plays until the page says it ended (or 3 taps to stop)
    case Mode::IMAGE:   // stays until 3 taps
    case Mode::TEXT:    // typed text stays until 3 taps (or the page text box is cleared)
      if (triple) exitToEyes(now, true, true);
      break;
  }
  delay(2);
}
