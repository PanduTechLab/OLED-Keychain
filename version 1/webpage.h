#pragma once
// =====================================================================
//  webpage.h  -  Responsive Web Dashboard served by ESP32-C3
//  Served at http://192.168.4.1 (or captive portal)
//  Features:
//    - New Robot Logo (White frame, Electric Blue eyes)
//    - Light Mode / Dark Mode instant theme toggle
//    - 12-Hour (AM/PM) vs 24-Hour OLED clock toggle
//    - Video, GIF & Image streaming with ACK flow control
//    - Two-factor verified Wi-Fi password management
// =====================================================================
#include <Arduino.h>

const char PAGE[] PROGMEM = R"=====(<!DOCTYPE html>
<html lang="en" data-theme="light">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<title>Robo Keychain - Control Hub</title>
<style>
  :root {
    --bg-main: #0B1528;
    --bg-card: #132038;
    --bg-card-hover: #1A2B4A;
    --border-color: #243B61;
    --primary: #3B82F6;
    --primary-glow: rgba(59, 130, 246, 0.35);
    --secondary: #38BDF8;
    --text-main: #F8FAFC;
    --text-muted: #94A3B8;
    --success: #38BDF8;
    --danger: #60A5FA;
    --warning: #38BDF8;
    --input-bg: #0E1A2E;
    --btn-alt-bg: #1A2B4A;
    --clock-bg: #0E1A2E;
    --btn-text: #FFFFFF;
    --danger-bg: #1E3A8A;
    --danger-text: #FFFFFF;
  }
  [data-theme="light"] {
    --bg-main: linear-gradient(135deg, #FFFFFF 0%, #EDF4FF 55%, #D8E8FF 100%);
    --bg-card: #FFFFFF;
    --bg-card-hover: #F2F7FF;
    --border-color: #DCE8FA;
    --primary: #0066FF;
    --primary-glow: rgba(0, 102, 255, 0.22);
    --secondary: #38BDF8;
    --text-main: #0B1528;
    --text-muted: #5B6B84;
    --success: #0066FF;
    --danger: #0B1528;
    --warning: #38BDF8;
    --input-bg: #F5F9FF;
    --btn-alt-bg: #EAF2FF;
    --clock-bg: #F5F9FF;
    --btn-text: #FFFFFF;
    --danger-bg: #0B1528;
    --danger-text: #FFFFFF;
  }
  * { box-sizing: border-box; margin: 0; padding: 0; }
  body {
    font-family: -apple-system, BlinkMacSystemFont, "Segoe UI", Roboto, Helvetica, Arial, sans-serif;
    background: var(--bg-main);
    min-height: 100vh;
    color: var(--text-main);
    padding: 16px 12px 40px;
    line-height: 1.45;
    transition: background 0.3s, color 0.3s;
    -webkit-font-smoothing: antialiased;
  }
  .app-container { max-width: 1140px; margin: 0 auto; }
  header {
    background: var(--bg-card);
    border: 1px solid var(--border-color);
    border-radius: 14px;
    padding: 12px 18px;
    margin-bottom: 18px;
    display: flex;
    justify-content: space-between;
    align-items: center;
    flex-wrap: wrap;
    gap: 12px;
    box-shadow: 0 4px 20px rgba(0, 102, 255, 0.08);
  }
  .brand { display: flex; align-items: center; gap: 12px; }
  .brand-logo {
    width: 38px;
    height: 26px;
    object-fit: contain;
    filter: drop-shadow(0 0 6px var(--primary));
  }
  .brand h1 {
    font-size: 18px;
    font-weight: 700;
    letter-spacing: -0.3px;
    color: var(--text-main);
  }
  .brand p { font-size: 11px; color: var(--text-muted); }
  .header-actions { display: flex; align-items: center; gap: 10px; }
  .theme-toggle-btn {
    background: var(--btn-alt-bg);
    color: var(--text-main);
    border: 1px solid var(--border-color);
    border-radius: 20px;
    padding: 6px 12px;
    font-size: 12px;
    font-weight: 600;
    cursor: pointer;
    display: flex;
    align-items: center;
    gap: 6px;
    transition: all 0.2s;
  }
  .theme-toggle-btn:hover { border-color: var(--primary); }
  .status-badge {
    display: flex;
    align-items: center;
    gap: 8px;
    padding: 6px 14px;
    border-radius: 20px;
    background: var(--input-bg);
    border: 1px solid var(--border-color);
    font-size: 12px;
    font-weight: 500;
  }
  .status-dot {
    width: 9px;
    height: 9px;
    border-radius: 50%;
    background: var(--danger);
  }
  .status-dot.online { background: var(--success); box-shadow: 0 0 10px var(--success); }
  .status-dot.connecting { background: var(--warning); animation: blink 1s infinite alternate; }
  @keyframes blink { from { opacity: 0.3; } to { opacity: 1; } }

  .grid-layout {
    display: grid;
    grid-template-columns: repeat(auto-fit, minmax(330px, 1fr));
    gap: 16px;
  }
  .card {
    background: var(--bg-card);
    border: 1px solid var(--border-color);
    border-radius: 14px;
    padding: 16px;
    box-shadow: 0 4px 18px rgba(0, 102, 255, 0.06);
    display: flex;
    flex-direction: column;
    gap: 14px;
  }
  .card-header {
    display: flex;
    justify-content: space-between;
    align-items: center;
    border-bottom: 1px solid var(--border-color);
    padding-bottom: 10px;
  }
  .card-title {
    font-size: 15px;
    font-weight: 600;
    color: var(--text-main);
    display: flex;
    align-items: center;
    gap: 8px;
  }
  .card-badge {
    font-size: 11px;
    padding: 2px 8px;
    border-radius: 10px;
    background: var(--btn-alt-bg);
    color: var(--text-muted);
    font-weight: 500;
  }

  /* OLED Bezel & Simulator */
  .oled-hardware-frame {
    background: radial-gradient(circle, #1A2B4A 0%, #0B1528 100%);
    border: 2px solid #2D4A77;
    border-radius: 16px;
    padding: 14px;
    position: relative;
    box-shadow: inset 0 2px 4px rgba(255, 255, 255, 0.12), 0 8px 24px rgba(11, 21, 40, 0.28);
  }
  .oled-rivet {
    position: absolute;
    width: 6px;
    height: 6px;
    border-radius: 50%;
    background: #5B6B84;
    box-shadow: inset 0 1px 1px #0B1528;
  }
  .rivet-tl { top: 8px; left: 8px; }
  .rivet-tr { top: 8px; right: 8px; }
  .rivet-bl { bottom: 8px; left: 8px; }
  .rivet-br { bottom: 8px; right: 8px; }
  .oled-glass {
    background: #070E1A;
    border: 1px solid #243B61;
    border-radius: 8px;
    overflow: hidden;
    position: relative;
    box-shadow: 0 0 16px rgba(56, 189, 248, 0.22);
  }
  .oled-glass::before {
    content: '';
    position: absolute;
    top: 0; left: 0; right: 0; height: 45%;
    background: linear-gradient(180deg, rgba(255, 255, 255, 0.08) 0%, transparent 100%);
    pointer-events: none;
    z-index: 2;
  }
  canvas#c {
    width: 100%;
    aspect-ratio: 2 / 1;
    display: block;
    image-rendering: pixelated;
    background: #070E1A;
  }
  .oled-spec-bar {
    display: flex;
    justify-content: space-between;
    font-size: 11px;
    color: #94A3B8;
    margin-top: 8px;
    padding: 0 4px;
    font-family: monospace;
  }

  .btn {
    display: inline-flex;
    align-items: center;
    justify-content: center;
    gap: 7px;
    background: linear-gradient(135deg, var(--secondary) 0%, var(--primary) 100%);
    color: var(--btn-text);
    font-weight: 600;
    border: 0;
    border-radius: 10px;
    padding: 10px 16px;
    font-size: 14px;
    cursor: pointer;
    transition: all 0.2s ease;
  }
  .btn:hover { transform: translateY(-1px); box-shadow: 0 4px 14px var(--primary-glow); }
  .btn-alt {
    background: var(--btn-alt-bg);
    color: var(--text-main);
    border: 1px solid var(--border-color);
  }
  .btn-alt:hover { border-color: var(--primary); }
  .btn-danger { background: var(--danger-bg); color: var(--danger-text); }
  .btn-block { width: 100%; }
  .btn-group { display: flex; gap: 8px; flex-wrap: wrap; }
  .btn-group .btn { flex: 1; min-width: 90px; }

  .upload-box {
    border: 2px dashed var(--border-color);
    border-radius: 12px;
    padding: 18px 12px;
    text-align: center;
    cursor: pointer;
    transition: all 0.2s ease;
    background: var(--input-bg);
  }
  .upload-box:hover {
    border-color: var(--primary);
    background: rgba(0, 102, 255, 0.06);
  }
  .upload-icon { font-size: 26px; margin-bottom: 6px; }
  input[type=file] { display: none; }

  .control-group { display: flex; flex-direction: column; gap: 6px; }
  .control-label { font-size: 13px; color: var(--text-muted); display: flex; justify-content: space-between; }
  .control-val { color: var(--primary); font-weight: 600; }
  select, input[type=text], input[type=password], input[type=datetime-local], textarea {
    width: 100%;
    background: var(--input-bg);
    border: 1px solid var(--border-color);
    border-radius: 8px;
    padding: 9px 12px;
    color: var(--text-main);
    font-size: 14px;
    outline: none;
  }
  select:focus, input:focus, textarea:focus {
    border-color: var(--primary);
    box-shadow: 0 0 0 2px var(--primary-glow);
  }
  input[type=range] {
    -webkit-appearance: none;
    width: 100%;
    height: 6px;
    background: var(--btn-alt-bg);
    border-radius: 3px;
    outline: none;
    margin: 6px 0;
  }
  input[type=range]::-webkit-slider-thumb {
    -webkit-appearance: none;
    width: 18px;
    height: 18px;
    border-radius: 50%;
    background: var(--primary);
    cursor: pointer;
  }
  .toggle-row { display: flex; align-items: center; gap: 16px; flex-wrap: wrap; font-size: 13px; }
  .toggle-item { display: flex; align-items: center; gap: 7px; cursor: pointer; }
  .toggle-item input[type=checkbox] { accent-color: var(--primary); width: 16px; height: 16px; }

  pre.oled-text-preview {
    background: #070E1A;
    border: 1px solid #243B61;
    border-radius: 8px;
    padding: 10px;
    color: #38BDF8;
    font-family: monospace;
    font-size: 13px;
    min-height: 52px;
    white-space: pre-wrap;
  }

  .banner { padding: 8px 12px; border-radius: 8px; font-size: 13px; display: flex; align-items: center; gap: 8px; }
  .banner-info { background: rgba(0, 102, 255, 0.10); border: 1px solid rgba(0, 102, 255, 0.35); color: var(--text-main); }
  .banner-success { background: rgba(56, 189, 248, 0.12); border: 1px solid rgba(56, 189, 248, 0.40); color: var(--text-main); }
  .banner-danger { background: rgba(11, 21, 40, 0.10); border: 1px solid rgba(91, 107, 132, 0.45); color: var(--text-main); }
  .hidden { display: none !important; }

  .digital-clock-readout {
    background: var(--clock-bg);
    border: 1px solid var(--border-color);
    border-radius: 10px;
    padding: 12px;
    text-align: center;
    font-family: monospace;
    font-size: 22px;
    font-weight: 700;
    color: var(--primary);
    letter-spacing: 1px;
  }
  .clock-status-tag { font-size: 11px; font-family: sans-serif; color: var(--text-muted); margin-top: 4px; }
  .clock-mode-group { display: flex; gap: 8px; margin: 8px 0; }
  .clock-mode-btn {
    flex: 1;
    background: var(--btn-alt-bg);
    color: var(--text-main);
    border: 1px solid var(--border-color);
    border-radius: 8px;
    padding: 8px;
    font-size: 13px;
    font-weight: 600;
    cursor: pointer;
    text-align: center;
  }
  .clock-mode-btn.active {
    background: var(--primary);
    color: var(--btn-text);
    border-color: var(--primary);
  }

  .input-with-eye { position: relative; display: flex; align-items: center; }
  .eye-btn {
    position: absolute;
    right: 10px;
    background: transparent;
    border: 0;
    color: var(--text-muted);
    cursor: pointer;
    font-size: 15px;
  }
  footer { text-align: center; margin-top: 24px; font-size: 12px; color: var(--text-muted); }
</style>
</head>
<body>
<div class="app-container">

  <!-- Header -->
  <header>
    <div class="brand">
      <img id="headerLogo" class="brand-logo" alt="Robo Logo" src="data:image/png;base64,iVBORw0KGgoAAAANSUhEUgAAAGUAAABdCAYAAAC8VagPAAACnUlEQVR4nO2cy1LDMAxF40y3hAUb2PH/X8UONiwaPkBMmSnT6TSOH5J9I9+za2nTWMeS7KYkTIMgInL7OIQQJlBgT8xCxBZoguZpcCG5r22BSylSEGQkMe6kSEVwUcS4kiIKQUUQ40qKFygFEDdSBKDsaOFGiidcSBFHWeJGiiYIu3tKARPiQooolS4UIS6keBNy4TQ5JYAFOgdmCiCUAsihpYiz/YkLKV6hFEAoBRBKAYRSAJm9rrzkwCsz+F2vGAQXfbcPe3LSaKYjCoI7IelQdtDEQPWUXn1AwPpP8DqwXmhkXdUBKMJGUNGbKMNWTnZPoZB8cmOWbJAy2mVMUqZQiA6pcdyVQiG6pMQTap8yCrIjJiqFWWJHLLbMFECC2jLuJ/7y5f1t8sD68bn5N3kKKisycyleZKTIMZVS0kvupXiVEROjJcWkp4wgxHKc6lJGEaI13kdViasvwImoKmW0LLFivk2jK2af5pilYkLex/1PioYIZkk9Vw/sKYBiKAWQmT0EjxPid0it+tTeOfTqk0ErU55fXtVkWAcn9xxSP//8/TVpMFxPWQsmRcl7DiOldHBr46D0ZrhMOQKUAgilAEIpgFAKIJQCCKUAQimAUAoglAIIpQBCKYBQyuhSSq+LLIP9dKl5puQGeFEWUnK81pOi+ZVHz5x55dEvM9rNYghXX7iNXiNbRruObsXFxf/qi2WsP1cHp0dP8leTbSvFfUKo7lNYwkA3jyOKWZXHbLKjH0nMWjnW5P8O5mqs7+TjzQ0UZRzmjhOevu1ddzIjV8pWRYoehUtjW7ak8CJXJ2J9OyqFu/w+7GYKxeizF9Ok8kUxeqTEMrmnUAzYLXBzD0rqYlccZC6X7SZy9cynHP2qolqORhYUFEv7Lz8sN8tiE24cAAAAAElFTkSuQmCC">
      <div>
        <h1>Robo Keychain Studio</h1>
        <p>ESP32-C3 Wireless OLED Hub &bull; 128&times;64</p>
      </div>
    </div>
    <div class="header-actions">
      <button id="btnThemeToggle" class="theme-toggle-btn">&#9728; Light</button>
      <div class="status-badge">
        <div id="statusDot" class="status-dot"></div>
        <span id="statusText">Connecting...</span>
      </div>
    </div>
  </header>

  <!-- Live Message Alert -->
  <div id="liveAlert" class="banner banner-info hidden" style="margin-bottom:16px;"></div>

  <!-- Dashboard Grid -->
  <div class="grid-layout">

    <!-- Card 1: OLED Display & Media Streamer -->
    <div class="card">
      <div class="card-header">
        <span class="card-title">&#128250; Live OLED Display</span>
        <span id="streamBadge" class="card-badge">Standby</span>
      </div>

      <!-- Simulated OLED Screen -->
      <div class="oled-hardware-frame">
        <div class="oled-rivet rivet-tl"></div>
        <div class="oled-rivet rivet-tr"></div>
        <div class="oled-rivet rivet-bl"></div>
        <div class="oled-rivet rivet-br"></div>
        <div class="oled-glass">
          <canvas id="c" width="128" height="64"></canvas>
        </div>
        <div class="oled-spec-bar">
          <span>SSD1306 128&times;64</span>
          <span id="fpsReadout">0 FPS</span>
          <span id="frameStats">0 frames</span>
        </div>
      </div>

      <!-- File Upload Zone -->
      <label class="upload-box">
        <div class="upload-icon">&#128193;</div>
        <strong>Select Video, Photo, or GIF</strong>
        <p style="font-size:12px;color:var(--text-muted);margin-top:4px;">MP4, WebM, MOV, GIF, JPG, PNG &bull; Auto-scaled to 128&times;64</p>
        <input id="fileInput" type="file" accept="video/*,image/*">
      </label>

      <!-- Media Actions -->
      <div class="btn-group">
        <button id="btnReplay" class="btn btn-alt">&#9654; Replay</button>
        <button id="btnRotate" class="btn btn-alt">&#128259; Rotate 0&deg;</button>
        <button id="btnStop" class="btn btn-danger">&#9209; Stop</button>
      </div>
      <small style="color:var(--text-muted);font-size:12px;">Flow-Controlled streaming guarantees stable Wi-Fi playback without drops.</small>
    </div>

    <!-- Card 2: Picture Style & Dithering Engine -->
    <div class="card">
      <div class="card-header">
        <span class="card-title">&#127912; Image Style &amp; Dither</span>
        <span id="autoMethodTag" class="card-badge">Auto Engine</span>
      </div>

      <div class="control-group">
        <label class="control-label">Conversion Algorithm</label>
        <select id="selMethod">
          <option value="auto">Auto (Smart Content Detection)</option>
          <option value="bayer">Ordered Dots (Bayer 8x8) - Best for Video</option>
          <option value="fs">Floyd-Steinberg - Best for Photos</option>
          <option value="atk">Atkinson - Crisp Logos &amp; Icons</option>
          <option value="adapt">Adaptive Local Threshold - Best for Text</option>
          <option value="thresh">Fixed Threshold - Pure High Contrast</option>
        </select>
      </div>

      <div class="toggle-row">
        <label class="toggle-item"><input type="checkbox" id="chkInvert"> Invert Display</label>
        <label class="toggle-item"><input type="checkbox" id="chkSharpen" checked> High Sharpness</label>
      </div>

      <div class="control-group">
        <div class="control-label"><span>Brightness</span><span class="control-val" id="valBrightness">0</span></div>
        <input id="rngBrightness" type="range" min="-100" max="100" value="0">
      </div>

      <div class="control-group" id="rowThreshold" style="display:none;">
        <div class="control-label"><span>Threshold Cutoff</span><span class="control-val" id="valThreshold">128</span></div>
        <input id="rngThreshold" type="range" min="0" max="255" value="128">
      </div>

      <div class="control-group" id="rowSensitivity">
        <div class="control-label"><span>Text Edge Detail</span><span class="control-val" id="valSensitivity">12</span></div>
        <input id="rngSensitivity" type="range" min="2" max="40" value="12">
      </div>

      <div class="control-group">
        <div class="control-label"><span>Target Stream FPS</span><span class="control-val" id="valFps">12</span></div>
        <input id="rngFps" type="range" min="1" max="25" value="12">
      </div>
    </div>

    <!-- Card 3: Crop, Fit & Framing -->
    <div class="card">
      <div class="card-header">
        <span class="card-title">&#128391; Crop &amp; Scale</span>
        <span class="card-badge">Geometry</span>
      </div>

      <div class="control-group">
        <label class="control-label">Fit Mode</label>
        <select id="selFit">
          <option value="crop">Fill Screen (Crop Overflow)</option>
          <option value="letterbox">Fit Whole Picture (Black Bars)</option>
          <option value="stretch">Stretch to 128&times;64</option>
        </select>
      </div>

      <div class="control-group">
        <div class="control-label"><span>Digital Zoom</span><span class="control-val" id="valZoom">1.0x</span></div>
        <input id="rngZoom" type="range" min="1" max="4" step="0.05" value="1">
      </div>

      <div class="control-group">
        <div class="control-label"><span>Pan Left / Right</span></div>
        <input id="rngPanX" type="range" min="-100" max="100" value="0">
      </div>

      <div class="control-group">
        <div class="control-label"><span>Pan Up / Down</span></div>
        <input id="rngPanY" type="range" min="-100" max="100" value="0">
      </div>

      <button id="btnResetCrop" class="btn btn-alt btn-block">&#8635; Center &amp; Reset Framing</button>
    </div>

    <!-- Card 4: Live OLED Text Broadcaster -->
    <div class="card">
      <div class="card-header">
        <span class="card-title">&#9997; OLED Live Text</span>
        <span id="charCountBadge" class="card-badge">0 / 126</span>
      </div>

      <div class="control-group">
        <label class="control-label">Typography Size</label>
        <select id="selTextSize">
          <option value="1">Small Font (21 chars &times; 6 lines)</option>
          <option value="2">Medium Font (18 chars &times; 4 lines)</option>
          <option value="3">Large Font (12 chars &times; 3 lines)</option>
        </select>
      </div>

      <textarea id="txtInput" rows="3" placeholder="Type text to display on OLED..."></textarea>

      <div class="control-group">
        <label class="control-label">OLED Live Word-Wrap Preview:</label>
        <pre id="txtPreview" class="oled-text-preview"></pre>
      </div>

      <div class="btn-group">
        <button id="btnSendText" class="btn">&#128228; Show on OLED</button>
        <button id="btnClearText" class="btn btn-alt">&#128465; Clear</button>
      </div>
    </div>

    <!-- Card 5: Real-Time Clock (DS3231) -->
    <div class="card">
      <div class="card-header">
        <span class="card-title">&#9200; RTC Clock (DS3231)</span>
        <span id="rtcStatusBadge" class="card-badge">Syncing...</span>
      </div>

      <div class="digital-clock-readout">
        <div id="clockDisplay">--:--:--</div>
        <div id="clockDateDisplay" class="clock-status-tag">Waiting for keychain...</div>
      </div>

      <!-- 12-Hour vs 24-Hour Clock Toggle -->
      <div class="control-group">
        <label class="control-label">Clock Display Format</label>
        <div class="clock-mode-group">
          <button id="btnClock12" class="clock-mode-btn">12-Hour (AM/PM)</button>
          <button id="btnClock24" class="clock-mode-btn active">24-Hour</button>
        </div>
      </div>

      <button id="btnSyncPhoneTime" class="btn btn-block">&#128241; Sync With Phone Time</button>

      <div class="control-group" style="margin-top:6px;">
        <label class="control-label">Custom Date &amp; Time</label>
        <input id="inputCustomTime" type="datetime-local" step="1">
      </div>

      <button id="btnSetCustomTime" class="btn btn-alt btn-block">Set Custom Time</button>
      <small style="color:var(--text-muted);font-size:12px;">DS3231 battery maintains time even when keychain is powered off.</small>
    </div>

    <!-- Card: Live OLED Draw Pad -->
    <div class="card">
      <div class="card-header">
        <span class="card-title">&#9998; Live OLED Draw Pad</span>
        <span class="card-badge">Touch Mirror</span>
      </div>

      <!-- Simulated OLED Screen for Drawing -->
      <div class="oled-hardware-frame">
        <div class="oled-rivet rivet-tl"></div>
        <div class="oled-rivet rivet-tr"></div>
        <div class="oled-rivet rivet-bl"></div>
        <div class="oled-rivet rivet-br"></div>
        <div class="oled-glass" style="cursor:crosshair;">
          <canvas id="drawPad" width="128" height="64" style="touch-action:none;display:block;width:100%;height:auto;aspect-ratio:2/1;background:#070E1A;border-radius:4px;"></canvas>
        </div>
        <div class="oled-spec-bar">
          <span>LIVE MIRROR</span>
          <span id="penSizeReadout">Pen: 2px</span>
          <span>SSD1306</span>
        </div>
      </div>

      <div class="control-group">
        <div class="control-label">
          <span>Pen Size Adjustment</span>
          <span class="control-val" id="valDrawPenSize">2px</span>
        </div>
        <input id="rngDrawPenSize" type="range" min="1" max="8" value="2" step="1">
      </div>

      <div class="toggle-row">
        <label class="toggle-item"><input type="checkbox" id="chkLiveDraw" checked> Real-time streaming to OLED as you sketch</label>
      </div>

      <div class="btn-group">
        <button id="btnSendDraw" class="btn">&#128228; Show on OLED</button>
        <button id="btnClearDraw" class="btn btn-danger">&#128465; Clear Panel</button>
      </div>
      <small style="color:var(--text-muted);font-size:12px;">Draw with finger or mouse &bull; Instant mirror on keychain screen without lag.</small>
    </div>

    <!-- Card 6: Wi-Fi Security & Password Manager -->
    <div class="card">
      <div class="card-header">
        <span class="card-title">&#128272; Wi-Fi Password</span>
        <span class="card-badge">Security</span>
      </div>

      <div class="control-group">
        <label class="control-label">Network Name (SSID)</label>
        <input type="text" value="Robo-Keychain" readonly style="cursor:not-allowed;opacity:0.8;">
      </div>

      <div class="control-group">
        <label class="control-label">Current / Old Password</label>
        <div class="input-with-eye">
          <input id="inputOldPass" type="password" maxlength="63" placeholder="Enter current password" autocomplete="current-password">
          <button type="button" class="eye-btn" onclick="togglePass('inputOldPass')">&#128065;</button>
        </div>
      </div>

      <div class="control-group">
        <label class="control-label">New Password (8-63 characters)</label>
        <div class="input-with-eye">
          <input id="inputNewPass" type="password" maxlength="63" placeholder="Enter new password" autocomplete="new-password">
          <button type="button" class="eye-btn" onclick="togglePass('inputNewPass')">&#128065;</button>
        </div>
      </div>

      <div class="control-group">
        <label class="control-label">Confirm New Password</label>
        <div class="input-with-eye">
          <input id="inputConfirmPass" type="password" maxlength="63" placeholder="Confirm new password" autocomplete="new-password">
          <button type="button" class="eye-btn" onclick="togglePass('inputConfirmPass')">&#128065;</button>
        </div>
      </div>

      <button id="btnChangePassword" class="btn btn-block">&#128273; Update Wi-Fi Password</button>

      <div class="banner banner-info" style="font-size:11px;margin-top:4px;">
        &#9432; Emergency Reset: Hold the touch sensor while powering on for 3 seconds to restore default password <strong>12345678</strong>.
      </div>
    </div>

  </div>

  <video id="v" controls playsinline muted style="display:none"></video>
  <img id="im" style="display:none" alt="">

  <footer>
    Robo Keychain Studio &bull; PanduTechLab &bull; MIT License
  </footer>
</div>

<script>
const W = 128, H = 64, SS = 4, SW = W * SS, SH = H * SS;
const $ = id => document.getElementById(id);
const c = $('c'), ctx = c.getContext('2d');
const sc = document.createElement('canvas'); sc.width = SW; sc.height = SH;
const sctx = sc.getContext('2d', { willReadFrequently: true });
const v = $('v'), im = $('im');

let ws = null, src = null, timer = null, kind = null, lastKind = null;
let rot = 0, tl = null, thi = null, curUrl = null, clk = null;
let framesSent = 0, lastFpsCheck = performance.now(), currentFpsCount = 0;
let canSendFrame = true, frameSafetyTimeout = null;
let is24Hour = true;

/* ---------- Theme Switcher ---------- */
const btnThemeToggle = $('btnThemeToggle');
function setTheme(theme) {
  document.documentElement.setAttribute('data-theme', theme);
  localStorage.setItem('robo_theme', theme);
  btnThemeToggle.innerHTML = theme === 'light' ? '&#9790; Dark' : '&#9728; Light';
}
btnThemeToggle.onclick = () => {
  const current = document.documentElement.getAttribute('data-theme') || 'dark';
  setTheme(current === 'dark' ? 'light' : 'dark');
};
const savedTheme = localStorage.getItem('robo_theme') || 'light';
setTheme(savedTheme);

/* ---------- Draw Default Robot Logo on Simulated OLED ---------- */
function drawDefaultLogoOnCanvas() {
  ctx.fillStyle = '#070E1A';
  ctx.fillRect(0, 0, W, H);
  const logo = $('headerLogo');
  if (logo.complete && logo.naturalWidth > 0) {
    const scale = Math.min((W - 32) / logo.naturalWidth, (H - 16) / logo.naturalHeight);
    const dw = logo.naturalWidth * scale, dh = logo.naturalHeight * scale;
    ctx.drawImage(logo, (W - dw) / 2, (H - dh) / 2 - 4, dw, dh);
    ctx.fillStyle = '#38BDF8';
    ctx.font = '8px monospace';
    ctx.textAlign = 'center';
    ctx.fillText('KeyChain Ready', W / 2, H - 4);
  }
}
$('headerLogo').onload = drawDefaultLogoOnCanvas;
setTimeout(drawDefaultLogoOnCanvas, 200);

const METHODS = {
  bayer: 'Ordered Dots', fs: 'Floyd-Steinberg', atk: 'Atkinson',
  adapt: 'Adaptive (Text)', thresh: 'Threshold'
};

function showAlert(text, type = 'info') {
  const el = $('liveAlert');
  el.textContent = text;
  el.className = 'banner banner-' + type;
  el.classList.remove('hidden');
  if (type === 'success' || type === 'info') {
    setTimeout(() => { if (el.textContent === text) el.classList.add('hidden'); }, 6000);
  }
}

function togglePass(inputId) {
  const el = $(inputId);
  el.type = el.type === 'password' ? 'text' : 'password';
}

/* ---------- WebSocket Connection & Flow Control ---------- */
function connectWebSocket() {
  const statusDot = $('statusDot'), statusText = $('statusText');
  statusDot.className = 'status-dot connecting';
  statusText.textContent = 'Connecting...';

  ws = new WebSocket('ws://' + location.hostname + ':81/');
  ws.binaryType = 'arraybuffer';

  ws.onopen = () => {
    statusDot.className = 'status-dot online';
    statusText.textContent = 'Connected (192.168.4.1)';
    showAlert('Connected to Robo Keychain.', 'success');
    sendWsText('G'); // Ask for current RTC clock and 12/24 format
    canSendFrame = true;
  };

  ws.onclose = () => {
    statusDot.className = 'status-dot';
    statusText.textContent = 'Disconnected - Retrying...';
    stopStream();
    setTimeout(connectWebSocket, 1500);
  };

  ws.onmessage = e => {
    if (typeof e.data === 'string') {
      const msg = e.data;
      if (msg === 'R') {
        canSendFrame = true;
        clearTimeout(frameSafetyTimeout);
      } else if (msg === 'X') {
        stopStream();
        showAlert('Stopped from keychain touch sensor (3 taps).', 'info');
      } else if (msg.startsWith('H:')) {
        updateClockModeUI(msg === 'H:24');
      } else if (msg.startsWith('T:')) {
        handleClockMsg(msg.slice(2));
      } else if (msg === 'W:OK') {
        showAlert('Password successfully changed! Keychain is restarting. Reconnect using your NEW password.', 'success');
        $('inputOldPass').value = '';
        $('inputNewPass').value = '';
        $('inputConfirmPass').value = '';
      } else if (msg === 'W:WRONG_OLD') {
        showAlert('Incorrect current/old password! Please verify and try again.', 'danger');
      } else if (msg === 'W:BAD_NEW') {
        showAlert('Invalid new password! It must be 8 to 63 standard characters.', 'danger');
      } else if (msg === 'W:FLASH_ERROR') {
        showAlert('Keychain flash error. Please try again.', 'danger');
      }
    }
  };
}
connectWebSocket();
setInterval(() => { if (ws && ws.readyState === 1) sendWsText('G'); }, 15000);

function sendWsText(str) {
  if (ws && ws.readyState === 1) {
    ws.send(str);
    return true;
  }
  return false;
}

/* ---------- 12-Hour vs 24-Hour Clock Toggle ---------- */
function updateClockModeUI(mode24) {
  is24Hour = mode24;
  $('btnClock24').className = 'clock-mode-btn' + (is24Hour ? ' active' : '');
  $('btnClock12').className = 'clock-mode-btn' + (!is24Hour ? ' active' : '');
  renderClock();
}
$('btnClock12').onclick = () => {
  updateClockModeUI(false);
  sendWsText('H:12');
  showAlert('OLED Clock set to 12-Hour format (AM/PM).', 'info');
};
$('btnClock24').onclick = () => {
  updateClockModeUI(true);
  sendWsText('H:24');
  showAlert('OLED Clock set to 24-Hour format.', 'info');
};

/* ---------- RTC Clock Handlers ---------- */
const pad = n => String(n).padStart(2, '0');
function handleClockMsg(s) {
  const badge = $('rtcStatusBadge');
  if (s === 'NORTC') {
    clk = null;
    $('clockDisplay').textContent = 'NO RTC';
    $('clockDateDisplay').textContent = 'DS3231 module not detected';
    badge.textContent = 'Hardware Error';
    badge.style.color = 'var(--danger)';
    return;
  }
  const m = s.match(/^(OK|UNSET) (\d+)-(\d+)-(\d+) (\d+):(\d+):(\d+)/);
  if (!m) return;
  clk = {
    base: Date.UTC(+m[2], +m[3] - 1, +m[4], +m[5], +m[6], +m[7]),
    at: performance.now(),
    unset: m[1] === 'UNSET'
  };
  badge.textContent = clk.unset ? 'Time Unset' : 'DS3231 Synced';
  badge.style.color = clk.unset ? 'var(--warning)' : 'var(--success)';
  renderClock();
}

function renderClock() {
  if (!clk) return;
  const d = new Date(clk.base + performance.now() - clk.at);
  let h = d.getUTCHours();
  let ampm = '';
  if (!is24Hour) {
    ampm = h >= 12 ? ' PM' : ' AM';
    h = h % 12;
    if (h === 0) h = 12;
  }
  const timeStr = `${pad(h)}:${pad(d.getUTCMinutes())}:${pad(d.getUTCSeconds())}${ampm}`;
  const dateStr = `${d.getUTCFullYear()}-${pad(d.getUTCMonth() + 1)}-${pad(d.getUTCDate())} (UTC)`;
  $('clockDisplay').textContent = timeStr;
  $('clockDateDisplay').textContent = dateStr + (clk.unset ? ' - Battery/Power Unset' : '');
}
setInterval(renderClock, 1000);

function getLocalIsoString() {
  const now = new Date();
  return `${now.getFullYear()}-${pad(now.getMonth()+1)}-${pad(now.getDate())} ${pad(now.getHours())}:${pad(now.getMinutes())}:${pad(now.getSeconds())}`;
}

$('btnSyncPhoneTime').onclick = () => {
  const stamp = getLocalIsoString();
  if (sendWsText('T' + stamp)) {
    showAlert('Synchronizing phone time (' + stamp + ') to keychain...', 'info');
  } else {
    showAlert('Not connected to keychain.', 'danger');
  }
};

$('btnSetCustomTime').onclick = () => {
  let val = $('inputCustomTime').value;
  if (!val) { showAlert('Please select a custom date and time first.', 'danger'); return; }
  val = val.replace('T', ' ');
  if (val.length === 16) val += ':00';
  if (sendWsText('T' + val)) {
    showAlert('Custom time sent: ' + val, 'info');
  } else {
    showAlert('Not connected to keychain.', 'danger');
  }
};
$('inputCustomTime').value = getLocalIsoString().replace(' ', 'T');

/* ---------- Image & Video Processing Engine ---------- */
function drawSource(el) {
  const sw = el.videoWidth || el.naturalWidth, sh = el.videoHeight || el.naturalHeight;
  if (!sw || !sh) return false;
  const odd = rot % 180 !== 0;
  const ew = odd ? sh : sw, eh = odd ? sw : sh;
  const zoom = +$('rngZoom').value, fit = $('selFit').value;

  let kx, ky;
  if (fit === 'crop') kx = ky = Math.max(W / ew, H / eh) * zoom;
  else if (fit === 'letterbox') kx = ky = Math.min(W / ew, H / eh) * zoom;
  else { kx = (W / ew) * zoom; ky = (H / eh) * zoom; }

  const ox = -(+$('rngPanX').value / 100) * Math.max(0, (ew * kx - W) / 2);
  const oy = -(+$('rngPanY').value / 100) * Math.max(0, (eh * ky - H) / 2);

  sctx.setTransform(1, 0, 0, 1, 0, 0);
  sctx.fillStyle = '#000';
  sctx.fillRect(0, 0, SW, SH);
  sctx.imageSmoothingEnabled = true;
  sctx.imageSmoothingQuality = 'high';
  sctx.setTransform(SS, 0, 0, SS, 0, 0);
  sctx.translate(W / 2 + ox, H / 2 + oy);
  sctx.scale(kx, ky);
  sctx.rotate(rot * Math.PI / 180);
  sctx.drawImage(el, -sw / 2, -sh / 2, sw, sh);
  sctx.setTransform(1, 0, 0, 1, 0, 0);
  return true;
}

function grabGrayscale() {
  const d = sctx.getImageData(0, 0, SW, SH).data;
  const g = new Float32Array(W * H);
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      let sum = 0;
      for (let j = 0; j < SS; j++) {
        let i = ((y * SS + j) * SW + x * SS) * 4;
        for (let k = 0; k < SS; k++, i += 4) {
          sum += 0.299 * d[i] + 0.587 * d[i + 1] + 0.114 * d[i + 2];
        }
      }
      g[y * W + x] = sum / (SS * SS);
    }
  }
  return g;
}

function toneMap(g) {
  const h = new Uint32Array(256), n = g.length;
  for (let i = 0; i < n; i++) h[Math.min(255, g[i] | 0)]++;
  let a = 0, lo = 0, hi = 255;
  for (let i = 0; i < 256; i++) { a += h[i]; if (a >= n * 0.01) { lo = i; break; } }
  a = 0;
  for (let i = 255; i >= 0; i--) { a += h[i]; if (a >= n * 0.01) { hi = i; break; } }
  if (hi - lo < 24) { const m = (hi + lo) / 2; lo = m - 12; hi = m + 12; }
  if (kind === 'V') {
    if (tl === null) { tl = lo; thi = hi; }
    else { tl += (lo - tl) * 0.15; thi += (hi - thi) * 0.15; }
    lo = tl; hi = thi;
  } else { tl = null; }

  const rg = hi - lo, b = +$('rngBrightness').value;
  for (let i = 0; i < n; i++) {
    const t = (g[i] - lo) * 255 / rg + b;
    g[i] = t < 0 ? 0 : t > 255 ? 255 : t;
  }
}

function applySharpen(g) {
  const o = new Float32Array(g.length);
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      const i = y * W + x, cc = g[i];
      const u = g[y > 0 ? i - W : i], d = g[y < H - 1 ? i + W : i];
      const l = g[x > 0 ? i - 1 : i], r = g[x < W - 1 ? i + 1 : i];
      const t = cc + 1.2 * (cc - (u + d + l + r) / 4.0);
      o[i] = t < 0 ? 0 : t > 255 ? 255 : t;
    }
  }
  return o;
}

const B8 = [
  0,32,8,40,2,34,10,42,48,16,56,24,50,18,58,26,12,44,4,36,14,46,6,38,60,28,52,20,62,30,54,22,
  3,35,11,43,1,33,9,41,51,19,59,27,49,17,57,25,15,47,7,39,13,45,5,37,63,31,55,23,61,29,53,21
];
function bayerDither(g) {
  const b = new Uint8Array(W * H);
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      b[y * W + x] = g[y * W + x] > (B8[(y & 7) * 8 + (x & 7)] + 0.5) * 255 / 64 ? 1 : 0;
    }
  }
  return b;
}

function fsDither(g) {
  const b = new Uint8Array(W * H);
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      const i = y * W + x, o = g[i], n = o < 128 ? 0 : 255, e = o - n;
      b[i] = n ? 1 : 0;
      if (x + 1 < W) g[i + 1] += e * 7 / 16;
      if (y + 1 < H) {
        if (x > 0) g[i + W - 1] += e * 3 / 16;
        g[i + W] += e * 5 / 16;
        if (x + 1 < W) g[i + W + 1] += e / 16;
      }
    }
  }
  return b;
}

function atkinsonDither(g) {
  const b = new Uint8Array(W * H);
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      const i = y * W + x, o = g[i], n = o < 128 ? 0 : 255, e = (o - n) / 8;
      b[i] = n ? 1 : 0;
      if (x + 1 < W) g[i + 1] += e;
      if (x + 2 < W) g[i + 2] += e;
      if (y + 1 < H) {
        if (x > 0) g[i + W - 1] += e;
        g[i + W] += e;
        if (x + 1 < W) g[i + W + 1] += e;
      }
      if (y + 2 < H) g[i + 2 * W] += e;
    }
  }
  return b;
}

function otsu(g) {
  const h = new Uint32Array(256), n = g.length;
  let sum = 0;
  for (let i = 0; i < n; i++) { const k = Math.min(255, g[i] | 0); h[k]++; sum += k; }
  let sB = 0, wB = 0, mx = 0, thr = 128;
  for (let t = 0; t < 256; t++) {
    wB += h[t]; if (!wB) continue;
    const wF = n - wB; if (!wF) break;
    sB += t * h[t];
    const mB = sB / wB, mF = (sum - sB) / wF;
    const bw = wB * wF * (mB - mF) * (mB - mF);
    if (bw > mx) { mx = bw; thr = t; }
  }
  return thr;
}

function adaptiveThreshold(g, C) {
  const iw = W + 1, ii = new Float64Array(iw * (H + 1)), T = otsu(g), r = 7;
  const b = new Uint8Array(W * H);
  for (let y = 0; y < H; y++) {
    let row = 0;
    for (let x = 0; x < W; x++) {
      row += g[y * W + x];
      ii[(y + 1) * iw + x + 1] = ii[y * iw + x + 1] + row;
    }
  }
  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      const x0 = Math.max(0, x - r), x1 = Math.min(W, x + r + 1);
      const y0 = Math.max(0, y - r), y1 = Math.min(H, y + r + 1);
      const mean = (ii[y1 * iw + x1] - ii[y0 * iw + x1] - ii[y1 * iw + x0] + ii[y0 * iw + x0]) / ((x1 - x0) * (y1 - y0));
      const d = g[y * W + x] - mean;
      b[y * W + x] = d > C ? 1 : d < -C ? 0 : (g[y * W + x] > T ? 1 : 0);
    }
  }
  return b;
}

function fixedThreshold(g, t) {
  const b = new Uint8Array(W * H);
  for (let i = 0; i < b.length; i++) b[i] = g[i] > t ? 1 : 0;
  return b;
}

function isTextLike(g) {
  if ($('selFit').value === 'letterbox') return false;
  const h = new Uint32Array(16);
  let mx = 0, mi = 0;
  for (let i = 0; i < g.length; i++) h[Math.min(15, g[i] >> 4)]++;
  for (let i = 0; i < 16; i++) if (h[i] > mx) { mx = h[i]; mi = i; }
  return (mx / g.length > 0.55) && (mi <= 2 || mi >= 13);
}

function processFrame() {
  let g = grabGrayscale();
  toneMap(g);
  if ($('chkSharpen').checked) g = applySharpen(g);

  let m = $('selMethod').value;
  if (m === 'auto') {
    m = kind === 'V' ? 'bayer' : (isTextLike(g) ? 'adapt' : 'fs');
    $('autoMethodTag').textContent = 'Auto: ' + METHODS[m];
  } else {
    $('autoMethodTag').textContent = METHODS[m];
  }

  let bits;
  if (m === 'fs') bits = fsDither(g.slice());
  else if (m === 'atk') bits = atkinsonDither(g.slice());
  else if (m === 'bayer') bits = bayerDither(g);
  else if (m === 'adapt') bits = adaptiveThreshold(g, +$('rngSensitivity').value);
  else bits = fixedThreshold(g, +$('rngThreshold').value);

  const inv = $('chkInvert').checked;
  const out = new Uint8Array(1024);
  const imgData = ctx.createImageData(W, H);
  const p = imgData.data;

  for (let y = 0; y < H; y++) {
    for (let x = 0; x < W; x++) {
      let on = bits[y * W + x] === 1;
      if (inv) on = !on;
      const k = (y * W + x) * 4;
      const val = on ? 255 : 0;
      p[k] = on ? 0 : 0;       // Red
      p[k + 1] = on ? 242 : 0; // Green
      p[k + 2] = on ? 254 : 0; // Blue (Cyan OLED glow)
      p[k + 3] = 255;
      if (on) out[(y >> 3) * W + x] |= (1 << (y & 7));
    }
  }
  ctx.putImageData(imgData, 0, 0);
  return out;
}

/* ---------- Flow-Controlled Transmission ---------- */
function sendNextFrame() {
  if (!src || !ws || ws.readyState !== 1) return;
  if (src === v && v.readyState < 2) return;
  if (ws.bufferedAmount > 3000) return;
  if (!canSendFrame) return; // Wait for ESP32 'R' ACK

  if (!drawSource(src)) return;
  const buffer = processFrame().buffer;

  canSendFrame = false;
  ws.send(buffer);

  framesSent++;
  currentFpsCount++;
  $('frameStats').textContent = framesSent + ' frames';

  clearTimeout(frameSafetyTimeout);
  frameSafetyTimeout = setTimeout(() => { canSendFrame = true; }, 250);
}

setInterval(() => {
  const now = performance.now();
  const elapsed = (now - lastFpsCheck) / 1000;
  if (elapsed >= 1.0) {
    const fps = Math.round(currentFpsCount / elapsed);
    $('fpsReadout').textContent = (kind === 'V' ? fps : 0) + ' FPS';
    currentFpsCount = 0;
    lastFpsCheck = now;
  }
}, 1000);

/* ---------- Video & Image Stream Handling ---------- */
function startVideo() {
  kind = 'V'; lastKind = 'V'; src = v; tl = null;
  stopStream();
  $('streamBadge').textContent = 'Streaming Video';
  $('streamBadge').style.color = 'var(--primary)';

  v.loop = false; v.muted = true; v.currentTime = 0;
  sendWsText('V');
  v.play().catch(() => {});

  canSendFrame = true;
  const targetInterval = 1000 / (+$('rngFps').value);
  timer = setInterval(sendNextFrame, targetInterval);
  showAlert('Streaming video to keychain OLED...', 'info');
}

function startImage() {
  kind = 'I'; lastKind = 'I'; src = im;
  stopStream();
  $('streamBadge').textContent = 'Displaying Image';
  $('streamBadge').style.color = 'var(--success)';

  sendWsText('I');
  canSendFrame = true;
  sendNextFrame();
  showAlert('Image sent to OLED. Tap touch sensor 3 times to return to eyes.', 'success');
}

function stopStream() {
  clearInterval(timer);
  timer = null;
  clearTimeout(frameSafetyTimeout);
  canSendFrame = true;
}

v.onended = () => {
  if (kind !== 'V') return;
  stopStream();
  sendWsText('E');
  kind = null;
  $('streamBadge').textContent = 'Video Ended';
  $('streamBadge').style.color = 'var(--text-muted)';
  showAlert('Video playback completed. Replay or choose a new file.', 'success');
  drawDefaultLogoOnCanvas();
};

v.onloadeddata = startVideo;
v.onerror = () => showAlert('Error: Cannot play that video format.', 'danger');
im.onload = startImage;
im.onerror = () => showAlert('Error: Cannot open that image file.', 'danger');

function loadMediaFile(file) {
  if (!file) return;
  if (!ws || ws.readyState !== 1) {
    showAlert('Keychain is not connected. Join Robo-Keychain Wi-Fi first.', 'danger');
    return;
  }
  stopStream();
  v.pause();
  if (curUrl) URL.revokeObjectURL(curUrl);
  curUrl = URL.createObjectURL(file);

  const isVideo = file.type.startsWith('video') || /\.(mp4|mov|webm|mkv|3gp|avi|m4v)$/i.test(file.name);
  if (isVideo) {
    v.src = curUrl;
  } else {
    im.src = curUrl;
  }
}

$('fileInput').onchange = e => {
  loadMediaFile(e.target.files[0]);
  e.target.value = '';
};

$('btnReplay').onclick = () => {
  if (!lastKind) { showAlert('No previous media to replay.', 'danger'); return; }
  if (lastKind === 'V') startVideo(); else startImage();
};

$('btnStop').onclick = () => {
  if (kind === 'V') {
    stopStream();
    v.pause();
    sendWsText('E');
    kind = null;
    $('streamBadge').textContent = 'Stopped';
    showAlert('Video playback stopped.', 'info');
    drawDefaultLogoOnCanvas();
  }
};

const triggerRefresh = () => { if (kind === 'I') { canSendFrame = true; sendNextFrame(); } };

$('btnRotate').onclick = () => {
  rot = (rot + 90) % 360;
  $('btnRotate').innerHTML = '&#128259; Rotate ' + rot + '&deg;';
  triggerRefresh();
};

$('btnResetCrop').onclick = () => {
  $('rngZoom').value = 1; $('valZoom').textContent = '1.0x';
  $('rngPanX').value = 0; $('rngPanY').value = 0;
  triggerRefresh();
};

$('rngFps').oninput = () => {
  $('valFps').textContent = $('rngFps').value;
  if (kind === 'V' && timer) {
    stopStream();
    timer = setInterval(sendNextFrame, 1000 / (+$('rngFps').value));
  }
};
$('rngBrightness').oninput = () => { $('valBrightness').textContent = $('rngBrightness').value; triggerRefresh(); };
$('rngThreshold').oninput = () => { $('valThreshold').textContent = $('rngThreshold').value; triggerRefresh(); };
$('rngSensitivity').oninput = () => { $('valSensitivity').textContent = $('rngSensitivity').value; triggerRefresh(); };
$('rngZoom').oninput = () => { $('valZoom').textContent = (+$('rngZoom').value).toFixed(1) + 'x'; triggerRefresh(); };
$('rngPanX').oninput = $('rngPanY').oninput = triggerRefresh;
$('chkInvert').onchange = $('chkSharpen').onchange = $('selFit').onchange = triggerRefresh;

$('selMethod').onchange = () => {
  const m = $('selMethod').value;
  $('rowThreshold').style.display = m === 'thresh' ? 'flex' : 'none';
  $('rowSensitivity').style.display = (m === 'adapt' || m === 'auto') ? 'flex' : 'none';
  triggerRefresh();
};

/* ---------- OLED Text Transmitter & Word-Wrap ---------- */
const FONT_SPECS = {
  1: { cols: 21, rows: 6, max: 126 },
  2: { cols: 18, rows: 4, max: 72 },
  3: { cols: 12, rows: 3, max: 36 }
};

function layoutWrap(text, cols, rows) {
  const lines = [];
  for (const para of text.split('\n')) {
    let cur = '';
    for (let word of para.split(' ').filter(w => w.length)) {
      while (word.length > cols) {
        if (cur.length) { lines.push(cur); cur = ''; }
        lines.push(word.slice(0, cols));
        word = word.slice(cols);
      }
      if (!cur.length) cur = word;
      else if (cur.length + 1 + word.length <= cols) cur += ' ' + word;
      else { lines.push(cur); cur = word; }
    }
    lines.push(cur);
  }
  return { lines: lines.slice(0, rows), total: lines.length };
}

function cleanAscii(str) {
  return str.normalize('NFD').replace(/[\u0300-\u036f]/g, '').replace(/[^\x20-\x7E\n]/g, '?');
}

let textDebounce = null;
function updateOledText(send) {
  const sizeKey = $('selTextSize').value;
  const spec = FONT_SPECS[sizeKey] || FONT_SPECS[1];
  $('txtInput').maxLength = spec.max;

  let text = cleanAscii($('txtInput').value);
  if (text.length > spec.max) { text = text.slice(0, spec.max); $('txtInput').value = text; }

  const wrapped = layoutWrap(text, spec.cols, spec.rows);
  $('txtPreview').textContent = wrapped.lines.join('\n');
  $('charCountBadge').textContent = `${text.length} / ${spec.max}`;

  if (!send) return;
  if (!ws || ws.readyState !== 1) { showAlert('Not connected to keychain.', 'danger'); return; }

  stopStream();
  v.pause();
  kind = null;
  sendWsText('M' + sizeKey + text);
}

$('txtInput').oninput = () => {
  updateOledText(false);
  clearTimeout(textDebounce);
  textDebounce = setTimeout(() => updateOledText(true), 350);
};
$('selTextSize').onchange = () => updateOledText(true);
$('btnSendText').onclick = () => updateOledText(true);
$('btnClearText').onclick = () => {
  $('txtInput').value = '';
  updateOledText(true);
};
updateOledText(false);

/* ---------- Wi-Fi Password Verification & Update ---------- */
$('btnChangePassword').onclick = () => {
  const oldP = $('inputOldPass').value;
  const newP = $('inputNewPass').value;
  const cnfP = $('inputConfirmPass').value;

  if (!oldP) { showAlert('Please enter your current/old Wi-Fi password.', 'danger'); return; }
  if (newP.length < 8 || newP.length > 63) {
    showAlert('New password must be between 8 and 63 characters.', 'danger');
    return;
  }
  if (!/^[\x20-\x7E]+$/.test(newP)) {
    showAlert('Password contains invalid characters. Use letters, numbers, and symbols.', 'danger');
    return;
  }
  if (newP !== cnfP) {
    showAlert('New password and confirmation password do not match!', 'danger');
    return;
  }
  if (!confirm('Change Wi-Fi password?\n\nThe keychain will restart its Wi-Fi network. You must reconnect using your NEW password.')) {
    return;
  }

  showAlert('Verifying old password and updating...', 'info');
  if (!sendWsText('W:' + oldP + '|' + newP)) {
    showAlert('Failed to send: Not connected to keychain.', 'danger');
  }
};

/* ---------- Live OLED Draw Pad Controller ---------- */
(function() {
  const pad = $('drawPad');
  if (!pad) return;
  const pctx = pad.getContext('2d');
  pctx.fillStyle = '#070E1A';
  pctx.fillRect(0, 0, 128, 64);

  const rngSize = $('rngDrawPenSize');
  const valSize = $('valDrawPenSize');
  const txtSize = $('penSizeReadout');
  const chkLive = $('chkLiveDraw');
  const btnShow = $('btnSendDraw');
  const btnClr = $('btnClearDraw');

  let penSize = parseInt(rngSize.value, 10);
  rngSize.oninput = () => {
    penSize = parseInt(rngSize.value, 10);
    valSize.textContent = penSize + 'px';
    txtSize.textContent = 'Pen: ' + penSize + 'px';
  };

  let drawing = false, lastX = 0, lastY = 0;
  let queue = [];

  function sendCmd(cmd) {
    if (!chkLive.checked) return;
    queue.push(cmd);
  }

  function flushPadQueue() {
    if (queue.length && ws && ws.readyState === WebSocket.OPEN) {
      ws.send(queue.join(';'));
      queue = [];
    }
    requestAnimationFrame(flushPadQueue);
  }
  requestAnimationFrame(flushPadQueue);

  function getPoint(e) {
    const rect = pad.getBoundingClientRect();
    const cx = e.touches ? e.touches[0].clientX : e.clientX;
    const cy = e.touches ? e.touches[0].clientY : e.clientY;
    let x = Math.round((cx - rect.left) / rect.width * 128);
    let y = Math.round((cy - rect.top) / rect.height * 64);
    x = Math.max(0, Math.min(127, x));
    y = Math.max(0, Math.min(63, y));
    return [x, y];
  }

  function padDot(x, y, s) {
    pctx.fillStyle = '#38BDF8';
    pctx.beginPath();
    pctx.arc(x, y, Math.max(0.5, s / 2), 0, Math.PI * 2);
    pctx.fill();
  }

  function padLine(x0, y0, x1, y1, s) {
    pctx.strokeStyle = '#38BDF8';
    pctx.lineWidth = s;
    pctx.lineCap = 'round';
    pctx.lineJoin = 'round';
    pctx.beginPath();
    pctx.moveTo(x0, y0);
    pctx.lineTo(x1, y1);
    pctx.stroke();
    padDot(x1, y1, s);
  }

  function onDown(e) {
    e.preventDefault();
    drawing = true;
    const [x, y] = getPoint(e);
    lastX = x; lastY = y;
    padDot(x, y, penSize);
    sendCmd('P,' + x + ',' + y + ',' + penSize);
  }

  function onMove(e) {
    if (!drawing) return;
    e.preventDefault();
    const [x, y] = getPoint(e);
    if (x === lastX && y === lastY) return;
    padLine(lastX, lastY, x, y, penSize);
    sendCmd('L,' + lastX + ',' + lastY + ',' + x + ',' + y + ',' + penSize);
    lastX = x; lastY = y;
  }

  function onUp() {
    drawing = false;
  }

  pad.addEventListener('mousedown', onDown);
  pad.addEventListener('mousemove', onMove);
  window.addEventListener('mouseup', onUp);

  pad.addEventListener('touchstart', onDown, { passive: false });
  pad.addEventListener('touchmove', onMove, { passive: false });
  pad.addEventListener('touchend', onUp);
  pad.addEventListener('touchcancel', onUp);

  btnClr.onclick = () => {
    pctx.fillStyle = '#070E1A';
    pctx.fillRect(0, 0, 128, 64);
    if (ws && ws.readyState === WebSocket.OPEN) {
      ws.send('CLR');
    }
    showAlert('Draw pad cleared.', 'info');
  };

  btnShow.onclick = () => {
    if (!ws || ws.readyState !== WebSocket.OPEN) {
      showAlert('Keychain offline. Connect to Wi-Fi first.', 'danger');
      return;
    }
    stopStream();
    // Pack 128x64 pixels into 1024-byte OLED buffer
    const imgData = pctx.getImageData(0, 0, 128, 64);
    const buf = new Uint8Array(1024);
    const d = imgData.data;
    for (let y = 0; y < 64; y++) {
      const page = y >> 3;
      const bit = y & 7;
      for (let x = 0; x < 128; x++) {
        const idx = (y * 128 + x) * 4;
        const bright = (d[idx] > 30 || d[idx+1] > 30 || d[idx+2] > 30);
        if (bright) {
          buf[page * 128 + x] |= (1 << bit);
        }
      }
    }
    sendWsText('I');
    setTimeout(() => {
      if (ws && ws.readyState === WebSocket.OPEN) {
        ws.send(buf.buffer);
        showAlert('Draw pad frame synced to OLED!', 'success');
      }
    }, 60);
  };
})();

</script>
</body>
</html>
)=====";
