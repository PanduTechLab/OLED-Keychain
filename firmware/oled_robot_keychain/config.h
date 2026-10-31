#pragma once
// =====================================================================
//  config.h  -  all settings for the ESP32-C3 Robo Keychain in one place
// =====================================================================
#include <Arduino.h>

// ---------- OLED type (enable ONE) ----------
//  0.96" module (blue / yellow-blue / white, 4 pins)  -> OLED_SSD1306   <- your photo
//  1.3"  module (bigger screen)                       -> OLED_SH1106
//  Wrong choice = a strip of noise on one edge and the picture shifted by 2 pixels.
#define OLED_SSD1306
// #define OLED_SH1106

// ---------- Pins (ESP32-C3) ----------
constexpr int  PIN_SDA   = 4;      // I2C SDA  (OLED + DS3231 share these two wires)
constexpr int  PIN_SCL   = 5;      // I2C SCL
constexpr int  PIN_TOUCH = 3;      // touch module OUT pin
constexpr bool TOUCH_ACTIVE_HIGH = true;   // TTP223 default: HIGH while touched

// ---------- DS3231 real-time clock ----------
constexpr uint8_t  RTC_ADDR     = 0x68;
constexpr bool     TIME_24H     = true;    // false = 12-hour clock with AM/PM
constexpr uint32_t TIME_SHOW_MS = 5000;    // how long a single tap shows the time

// ---------- Wi-Fi (the keychain makes its OWN network) ----------
constexpr char AP_SSID[] = "Robo-Keychain";
constexpr char AP_PASS[] = "12345678";      // DEFAULT password (change it on the web page)
constexpr int  AP_CHANNEL  = 1;
constexpr int  AP_MAX_CONN = 8;             // Allow up to 8 client slots to prevent mobile DHCP starvation
constexpr bool WIFI_LOW_TX_POWER = false;   // set true if Wi-Fi is weak on your C3 board
constexpr int  PASS_MIN_LEN = 8;            // WPA2 rule
constexpr int  PASS_MAX_LEN = 63;           // WPA2 rule
constexpr uint32_t PASS_RESET_HOLD_MS = 3000;  // hold the touch sensor while powering on to reset the password

// ---------- Touch gestures ----------
constexpr uint32_t DEBOUNCE_MS        = 30;
constexpr uint32_t TAP_MAX_PRESS_MS   = 400;   // shorter = a TAP, longer = a HOLD
constexpr uint32_t TAP_GAP_MS         = 700;   // max time between two taps (also the double-tap wait)
constexpr uint32_t TRIPLE_WINDOW_MS   = 1500;  // 3 taps must finish within this
constexpr uint32_t TRIPLE_LOCKOUT_MS  = 800;   // ignore taps right after a triple-tap

// ---------- Behaviour ----------
constexpr uint32_t HAPPY_HOLD_MS          = 2500;            // happy face stays this long after you let go
constexpr uint32_t REACT_TIMEOUT_MS       = 30000;           // double-tap reaction stays 30 s without a touch
constexpr uint32_t WIFI_OFF_DELAY_MS      = 5UL * 60UL * 1000UL;  // Wi-Fi stays on 5 min after mode 3
constexpr uint32_t WAIT_UPLOAD_TIMEOUT_MS = 5UL * 60UL * 1000UL;  // nobody uploaded -> give up
constexpr bool     IDLE_ALLOW_HAPPY       = false;           // keep HAPPY reserved for touch
constexpr bool     IDLE_USE_NEW_REACTIONS = true;            // default eyes also use love/wink/cool/... randomly

// ---------- Display / frame ----------
constexpr int    SCREEN_W    = 128;
constexpr int    SCREEN_H    = 64;
constexpr size_t FRAME_BYTES = 1024;           // 128*64/8

// ---------- Eye animation look (same values as your reference sketch) ----------
constexpr float    EYE_EASING    = 0.25f;
constexpr float    EYE_ROUNDNESS = 0.45f;
constexpr uint32_t EYE_FRAME_MS  = 33;         // ~30 fps
constexpr float    EYE_CY        = 26;
constexpr float    MOUTH_CY      = 55;
