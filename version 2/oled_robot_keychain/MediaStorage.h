#pragma once
// =====================================================================
//  MediaStorage.h  -  Persistent LittleFS + NVS storage for Version 2
//  Stores the lastly uploaded Photo, Draw Pad artwork, Letters (Text),
//  or Video so a Long Press on the touch sensor replays it anytime!
// =====================================================================
#include <Arduino.h>
#include <FS.h>
#include <LittleFS.h>
#include <Preferences.h>
#include "config.h"

enum class SavedMediaType : uint8_t {
  NONE  = 0,
  IMAGE = 1,   // Photo or Draw Pad (1024-byte 128x64 OLED buffer)
  VIDEO = 2,   // Streamed video frames (/last_vid.bin)
  TEXT  = 3    // Typed letters + font size
};

class MediaStorage {
 public:
  bool begin() {
    prefs_.begin("media", false);
    fsReady_ = LittleFS.begin(true);
    if (!fsReady_) {
      Serial.println("MediaStorage: LittleFS mount failed!");
      return false;
    }
    savedType_ = (SavedMediaType)prefs_.getUChar("type", (uint8_t)SavedMediaType::NONE);
    vidFrameCount_ = prefs_.getUShort("vframes", 0);
    return true;
  }

  SavedMediaType savedType() const { return savedType_; }
  uint16_t videoFrameCount() const { return vidFrameCount_; }

  // ---- Save & Load Photo / Draw Pad (1024 bytes) ----
  bool saveImage(const uint8_t* frame1024) {
    if (!fsReady_) return false;
    File f = LittleFS.open("/last_img.bin", FILE_WRITE);
    if (!f) return false;
    size_t written = f.write(frame1024, FRAME_BYTES);
    f.close();
    if (written == FRAME_BYTES) {
      savedType_ = SavedMediaType::IMAGE;
      prefs_.putUChar("type", (uint8_t)SavedMediaType::IMAGE);
      return true;
    }
    return false;
  }

  bool loadImage(uint8_t* frame1024) {
    if (!fsReady_ || savedType_ != SavedMediaType::IMAGE) return false;
    File f = LittleFS.open("/last_img.bin", FILE_READ);
    if (!f) return false;
    size_t n = f.read(frame1024, FRAME_BYTES);
    f.close();
    return n == FRAME_BYTES;
  }

  // ---- Save & Load Letters / Text ----
  bool saveText(uint8_t fontSize, const char* text) {
    prefs_.putUChar("tsize", fontSize);
    prefs_.putString("tbuf", text);
    savedType_ = SavedMediaType::TEXT;
    prefs_.putUChar("type", (uint8_t)SavedMediaType::TEXT);
    return true;
  }

  bool loadText(uint8_t& fontSize, char* textOut, size_t maxLen) {
    if (savedType_ != SavedMediaType::TEXT) return false;
    fontSize = prefs_.getUChar("tsize", 1);
    String s = prefs_.getString("tbuf", "");
    if (s.length() == 0) return false;
    strncpy(textOut, s.c_str(), maxLen - 1);
    textOut[maxLen - 1] = '\0';
    return true;
  }

  // ---- Record & Play Video ----
  void beginVideoRecording() {
    if (!fsReady_) return;
    if (vidWriteFile_) vidWriteFile_.close();
    vidWriteFile_ = LittleFS.open("/last_vid.bin", FILE_WRITE);
    recFrames_ = 0;
    recording_ = (bool)vidWriteFile_;
  }

  void appendVideoFrame(const uint8_t* frame1024) {
    if (!recording_ || !vidWriteFile_) return;
    if (recFrames_ >= MAX_SAVED_VIDEO_FRAMES) return;
    if (vidWriteFile_.write(frame1024, FRAME_BYTES) == FRAME_BYTES) {
      recFrames_++;
    }
  }

  void endVideoRecording() {
    if (!recording_) return;
    recording_ = false;
    if (vidWriteFile_) vidWriteFile_.close();
    if (recFrames_ > 0) {
      vidFrameCount_ = recFrames_;
      savedType_ = SavedMediaType::VIDEO;
      prefs_.putUShort("vframes", vidFrameCount_);
      prefs_.putUChar("type", (uint8_t)SavedMediaType::VIDEO);
      Serial.printf("MediaStorage: Saved %u video frames to flash.\n", vidFrameCount_);
    }
  }

  bool openVideoForPlayback() {
    if (!fsReady_ || savedType_ != SavedMediaType::VIDEO || vidFrameCount_ == 0) return false;
    if (vidReadFile_) vidReadFile_.close();
    vidReadFile_ = LittleFS.open("/last_vid.bin", FILE_READ);
    playFrameIdx_ = 0;
    return (bool)vidReadFile_;
  }

  bool readNextVideoFrame(uint8_t* frame1024) {
    if (!vidReadFile_ || playFrameIdx_ >= vidFrameCount_) return false;
    size_t n = vidReadFile_.read(frame1024, FRAME_BYTES);
    if (n != FRAME_BYTES) return false;
    playFrameIdx_++;
    return true;
  }

  void closeVideoPlayback() {
    if (vidReadFile_) vidReadFile_.close();
    playFrameIdx_ = 0;
  }

 private:
  Preferences prefs_;
  bool fsReady_ = false;
  SavedMediaType savedType_ = SavedMediaType::NONE;
  uint16_t vidFrameCount_ = 0;

  bool recording_ = false;
  uint16_t recFrames_ = 0;
  File vidWriteFile_;
  File vidReadFile_;
  uint16_t playFrameIdx_ = 0;
};
