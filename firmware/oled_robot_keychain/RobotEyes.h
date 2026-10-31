#pragma once
// =====================================================================
//  RobotEyes.h  -  robot eye animation (all 14 expressions from your
//  oled_eyes_animation.ino reference), wrapped in a class.
//
//    begin(now)             reset to a neutral face, clear any reaction
//    setHappy(on, now)      touch-and-hold override (cute face)
//    setReaction(e, now)    keep one expression on screen (double-tap)
//    clearReaction(now)     back to the normal random eyes
//    run(now, display)      call every loop: blink, look around, animate, draw
// =====================================================================
#include <Arduino.h>
#include <U8g2lib.h>
#include <math.h>
#include "config.h"

class RobotEyes {
 public:
  // same order as the reference sketch
  enum Emotion : uint8_t {
    NEUTRAL, HAPPY, SAD, SURPRISED, SLEEPY, ANGRY,
    LOVE, EXCITED, WINK, CONFUSED, WORRIED, COOL, CRYING, SUSPICIOUS,
    EMOTION_COUNT
  };

  static const char* name(uint8_t e) {
    static const char* const N[EMOTION_COUNT] = {
      "neutral", "happy", "sad", "surprised", "sleepy", "angry",
      "love", "excited", "wink", "confused", "worried", "cool", "crying", "suspicious"};
    return e < EMOTION_COUNT ? N[e] : "?";
  }

  void begin(uint32_t now) {
    mouth.blinks = false;
    isBlinking = false;
    happyOverride = false;
    reactionOn = false;
    lastBlink = lastAction = lastFrame = now;
    blinkInterval = 3000;
    actionInterval = 2000;
    setEmotion(NEUTRAL);
    leftEye.snap();
    rightEye.snap();
    mouth.snap();
  }

  // Touch-and-hold -> HAPPY. When released, go back to the reaction (if any) or normal eyes.
  void setHappy(bool on, uint32_t now) {
    if (on == happyOverride) return;
    happyOverride = on;
    if (on)              setEmotion(HAPPY);
    else if (reactionOn) setEmotion(reaction);
    else                 backToIdle(now);
  }

  // Keep one expression on screen until clearReaction()
  void setReaction(Emotion e, uint32_t now) {
    reaction = e;
    reactionOn = true;
    lastAction = now;
    actionInterval = random(1500, 4000);
    if (!happyOverride) setEmotion(e);
  }

  void clearReaction(uint32_t now) {
    if (!reactionOn) return;
    reactionOn = false;
    if (!happyOverride) backToIdle(now);
  }

  bool reactionActive() const { return reactionOn; }

  // Call every loop.
  void run(uint32_t now, U8G2& d) {
    // 1. automatic blinking (not while winking: one eye is already closed)
    if (shown != WINK && !isBlinking && now - lastBlink >= blinkInterval) {
      isBlinking = true;
      lastBlink = now;
      blinkInterval = random(2000, 6000);
    } else if (isBlinking && now - lastBlink >= 150) {
      isBlinking = false;
      lastBlink = now;
    }

    // 2. random eye movement / emotions (emotions frozen while a reaction or touch is active)
    if (!happyOverride && now - lastAction >= actionInterval) {
      lastAction = now;
      actionInterval = random(1500, 4000);
      if (reactionOn) {
        if (random(100) < 60) saccade();            // keep the expression, just look around
      } else if (random(100) < 40) {
        saccade();
      } else {
        setEmotion(pickIdleEmotion());
      }
    }

    // 3. update + draw
    if (now - lastFrame >= EYE_FRAME_MS) {
      lastFrame = now;
      leftEye.update(isBlinking);
      rightEye.update(isBlinking);
      mouth.update(isBlinking);
      d.clearBuffer();
      leftEye.draw(d);
      rightEye.draw(d);
      mouth.draw(d);
      d.sendBuffer();
    }
  }

 private:
  struct Shape {
    float x = 0, y = 0, w = 0, h = 0;      // current
    float tx = 0, ty = 0, tw = 0, th = 0;  // target
    float ox = 0, oy = 0;                  // look-around offset
    bool blinks = true;

    void snap() { x = tx + ox; y = ty + oy; w = tw; h = th; }

    void update(bool blinking) {
      float eh = (blinks && blinking) ? 2.0f : th;
      x += (tx + ox - x) * EYE_EASING;
      y += (ty + oy - y) * EYE_EASING;
      w += (tw - w) * EYE_EASING;
      h += (eh - h) * EYE_EASING;
    }

    void draw(U8G2& d) const {
      int ww = (int)roundf(w);  if (ww < 2) ww = 2;
      int hh = (int)roundf(h);  if (hh < 2) hh = 2;
      int left = (int)roundf(x - w / 2.0f);
      int top  = (int)roundf(y - h / 2.0f);
      left = clampi(left, 0, SCREEN_W - ww);
      top  = clampi(top, 0, SCREEN_H - hh);
      int minSide = ww < hh ? ww : hh;
      int r = (int)(minSide * EYE_ROUNDNESS);
      int rmax = minSide / 2 - 1;  if (rmax < 0) rmax = 0;
      if (r > rmax) r = rmax;
      d.drawRBox(left, top, ww, hh, r);
    }

    static int clampi(int v, int lo, int hi) { return v < lo ? lo : (v > hi ? hi : v); }
  };

  Shape leftEye, rightEye, mouth;
  Emotion shown = NEUTRAL, reaction = NEUTRAL;
  bool isBlinking = false, happyOverride = false, reactionOn = false;
  uint32_t lastBlink = 0, blinkInterval = 3000;
  uint32_t lastAction = 0, actionInterval = 2000;
  uint32_t lastFrame = 0;

  void backToIdle(uint32_t now) {
    setEmotion(NEUTRAL);
    lastAction = now;
    actionInterval = random(1500, 4000);
  }

  Emotion pickIdleEmotion() {
    Emotion e;
    long n = IDLE_USE_NEW_REACTIONS ? (long)EMOTION_COUNT : (long)LOVE;
    do { e = (Emotion)random(0, n); } while (!IDLE_ALLOW_HAPPY && e == HAPPY);
    return e;
  }

  void saccade() {
    float offsetX = random(-12, 13);
    float offsetY = random(-8, 9);
    leftEye.ox = rightEye.ox = offsetX;
    leftEye.oy = rightEye.oy = offsetY;
    mouth.ox = offsetX * 0.5f;
    mouth.oy = 0;
  }

  void setEmotion(Emotion emo) {
    shown = emo;
    if (emo == WINK) isBlinking = false;       // reference sketch: no auto-blink while winking

    float cy = EYE_CY;
    float lx = (SCREEN_W / 2.0f) - 24;
    float rx = (SCREEN_W / 2.0f) + 24;
    float mx = SCREEN_W / 2.0f;
    float my = MOUTH_CY;

    leftEye.ox = leftEye.oy = 0;
    rightEye.ox = rightEye.oy = 0;
    mouth.ox = mouth.oy = 0;

    switch (emo) {
      case NEUTRAL:
        setEyeTargets(lx, cy, 24, 40, rx, cy, 24, 40);
        setMouthTargets(mx, my, 16, 4);
        break;
      case HAPPY:
        setEyeTargets(lx, cy - 6, 28, 20, rx, cy - 6, 28, 20);
        setMouthTargets(mx, my, 30, 9);
        break;
      case SAD:
        setEyeTargets(lx + 4, cy + 8, 20, 24, rx - 4, cy + 8, 20, 24);
        setMouthTargets(mx, my + 1, 12, 4);
        break;
      case SURPRISED:
        setEyeTargets(lx, cy - 6, 20, 44, rx, cy - 6, 20, 44);
        setMouthTargets(mx, my + 1, 10, 11);
        break;
      case SLEEPY:
        setEyeTargets(lx, cy + 12, 24, 8, rx, cy + 12, 24, 8);
        setMouthTargets(mx, my + 1, 8, 3);
        break;
      case ANGRY:
        setEyeTargets(lx + 8, cy + 4, 22, 22, rx - 8, cy + 4, 22, 22);
        setMouthTargets(mx, my, 22, 3);
        break;
      case LOVE:
        setEyeTargets(lx, cy - 4, 22, 22, rx, cy - 4, 22, 22);
        setMouthTargets(mx, my, 28, 9);
        break;
      case EXCITED:
        setEyeTargets(lx, cy - 5, 28, 38, rx, cy - 5, 28, 38);
        setMouthTargets(mx, my, 24, 14);
        break;
      case WINK:
        setEyeTargets(lx, cy, 24, 36, rx, cy + 5, 24, 3);
        setMouthTargets(mx, my, 28, 7);
        break;
      case CONFUSED:
        setEyeTargets(lx, cy, 24, 30, rx, cy + 4, 18, 18);
        setMouthTargets(mx + 3, my, 12, 4);
        break;
      case WORRIED:
        setEyeTargets(lx, cy + 5, 18, 22, rx, cy + 5, 18, 22);
        setMouthTargets(mx, my - 2, 12, 7);
        break;
      case COOL:
        setEyeTargets(lx, cy, 28, 22, rx, cy, 28, 22);
        setMouthTargets(mx, my, 24, 4);
        break;
      case CRYING:
        setEyeTargets(lx, cy + 5, 20, 22, rx, cy + 5, 20, 22);
        setMouthTargets(mx, my - 2, 18, 8);
        break;
      case SUSPICIOUS:
        setEyeTargets(lx, cy + 5, 26, 12, rx, cy + 1, 24, 20);
        setMouthTargets(mx, my, 16, 3);
        break;
      default:
        break;
    }
  }

  void setEyeTargets(float lx, float ly, float lw, float lh,
                     float rx, float ry, float rw, float rh) {
    leftEye.tx = lx;  leftEye.ty = ly;  leftEye.tw = lw;  leftEye.th = lh;
    rightEye.tx = rx; rightEye.ty = ry; rightEye.tw = rw; rightEye.th = rh;
  }

  void setMouthTargets(float x, float y, float w, float h) {
    mouth.tx = x; mouth.ty = y; mouth.tw = w; mouth.th = h;
  }
};
