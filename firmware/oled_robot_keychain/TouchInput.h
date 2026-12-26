#pragma once
// =====================================================================
//  TouchInput.h  -  debounced touch sensor + gesture detection
//    tapEvent()   : one short touch finished            (consumed when read)
//    holdEvent()  : finger kept down longer than a tap  (consumed when read)
//    holding()    : finger is still down after a hold started
//    doubleTap()  : exactly 2 quick taps, then a pause  (consumed when read)
//    tripleTap()  : 3 quick separate taps               (consumed when read)
// =====================================================================
#include <Arduino.h>
#include "config.h"

class TouchInput {
 public:
  void begin() {
    pinMode(PIN_TOUCH, TOUCH_ACTIVE_HIGH ? INPUT_PULLDOWN : INPUT_PULLUP);
    stable = lastRaw = readRaw();
    lastChange = millis();
  }

  void update(uint32_t now) {
    bool raw = readRaw();
    if (raw != lastRaw) { lastRaw = raw; lastChange = now; }

    if (raw != stable && (now - lastChange) >= DEBOUNCE_MS) {
      stable = raw;
      if (stable) {                                       // finger down
        pressStart = now;
        holdFired = false;
      } else if (!holdFired && (now - pressStart) <= TAP_MAX_PRESS_MS) {
        registerTap(now);                                 // short press = a tap
      }
    }

    if (stable && !holdFired && (now - pressStart) > TAP_MAX_PRESS_MS) {
      holdFired = true;                                   // long press = continuous touch
      hold_ = true;
      doublePending = false;
      tapCount = 0;
    }

    // two taps and no third one within the tap gap -> it was a double-tap
    if (doublePending && (now - taps[1]) > TAP_GAP_MS) {
      doublePending = false;
      double_ = true;
      tapCount = 0;
    }
  }

  bool touched() const { return stable; }
  bool holding() const { return stable && holdFired; }
  bool tapEvent()   { bool t = tap_;    tap_    = false; return t; }
  bool holdEvent()  { bool h = hold_;   hold_   = false; return h; }
  bool doubleTap()  { bool t = double_; double_ = false; return t; }
  bool tripleTap()  { bool t = triple_; triple_ = false; return t; }
  void clearEvents() { tap_ = hold_ = double_ = triple_ = false; doublePending = false; tapCount = 0; }

 private:
  bool stable = false, lastRaw = false, holdFired = false;
  bool tap_ = false, hold_ = false, double_ = false, triple_ = false, doublePending = false;
  uint32_t lastChange = 0, pressStart = 0;
  uint32_t taps[3] = {0, 0, 0};
  uint8_t tapCount = 0;
  uint32_t lockoutUntil = 0;
  bool lockoutActive = false;

  bool readRaw() const { return (digitalRead(PIN_TOUCH) == HIGH) == TOUCH_ACTIVE_HIGH; }

  void registerTap(uint32_t t) {
    if (lockoutActive) {
      if ((int32_t)(t - lockoutUntil) < 0) return;        // still locked out
      lockoutActive = false;
    }
    tap_ = true;
    if (tapCount > 0 && (t - taps[tapCount - 1]) > TAP_GAP_MS) tapCount = 0;
    if (tapCount == 3) { taps[0] = taps[1]; taps[1] = taps[2]; tapCount = 2; }
    taps[tapCount++] = t;
    doublePending = (tapCount == 2);                      // wait: a 3rd tap would make it a triple
    if (tapCount == 3 && (taps[2] - taps[0]) <= TRIPLE_WINDOW_MS) {
      triple_ = true;
      doublePending = false;
      tapCount = 0;
      lockoutActive = true;
      lockoutUntil = t + TRIPLE_LOCKOUT_MS;
    }
  }
};
