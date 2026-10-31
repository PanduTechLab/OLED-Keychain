<h1 align="center">🤖 Robo Keychain</h1>

<p align="center">
  A pocket-size ESP32-C3 gadget with <b>animated robot eyes</b>, a <b>real-time clock</b>,
  a <b>touch sensor</b>, and its own <b>Wi-Fi page</b> where you can send videos, pictures and text to the OLED screen from your phone.
</p>

<p align="center">
  <a href="https://www.youtube.com/@YOUR_CHANNEL"><img alt="YouTube" src="https://img.shields.io/badge/YouTube-Watch%20%26%20Subscribe-red?logo=youtube&logoColor=white"></a>
  <a href="https://www.instagram.com/YOUR_USERNAME/"><img alt="Instagram" src="https://img.shields.io/badge/Instagram-Follow-E4405F?logo=instagram&logoColor=white"></a>
  <img alt="License: MIT" src="https://img.shields.io/badge/License-MIT-green.svg">
  <img alt="ESP32-C3" src="https://img.shields.io/badge/Board-ESP32--C3-blue">
  <img alt="Arduino" src="https://img.shields.io/badge/Made%20with-Arduino-00979D?logo=arduino&logoColor=white">
</p>

---

## 🎬 Demo

📺 **Watch the full build and demo on YouTube:** [YOUR_VIDEO_TITLE](https://www.youtube.com/watch?v=YOUR_VIDEO_ID)

> Replace this link (and add a photo or GIF of the keychain here) after you upload your video.

## ✨ Features

- **Robot eyes (default mode)** – 14 expressions (happy, sad, angry, love, wink, cool, sleepy, …) that blink, look around and change by themselves.
- **Touch sensor control** – one touch sensor does everything (see [Touch gestures](#-touch-gestures)).
- **Real-time clock** – DS3231 keeps the time even when the keychain is off. Tap once to see it.
- **Own Wi-Fi hotspot + web page & mobile app** – no home Wi-Fi or laptop needed. Your phone does all the processing.
  - Upload a **video**, **image**, or **animated GIF** and watch it on the OLED
  - **Replay, rotate, zoom and crop** the picture
  - Six picture-conversion methods (dithering, text mode, …)
  - **Type text** and see it on the OLED as you type
  - **Set the clock** from your phone (one-tap sync)
  - **Change the Wi-Fi password** with verified old password check
- **Cross-Platform Mobile App (Flutter)** – full mobile application that offloads heavy compute and dithering from the ESP32.
- **Automated Cloud Build (GitHub Actions)** – builds the Android APK automatically in the cloud with zero local installation.
- **Rock-solid Wi-Fi with flow control** – token-based ACK streaming eliminates disconnections even during large video playback.
- **Serial commands** to set the time and manage the Wi-Fi password.
- **Auto power saving** – the Wi-Fi switches itself off 5 minutes after you finish.

## 🧰 Hardware

| Part | Notes |
|---|---|
| ESP32-C3 board | SuperMini or any ESP32-C3 dev board |
| 0.96" OLED, 128×64, I2C | SSD1306 driver (a 1.3" SH1106 screen also works, see [Configuration](#-configuration)) |
| DS3231 RTC module | with CR2032 battery |
| TTP223 touch module | capacitive, 3 pins |
| Jumper wires / breadboard | |
| USB-C cable | for power and programming |
| *(optional)* LiPo battery + charger | to make it a real keychain |

## 🔌 Wiring

| Part | Part pin | ESP32-C3 pin |
|---|---|---|
| OLED | VCC | 3V3 |
| OLED | GND | GND |
| OLED | SDA | GPIO4 |
| OLED | SCL | GPIO5 |
| DS3231 | VCC | 3V3 |
| DS3231 | GND | GND |
| DS3231 | SDA | GPIO4 *(same wire as the OLED SDA)* |
| DS3231 | SCL | GPIO5 *(same wire as the OLED SCL)* |
| TTP223 | VCC | 3V3 |
| TTP223 | GND | GND |
| TTP223 | OUT (I/O) | GPIO3 |

> ⚠️ Power everything from **3V3**, not 5 V. The OLED (address `0x3C`) and the DS3231 (address `0x68`) share the same two I2C wires without conflict.
> Your DS3231 may be the "for Raspberry Pi" type with extra pins – read the labels printed on the board and connect only 3V3, SDA, SCL and GND.

<p align="center">
  <img src="docs/circuit_diagram.svg" alt="Circuit diagram of the Robo Keychain" width="100%">
</p>

## 🧩 Block diagram

<p align="center">
  <img src="docs/block_diagram.svg" alt="Block diagram of the Robo Keychain" width="100%">
</p>

## 🔄 How it works (workflow)

<p align="center">
  <img src="docs/workflow.svg" alt="Workflow chart of the Robo Keychain" width="100%">
</p>

### 👆 Touch gestures

| Gesture | What happens |
|---|---|
| **1 tap** | Shows the time for 5 seconds, then back to the eyes. Tap again to keep it on screen. |
| **2 taps** (double tap) | Switches to the **next reaction**. Each double tap shows the next one. It stays until you double tap again, and after **30 seconds without a touch** the keychain returns to the default eyes. |
| **Touch and hold** (longer than 0.4 s) | Cute **happy face** while you touch, back to normal 2.5 s after you let go. |
| **3 taps** | **Upload mode**: the keychain starts its own Wi-Fi and shows the name and password on the OLED. |

The 13 reactions, in order: happy → love → excited → wink → cool → surprised → confused → suspicious → worried → sad → crying → angry → sleepy → (starts again).

In upload, video, image or text mode, **3 taps** always take you back to the default eyes.

## 🛠️ Software setup

1. Install the **Arduino IDE** (2.x) and add ESP32 support: *Boards Manager → "esp32" by Espressif* (version 3.x; built and checked with **3.3.10**).
2. Install these libraries from *Library Manager*:
   - **U8g2** (by olikraus)
   - **WebSockets** (by Markus Sattler, version 2.4 or newer)
3. Download this repository and open `firmware/oled_robot_keychain/oled_robot_keychain.ino`.
   Keep all files in that folder together – the folder name must match the `.ino` name.
4. *Tools* menu: Board **ESP32C3 Dev Module**, **USB CDC On Boot: Enabled**, keep the default Partition Scheme.
5. Open `config.h` and check the OLED type (see [Configuration](#-configuration)).
6. Click **Upload**.
7. Open the Serial Monitor at **115200** baud to see messages.

> The sketch uses about 85 % of the default program space.

## 📱 Using the web page

1. **Tap the touch sensor 3 times.** The OLED shows *Upload your video or image* with the Wi-Fi name and password.
2. On your phone, join the Wi-Fi **`Robo-Keychain`** (default password **`12345678`**).
3. Open **http://192.168.4.1** in your phone's browser.
4. Use the page:

| Section | What it does |
|---|---|
| **Upload video or image** | Choose a file from your gallery. A video plays on the OLED and then the eyes return. An image stays until you tap 3 times. |
| **Replay / Rotate / Stop** | Play the last file again, turn it 90°, or stop a video. |
| **Picture style** | Choose the conversion method, Invert, Sharpen, Brightness and FPS. |
| **Crop and fit** | Fill / Fit / Stretch, plus Zoom (up to 4×) and Move left/right/up/down. |
| **Clock** | Set the DS3231 from your phone time, or type a date and time. |
| **Type text for the OLED** | 3 sizes: Small 21×6, Medium 18×4, Large 12×3 characters. A live preview shows how it will look. |
| **Wi-Fi password** | Enter the current (old) password and the new password. The keychain verifies the old password before saving to flash. |

> 💡 Your phone converts the picture to 128×64 black-and-white and streams it. Keep the page open and the screen on while a video plays. The file is **not** stored on the ESP32.

### Picture-conversion methods

| Method | Best for |
|---|---|
| **Auto** (recommended) | Picks a method for you: Ordered dots for video, Adaptive for text-like pictures, Floyd-Steinberg for other images |
| Ordered dots | Video (no shimmering between frames) |
| Floyd-Steinberg | Photos (most detail) |
| Atkinson | Icons, logos, crisp photos |
| Adaptive | Text and screenshots |
| Threshold | Plain black and white |

## ⌨️ Serial commands

Open the Serial Monitor at 115200 baud and set the line ending to **Newline**.

| Command | What it does |
|---|---|
| `TIME` | Prints the clock time |
| `SET 2026-10-29 14:05:00` | Sets the clock |
| `WIFI` | Shows the Wi-Fi name and password |
| `PASS my-new-password` | Changes the Wi-Fi password |
| `RESETPASS` | Restores the default password |
| `HELP` | Lists the commands |

**Forgot the Wi-Fi password?** Hold the touch sensor while powering on for 3 seconds (restores `12345678`), or type `WIFI` in the Serial Monitor.

## 🔧 Configuration

Everything is in `config.h`:

| Setting | Meaning |
|---|---|
| `OLED_SSD1306` / `OLED_SH1106` | Pick the driver of your screen (0.96" = SSD1306, 1.3" = SH1106) |
| `PIN_SDA`, `PIN_SCL`, `PIN_TOUCH` | Pins (default GPIO4, GPIO5, GPIO3) |
| `TIME_24H` | `false` for a 12-hour clock with AM/PM |
| `AP_SSID`, `AP_PASS` | Wi-Fi name and default password |
| `REACT_TIMEOUT_MS` | How long a double-tap reaction stays (default 30 s) |
| `WIFI_OFF_DELAY_MS` | Wi-Fi off delay after upload mode (default 5 min) |
| `IDLE_USE_NEW_REACTIONS` | Let the default eyes also use love, wink, cool, … at random |
| `WIFI_LOW_TX_POWER` | Set to `true` if the Wi-Fi is weak on your board |

## 🩺 Troubleshooting

| Problem | Fix |
|---|---|
| Noise on one edge of the OLED, picture shifted | Wrong display driver. Switch between `OLED_SSD1306` and `OLED_SH1106` in `config.h`. |
| OLED stays black | Check wiring and power; some screens use address `0x3D`. |
| "RTC not found" | Check the DS3231 wires (SDA = GPIO4, SCL = GPIO5, 3V3, GND). |
| "Time not set!" | Set the time from the web page or with `SET` in the Serial Monitor. |
| Phone drops the Wi-Fi | See below. |
| Page says "Disconnected - retrying" | Join `Robo-Keychain` again. The Wi-Fi switches off 5 minutes after upload mode; tap 3 times to turn it on. |

**Phone disconnects from the keychain Wi-Fi?**
Phones test every new Wi-Fi for internet and may leave one that has none. The firmware answers those checks, but some phones still drop it. Try these:
- Turn off *Switch to mobile data automatically* / *Smart network switch* / *Adaptive Wi-Fi*.
- Forget the network, join again and choose **Keep connection** when asked.
- Set *Private DNS* to Off or Automatic.
- Use a good USB power source – Wi-Fi makes short heavy current bursts.
- Keep the phone close to the keychain.
- The Serial Monitor prints *device joined / device LEFT* lines that show exactly when a drop happens.

## 📁 Project structure

```text
robo-keychain/
├── .github/
│   └── workflows/
│       └── build-apk.yml              GitHub Actions automatic cloud build for Android APK
├── .gitignore                         Git ignore rules for Arduino, Flutter & Android
├── README.md
├── LICENSE                            MIT License (PanduTechLab)
├── docs/                              Diagrams & Detailed Word Project Report
│   ├── circuit_diagram.png / .svg
│   ├── block_diagram.png / .svg
│   ├── workflow.png / .svg
│   └── Robo_Keychain_Project_Report.docx  Complete Technical Engineering Report
├── firmware/
│   └── oled_robot_keychain/           open this folder in the Arduino IDE
│       ├── oled_robot_keychain.ino    main program and mode logic
│       ├── config.h                   all settings
│       ├── RobotEyes.h                14 robot-eye expressions
│       ├── TouchInput.h               tap / double / hold / triple detection
│       ├── RtcClock.h                 DS3231 driver
│       ├── TextLayout.h               word-wrap for the typed text
│       ├── StreamServer.h             Wi-Fi hotspot, DNS, web server, flow control, saved password
│       └── webpage.h                  modernized responsive multi-card web dashboard
├── mobile_app/                        Cross-platform Flutter application
│   ├── pubspec.yaml                   Flutter dependencies
│   ├── lib/
│   │   ├── main.dart                  app entry point & dark theme
│   │   ├── services/
│   │   │   ├── keychain_service.dart  WebSocket client & flow control
│   │   │   └── image_processor.dart   pure Dart dithering & 128x64 buffer packing
│   │   └── screens/
│   │       ├── dashboard_screen.dart  live preview & quick actions
│   │       ├── media_screen.dart      photo, video & GIF studio
│   │       ├── text_screen.dart       live text broadcaster
│   │       ├── clock_screen.dart      DS3231 sync
│   │       └── wifi_screen.dart       two-factor verified password manager
│   └── android/                       Android native build configuration
└── webpage_interface/                 Standalone HTML preview & test screenshots
    └── index.html                     Local browser preview of the dashboard
```

## ⚠️ Known limitations

- Some phones may disconnect from the keychain Wi-Fi from time to time (see [Troubleshooting](#-troubleshooting)).
- Video is streamed live from the phone, so the page must stay open until the video ends. Audio is not played.
- Typed text supports plain English letters, numbers and symbols (accents are simplified).
- The Wi-Fi password is sent over the local keychain Wi-Fi, which is encrypted with WPA2.

## 🙏 Credits

- [U8g2](https://github.com/olikraus/u8g2) by Oliver Kraus – display driver
- [arduinoWebSockets](https://github.com/Links2004/arduinoWebSockets) by Markus Sattler – WebSocket server
- [arduino-esp32](https://github.com/espressif/arduino-esp32) by Espressif – ESP32 core

These libraries keep their own licenses.

## 📜 License

This project is released under the **MIT License** – see the [LICENSE](LICENSE) file. You are free to use, change and share it, just keep the copyright notice.

## 📣 Follow the project

<p align="center">
  <a href="https://www.youtube.com/@YOUR_CHANNEL"><img alt="YouTube" src="https://img.shields.io/badge/YouTube-Subscribe-red?style=for-the-badge&logo=youtube&logoColor=white"></a>
  &nbsp;
  <a href="https://www.instagram.com/YOUR_USERNAME/"><img alt="Instagram" src="https://img.shields.io/badge/Instagram-Follow-E4405F?style=for-the-badge&logo=instagram&logoColor=white"></a>
</p>

<p align="center">If you like this project, give it a ⭐ on GitHub and share your build!</p>
