#pragma once
// =====================================================================
//  RtcClock.h  -  Version 2 DS3231 driver with VBAT Oscillator Fix + NVS Backup
//  Shares the I2C bus with the OLED:  SDA = GPIO4, SCL = GPIO5
//
//  FIXES RTC RESET ON POWER-OFF:
//    1. Explicitly clears EOSC (bit 7 of control reg 0x0E) on boot & write
//       so the DS3231 crystal keeps ticking on the CR2032 backup battery.
//    2. Periodically backs up valid time to ESP32-C3 NVS flash; if the
//       CR2032 coin cell is ever loose/dead, boot restores the last saved time
//       instead of resetting to 2000-01-01.
// =====================================================================
#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include <stdio.h>
#include "config.h"

struct DateTime {
  uint16_t year = 2000;
  uint8_t month = 1, day = 1, hour = 0, minute = 0, second = 0;
  uint8_t weekday = 6;            // 0 = Sunday
};

class RtcClock {
 public:
  bool begin() {
    prefs_.begin("rtcbackup", false);
    present_ = probe();
    if (!present_) return false;

    // Ensure DS3231 oscillator stays enabled on CR2032 VBAT (clear EOSC bit 7 of 0x0E)
    enableOscillatorOnBattery();

    // If DS3231 lost power (or reads default year 2000), try restoring from NVS flash backup
    DateTime dt;
    if (lostPower() || !read(dt) || dt.year < 2024) {
      DateTime saved;
      if (loadBackup(saved)) {
        write(saved, false);
        Serial.println("RTC: Restored last saved time from NVS backup.");
      }
    }
    return true;
  }

  bool present() const  { return present_; }

  // Read the current time. Returns false if the chip does not answer.
  bool read(DateTime& dt) {
    if (!present_) return false;
    uint8_t r[7];
    if (!readRegs(0x00, r, 7)) return false;
    dt.second = bcd2bin(r[0] & 0x7F);
    dt.minute = bcd2bin(r[1] & 0x7F);
    if (r[2] & 0x40) {                                   // chip is in 12-hour mode
      uint8_t h = bcd2bin(r[2] & 0x1F);
      dt.hour = (h % 12) + ((r[2] & 0x20) ? 12 : 0);
    } else {
      dt.hour = bcd2bin(r[2] & 0x3F);
    }
    dt.day   = bcd2bin(r[4] & 0x3F);
    dt.month = bcd2bin(r[5] & 0x1F);
    dt.year  = 2000 + bcd2bin(r[6]) + ((r[5] & 0x80) ? 100 : 0);
    dt.weekday = weekdayOf(dt.year, dt.month, dt.day);
    return valid(dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
  }

  // Set the time (2000-2099). Also clears OSF, enables VBAT oscillator, and saves NVS backup.
  bool write(const DateTime& dt, bool saveToNvs = true) {
    if (!present_) return false;
    if (!valid(dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second)) return false;

    enableOscillatorOnBattery();

    Wire.beginTransmission(RTC_ADDR);
    Wire.write((uint8_t)0x00);
    Wire.write(bin2bcd(dt.second));
    Wire.write(bin2bcd(dt.minute));
    Wire.write(bin2bcd(dt.hour));                         // 24-hour mode
    Wire.write((uint8_t)(weekdayOf(dt.year, dt.month, dt.day) + 1));
    Wire.write(bin2bcd(dt.day));
    Wire.write(bin2bcd(dt.month));
    Wire.write(bin2bcd((uint8_t)(dt.year - 2000)));
    if (Wire.endTransmission() != 0) return false;

    uint8_t st;
    if (readRegs(0x0F, &st, 1)) {                         // clear OSF (time was lost) flag
      Wire.beginTransmission(RTC_ADDR);
      Wire.write((uint8_t)0x0F);
      Wire.write((uint8_t)(st & ~0x80));
      Wire.endTransmission();
    }

    if (saveToNvs && dt.year >= 2024) {
      saveBackup(dt);
    }
    return true;
  }

  // Call in loop(): backs up current valid RTC time to NVS every 60 seconds
  void backupPeriodic(uint32_t now) {
    if (!present_ || (now - lastBackupMs_ < 60000UL)) return;
    lastBackupMs_ = now;
    DateTime dt;
    if (!lostPower() && read(dt) && dt.year >= 2024) {
      saveBackup(dt);
    }
  }

  // true if the chip lost power / was never set (time is not trustworthy)
  bool lostPower() {
    uint8_t st;
    return readRegs(0x0F, &st, 1) && (st & 0x80);
  }

  // Parse "YYYY-MM-DD HH:MM[:SS]" into dt
  static bool parse(const char* s, DateTime& dt) {
    int y, mo, d, h, mi, se = 0;
    int n = sscanf(s, " %d-%d-%d %d:%d:%d", &y, &mo, &d, &h, &mi, &se);
    if (n < 5) return false;
    if (!valid(y, mo, d, h, mi, se)) return false;
    dt.year = y; dt.month = mo; dt.day = d; dt.hour = h; dt.minute = mi; dt.second = se;
    dt.weekday = weekdayOf(y, mo, d);
    return true;
  }

  static void format(const DateTime& dt, char* out, size_t n) {
    snprintf(out, n, "%04u-%02u-%02u %02u:%02u:%02u", (unsigned)dt.year, (unsigned)dt.month,
             (unsigned)dt.day, (unsigned)dt.hour, (unsigned)dt.minute, (unsigned)dt.second);
  }

  static bool valid(int y, int mo, int d, int h, int mi, int se) {
    if (y < 2000 || y > 2099 || mo < 1 || mo > 12) return false;
    if (d < 1 || d > daysInMonth(y, mo)) return false;
    return h >= 0 && h < 24 && mi >= 0 && mi < 60 && se >= 0 && se < 60;
  }

  static int daysInMonth(int y, int m) {
    static const uint8_t dim[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
    return dim[m - 1];
  }

  static uint8_t weekdayOf(int y, int m, int d) {         // 0 = Sunday
    static const int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (uint8_t)((y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7);
  }

 private:
  bool present_ = false;
  Preferences prefs_;
  uint32_t lastBackupMs_ = 0;

  void enableOscillatorOnBattery() {
    uint8_t ctrl = 0;
    if (readRegs(0x0E, &ctrl, 1)) {
      uint8_t fixed = ctrl & ~0x80; // Clear EOSC bit 7 so oscillator runs on VBAT
      if (fixed != ctrl) {
        Wire.beginTransmission(RTC_ADDR);
        Wire.write((uint8_t)0x0E);
        Wire.write(fixed);
        Wire.endTransmission();
      }
    }
  }

  void saveBackup(const DateTime& dt) {
    prefs_.putUShort("y", dt.year);
    prefs_.putUChar("mo", dt.month);
    prefs_.putUChar("d", dt.day);
    prefs_.putUChar("h", dt.hour);
    prefs_.putUChar("mi", dt.minute);
    prefs_.putUChar("se", dt.second);
  }

  bool loadBackup(DateTime& dt) {
    uint16_t y = prefs_.getUShort("y", 0);
    if (y < 2024 || y > 2099) return false;
    dt.year   = y;
    dt.month  = prefs_.getUChar("mo", 1);
    dt.day    = prefs_.getUChar("d", 1);
    dt.hour   = prefs_.getUChar("h", 0);
    dt.minute = prefs_.getUChar("mi", 0);
    dt.second = prefs_.getUChar("se", 0);
    dt.weekday = weekdayOf(dt.year, dt.month, dt.day);
    return valid(dt.year, dt.month, dt.day, dt.hour, dt.minute, dt.second);
  }

  bool probe() {
    Wire.beginTransmission(RTC_ADDR);
    return Wire.endTransmission() == 0;
  }

  bool readRegs(uint8_t reg, uint8_t* buf, uint8_t n) {
    Wire.beginTransmission(RTC_ADDR);
    Wire.write(reg);
    if (Wire.endTransmission() != 0) return false;
    if (Wire.requestFrom((uint8_t)RTC_ADDR, (uint8_t)n) != n) return false;
    for (uint8_t i = 0; i < n; i++) buf[i] = Wire.read();
    return true;
  }

  static uint8_t bcd2bin(uint8_t v) { return v - 6 * (v >> 4); }
  static uint8_t bin2bcd(uint8_t v) { return v + 6 * (v / 10); }
};
