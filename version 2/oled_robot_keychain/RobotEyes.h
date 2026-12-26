#pragma once
// =====================================================================
//  RobotEyes.h  -  Version 2 robot eye animation
//    - Includes HEART_SMILE (two heart eyes + cute U-smile) as the
//      starting default reaction!
//    - 14 standard + 4 anime/emoji + HEART_SMILE = 19 total expressions
// =====================================================================
#include <Arduino.h>
#include <U8g2lib.h>
#include <math.h>
#include "config.h"

class RobotEyes {
 public:
  enum Emotion : uint8_t {
    HEART_SMILE, NEUTRAL, HAPPY, SAD, SURPRISED, SLEEPY, ANGRY,
    LOVE, EXCITED, WINK, CONFUSED, WORRIED, COOL, CRYING, SUSPICIOUS,
    ANIME_WINK, ANIME_JOY, CURIOUS, MUSIC_DJ,
    EMOTION_COUNT
  };

  static const char* name(uint8_t e) {
    static const char* const N[EMOTION_COUNT] = {
      "heart_smile", "neutral", "happy", "sad", "surprised", "sleepy", "angry",
      "love", "excited", "wink", "confused", "worried", "cool", "crying", "suspicious",
      "anime_wink", "anime_joy", "curious", "music_dj"};
    return e < EMOTION_COUNT ? N[e] : "?";
  }

  void begin(uint32_t now) {
    mouth.blinks = false;
    isBlinking = false;
    happyOverride = false;
    reactionOn = false;
    lastBlink = lastAction = lastFrame = now;
    blinkInterval = 3000;
    actionInterval = 4000;
    setEmotion(HEART_SMILE);     // Starting default reaction: Heart Eyes + Cute Smile
    leftEye.snap();
    rightEye.snap();
    mouth.snap();
  }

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
    bool isCustomEmoji = (shown == HEART_SMILE || shown == ANIME_WINK ||
                          shown == ANIME_JOY   || shown == CURIOUS || shown == MUSIC_DJ);

    if (shown != WINK && !isCustomEmoji && !isBlinking && now - lastBlink >= blinkInterval) {
      isBlinking = true;
      lastBlink = now;
      blinkInterval = random(2000, 6000);
    } else if (isBlinking && now - lastBlink >= 150) {
      isBlinking = false;
      lastBlink = now;
    }

    // Random idle eye movement / emotions (only when no reaction is locked)
    if (!happyOverride && !reactionOn && now - lastAction >= actionInterval) {
      lastAction = now;
      actionInterval = random(2000, 4500);
      if (shown != HEART_SMILE && random(100) < 40) {
        saccade();
      } else {
        setEmotion(pickIdleEmotion());
      }
    } else if (!happyOverride && reactionOn && !isCustomEmoji && now - lastAction >= actionInterval) {
      lastAction = now;
      actionInterval = random(1500, 4000);
      if (random(100) < 60) saccade();
    }

    if (now - lastFrame >= EYE_FRAME_MS) {
      lastFrame = now;

      d.clearBuffer();
      d.setDrawColor(1);

      if (shown == HEART_SMILE) {
        drawHeartSmile(d, now);
      } else if (shown == ANIME_WINK) {
        drawAnimeWink(d, now);
      } else if (shown == ANIME_JOY) {
        drawAnimeJoy(d, now);
      } else if (shown == CURIOUS) {
        drawCurious(d, now);
      } else if (shown == MUSIC_DJ) {
        drawMusicDj(d, now);
      } else {
        leftEye.update(isBlinking);
        rightEye.update(isBlinking);
        mouth.update(isBlinking);
        leftEye.draw(d);
        rightEye.draw(d);
        mouth.draw(d);
      }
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
  Emotion shown = HEART_SMILE, reaction = HEART_SMILE;
  bool isBlinking = false, happyOverride = false, reactionOn = false;
  uint32_t lastBlink = 0, blinkInterval = 3000;
  uint32_t lastAction = 0, actionInterval = 4000;
  uint32_t lastFrame = 0;

  // Helper to draw a crisp filled heart centered at (cx, cy) with half-width r
  void drawHeart(U8G2& d, int cx, int cy, int r) {
    int lobeR = r / 2;
    d.drawDisc(cx - lobeR, cy - r / 4, lobeR);
    d.drawDisc(cx + lobeR, cy - r / 4, lobeR);
    d.drawTriangle(cx - r, cy - r / 8, cx + r, cy - r / 8, cx, cy + r);
  }

  // Reference Image Reaction: Two Heart Eyes + Cute U-Smile in between
  void drawHeartSmile(U8G2& d, uint32_t now) {
    int bob = ((now / 600) % 2 == 0) ? 0 : -1;

    // Left and Right Heart Eyes
    drawHeart(d, 36, 31 + bob, 10);
    drawHeart(d, 92, 31 + bob, 10);

    // Cute small U-shaped smile centered between the hearts
    d.drawDisc(64, 33 + bob, 7);
    d.setDrawColor(0);
    d.drawDisc(64, 33 + bob, 4);
    d.drawBox(56, 25 + bob, 17, 8);
    d.setDrawColor(1);
  }

  // 1. Anime Wink with Blush Cheeks and Smirk Mouth
  void drawAnimeWink(U8G2& d, uint32_t now) {
    d.drawDisc(38, 26, 14);
    for (int t = 0; t < 3; t++) {
      d.drawLine(78, 18 + t, 94, 26 + t);
      d.drawLine(94, 26 + t, 78, 34 + t);
    }
    for (int i = 0; i < 3; i++) {
      int xLeft = 24 + i * 5;
      d.drawLine(xLeft, 47, xLeft + 4, 42);
      int xRight = 84 + i * 5;
      d.drawLine(xRight, 47, xRight + 4, 42);
    }
    d.drawLine(56, 45, 68, 45);
    d.drawLine(56, 46, 68, 46);
    d.drawLine(68, 45, 68, 39);
    d.drawLine(69, 45, 69, 39);
  }

  // 2. Anime Joy with Double Chevron Eyes, Blush & Wide Smile
  void drawAnimeJoy(U8G2& d, uint32_t now) {
    for (int t = 0; t < 3; t++) {
      d.drawLine(44, 18 + t, 28, 26 + t);
      d.drawLine(28, 26 + t, 44, 34 + t);
      d.drawLine(84, 18 + t, 100, 26 + t);
      d.drawLine(100, 26 + t, 84, 34 + t);
    }
    for (int i = 0; i < 3; i++) {
      int xLeft = 20 + i * 5;
      d.drawLine(xLeft, 47, xLeft + 4, 42);
      int xRight = 88 + i * 5;
      d.drawLine(xRight, 47, xRight + 4, 42);
    }
    d.drawDisc(64, 42, 10);
    d.setDrawColor(0);
    d.drawBox(50, 32, 28, 10);
    d.setDrawColor(1);
    d.drawLine(54, 42, 74, 42);
  }

  // 3. Curious / Wide-Eyed Anime Emoji with Eyebrows and "o" Mouth
  void drawCurious(U8G2& d, uint32_t now) {
    d.drawLine(28, 12, 42, 10);
    d.drawLine(28, 13, 42, 11);
    d.drawLine(86, 10, 100, 12);
    d.drawLine(86, 11, 100, 13);
    d.drawCircle(38, 30, 14);
    d.drawCircle(38, 30, 13);
    d.drawDisc(43, 25, 6);
    d.drawCircle(88, 30, 14);
    d.drawCircle(88, 30, 13);
    d.drawDisc(93, 25, 6);
    d.drawCircle(64, 47, 5);
    d.drawCircle(64, 47, 4);
  }

  // 4. Music / DJ Robot with Animated Soundwave Equalizers
  void drawMusicDj(U8G2& d, uint32_t now) {
    d.drawCircle(44, 30, 14);
    d.drawCircle(44, 30, 13);
    d.drawDisc(44, 30, 5);
    d.drawCircle(84, 30, 14);
    d.drawCircle(84, 30, 13);
    d.drawDisc(84, 30, 5);
    d.drawBox(54, 44, 20, 3);

    int pulse = ((now / 150) % 3);
    int h1 = 8  + pulse * 3;
    int h2 = 18 - pulse * 2;
    int h3 = 12 + pulse * 4;
    d.drawBox(10, 30 - h1 / 2, 3, h1);
    d.drawBox(16, 30 - h2 / 2, 3, h2);
    d.drawBox(22, 30 - h3 / 2, 3, h3);
    d.drawBox(103, 30 - h3 / 2, 3, h3);
    d.drawBox(109, 30 - h2 / 2, 3, h2);
    d.drawBox(115, 30 - h1 / 2, 3, h1);
  }

  void backToIdle(uint32_t now) {
    setEmotion(HEART_SMILE);
    lastAction = now;
    actionInterval = random(2000, 4500);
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
    if (emo == WINK) isBlinking = false;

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
      case HEART_SMILE:
      case ANIME_WINK:
      case ANIME_JOY:
      case CURIOUS:
      case MUSIC_DJ:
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
