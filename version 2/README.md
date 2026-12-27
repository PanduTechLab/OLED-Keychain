# 🤖 Robo Keychain — Version 2

Version 2 upgrades the ESP32-C3 Robo Keychain firmware with redesigned touch gestures, a new default Heart-Eyes reaction, persistent flash storage for your last uploaded media, and a hardware/software fix for the DS3231 RTC reset issue.

---

## ✨ What's New in Version 2

### 1. Updated Touch Controls
| Gesture | Action |
|---|---|
| **Single Tap** | Cycles through all **18 OLED eye animations/reactions** on each tap. |
| **Double Tap** | Shows the **DS3231 RTC time for 5 seconds**, then automatically returns to the default reaction. |
| **Triple Tap** | Enters **Upload Mode** (starts Wi-Fi hotspot `Robo-Keychain` + web dashboard), or exits back to default eyes when viewing media/text. |
| **Long Press (> 0.4 s)** | Displays the **lastly uploaded** photo, Draw Pad sketch, typed letters (text), or video stored in flash memory. |

---

### 2. New Starting Default Reaction (`HEART_SMILE`)
- Added **`HEART_SMILE`** (two filled heart eyes `♥` with a cute U-shaped smile `◡` and subtle breathing motion) in `RobotEyes.h`.
- Set as the **default starting reaction** on power-on and whenever returning from Clock or Upload mode.

---

### 3. Persistent Media Recall (`MediaStorage.h`)
Uses ESP32-C3 **LittleFS** and **NVS (`Preferences`)** so your last upload survives power-offs and can be recalled anytime with a **Long Press**:
- **Photos & Draw Pad Sketches:** Saved to `/last_img.bin` (1024-byte 128×64 OLED buffer; Draw Pad auto-saves 0.8 s after your last stroke).
- **Typed Letters (Text):** Font size and text saved in NVS (`tsize`, `tbuf`).
- **Videos:** Streamed frames recorded to `/last_vid.bin` (up to 300 frames / ~25 s at 12 FPS) and replayed on Long Press.

---

### 4. Fixed DS3231 RTC Reset After Power-Off (`RtcClock.h`)
- **Hardware VBAT Oscillator Fix:** Clears `EOSC` (bit 7 of DS3231 control register `0x0E`) on boot and on every time write so the crystal oscillator continues ticking on the CR2032 coin cell when main power is off.
- **NVS Flash Time Backup:** Periodically backs up valid time to ESP32-C3 NVS flash every 60 seconds (`backupPeriodic()`). If the CR2032 battery is ever loose or drained, the keychain restores the last saved time on boot instead of resetting to year 2000.

---

## 📁 Folder Contents (`version 2/oled_robot_keychain/`)

| File | Purpose |
|---|---|
| `oled_robot_keychain.ino` | Main program & Version 2 touch gesture state machine |
| `RobotEyes.h` | `HEART_SMILE` default reaction + 19 total expressions |
| `RtcClock.h` | DS3231 `EOSC` battery fix + NVS flash time backup |
| `MediaStorage.h` | LittleFS + NVS storage for last photo, draw, text, or video |
| `TouchInput.h` | Debounced tap, double-tap, triple-tap, and long-press detector |
| `config.h` | Pins, Wi-Fi, timing, and storage settings |
| `StreamServer.h` | Wi-Fi AP, DNS captive portal, WebSocket server & flow control |
| `TextLayout.h` | Word-wrapping helper for typed OLED text |
| `webpage.h` | Responsive web dashboard (Media, Draw Pad, Text, Clock, Wi-Fi) |

---

## 🛠️ How to Upload Version 2

1. Open `version 2/oled_robot_keychain/oled_robot_keychain.ino` in **Arduino IDE** (2.x).
2. Install required libraries via *Library Manager*:
   - **U8g2** (by olikraus)
   - **WebSockets** (by Markus Sattler, v2.4+)
3. Under **Tools**:
   - **Board:** `ESP32C3 Dev Module`
   - **USB CDC On Boot:** `Enabled`
   - **Partition Scheme:** Keep the default scheme (includes LittleFS/SPIFFS).
4. Click **Upload**.
