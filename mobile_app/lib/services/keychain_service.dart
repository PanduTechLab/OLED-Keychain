import 'dart:async';
import 'dart:typed_data';
import 'package:flutter/material.dart';
import 'package:web_socket_channel/web_socket_channel.dart';
import 'package:intl/intl.dart';

enum ConnectionStatus {
  disconnected,
  connecting,
  connected,
}

enum PasswordChangeStatus {
  idle,
  sending,
  success,
  wrongOldPassword,
  badNewPassword,
  flashError,
}

class KeychainService extends ChangeNotifier {
  String host = '192.168.4.1';
  int port = 81;

  ConnectionStatus _status = ConnectionStatus.disconnected;
  ConnectionStatus get status => _status;

  // Theme Mode (Dark by default, togglable to Light)
  ThemeMode _themeMode = ThemeMode.dark;
  ThemeMode get themeMode => _themeMode;
  bool get isDarkMode => _themeMode == ThemeMode.dark;

  void toggleTheme() {
    _themeMode = _themeMode == ThemeMode.dark ? ThemeMode.light : ThemeMode.dark;
    notifyListeners();
  }

  // 12-Hour vs 24-Hour Clock Format
  bool _is24Hour = true;
  bool get is24Hour => _is24Hour;

  void setClockFormat(bool is24) {
    _is24Hour = is24;
    sendText(is24 ? 'H:24' : 'H:12');
    notifyListeners();
  }

  WebSocketChannel? _channel;
  StreamSubscription? _sub;
  Timer? _pingTimer;
  Timer? _videoStreamTimer;

  // Flow control: Wait for ESP32 'R' ACK
  bool _canSendFrame = true;
  Timer? _frameSafetyTimeout;

  // RTC Clock state
  String _rtcTime = '--:--:--';
  String get rtcTime => _rtcTime;
  bool _rtcPresent = false;
  bool get rtcPresent => _rtcPresent;
  bool _rtcUnset = false;
  bool get rtcUnset => _rtcUnset;

  // Password change result status
  PasswordChangeStatus _passwordStatus = PasswordChangeStatus.idle;
  PasswordChangeStatus get passwordStatus => _passwordStatus;
  String _passwordMessage = '';
  String get passwordMessage => _passwordMessage;

  // Streaming stats
  int _framesSent = 0;
  int get framesSent => _framesSent;
  int _currentFps = 0;
  int get currentFps => _currentFps;
  int _fpsCounter = 0;
  DateTime _lastFpsCheck = DateTime.now();

  KeychainService() {
    _startFpsTicker();
  }

  void _startFpsTicker() {
    Timer.periodic(const Duration(seconds: 1), (timer) {
      final now = DateTime.now();
      final diff = now.difference(_lastFpsCheck).inMilliseconds / 1000.0;
      if (diff >= 1.0) {
        _currentFps = (_fpsCounter / diff).round();
        _fpsCounter = 0;
        _lastFpsCheck = now;
        notifyListeners();
      }
    });
  }

  Future<void> connect({String? customHost}) async {
    if (customHost != null && customHost.isNotEmpty) {
      host = customHost;
    }
    if (_status == ConnectionStatus.connected || _status == ConnectionStatus.connecting) {
      return;
    }

    _status = ConnectionStatus.connecting;
    notifyListeners();

    try {
      final uri = Uri.parse('ws://$host:$port/');
      _channel = WebSocketChannel.connect(uri);
      await _channel!.ready;

      _status = ConnectionStatus.connected;
      _canSendFrame = true;
      notifyListeners();

      _sub = _channel!.stream.listen(
        _onMessageReceived,
        onDone: _onDisconnected,
        onError: (err) {
          debugPrint('WebSocket error: $err');
          _onDisconnected();
        },
      );

      // Request DS3231 RTC Clock & 12/24 state
      sendText('G');

      _pingTimer?.cancel();
      _pingTimer = Timer.periodic(const Duration(seconds: 15), (_) {
        if (_status == ConnectionStatus.connected) {
          sendText('G');
        }
      });
    } catch (e) {
      debugPrint('Connection failed: $e');
      _onDisconnected();
    }
  }

  void disconnect() {
    _pingTimer?.cancel();
    _videoStreamTimer?.cancel();
    _frameSafetyTimeout?.cancel();
    _sub?.cancel();
    _channel?.sink.close();
    _channel = null;
    _status = ConnectionStatus.disconnected;
    _canSendFrame = true;
    notifyListeners();
  }

  void _onDisconnected() {
    _status = ConnectionStatus.disconnected;
    _canSendFrame = true;
    _videoStreamTimer?.cancel();
    notifyListeners();
  }

  void _onMessageReceived(dynamic data) {
    if (data is String) {
      if (data == 'R') {
        // Flow Control: ESP32 has displayed frame on OLED and is READY
        _canSendFrame = true;
        _frameSafetyTimeout?.cancel();
      } else if (data == 'X') {
        // Stopped from touch sensor (3 taps)
        _videoStreamTimer?.cancel();
        notifyListeners();
      } else if (data == 'H:12') {
        _is24Hour = false;
        notifyListeners();
      } else if (data == 'H:24') {
        _is24Hour = true;
        notifyListeners();
      } else if (data.startsWith('T:')) {
        _handleClockMessage(data.substring(2));
      } else if (data == 'W:OK') {
        _passwordStatus = PasswordChangeStatus.success;
        _passwordMessage = 'Password changed successfully! Keychain is restarting.';
        notifyListeners();
      } else if (data == 'W:WRONG_OLD') {
        _passwordStatus = PasswordChangeStatus.wrongOldPassword;
        _passwordMessage = 'Incorrect current password! Please verify old password.';
        notifyListeners();
      } else if (data == 'W:BAD_NEW') {
        _passwordStatus = PasswordChangeStatus.badNewPassword;
        _passwordMessage = 'New password invalid (must be 8-63 standard characters).';
        notifyListeners();
      } else if (data == 'W:FLASH_ERROR') {
        _passwordStatus = PasswordChangeStatus.flashError;
        _passwordMessage = 'Storage error on keychain flash.';
        notifyListeners();
      }
    }
  }

  void _handleClockMessage(String payload) {
    if (payload == 'NORTC') {
      _rtcPresent = false;
      _rtcTime = 'RTC Not Detected';
      notifyListeners();
      return;
    }
    _rtcPresent = true;
    final parts = payload.split(' ');
    if (parts.length >= 3) {
      _rtcUnset = parts[0] == 'UNSET';
      final datePart = parts[1];
      final timePart = parts[2];
      
      if (!_is24Hour && timePart.contains(':')) {
        final tParts = timePart.split(':');
        int hour = int.tryParse(tParts[0]) ?? 0;
        final minute = tParts.length > 1 ? tParts[1] : '00';
        final second = tParts.length > 2 ? tParts[2] : '00';
        final ampm = hour >= 12 ? 'PM' : 'AM';
        hour = hour % 12;
        if (hour == 0) hour = 12;
        final hStr = hour.toString().padLeft(2, '0');
        _rtcTime = '$datePart $hStr:$minute:$second $ampm';
      } else {
        _rtcTime = '$datePart $timePart';
      }
    } else {
      _rtcTime = payload;
    }
    notifyListeners();
  }

  bool sendText(String text) {
    if (_status != ConnectionStatus.connected || _channel == null) {
      return false;
    }
    _channel!.sink.add(text);
    return true;
  }

  bool sendFrame(Uint8List oled1024Bytes) {
    if (_status != ConnectionStatus.connected || _channel == null) {
      return false;
    }
    if (!_canSendFrame) {
      return false;
    }

    _canSendFrame = false;
    _channel!.sink.add(oled1024Bytes);
    _framesSent++;
    _fpsCounter++;

    _frameSafetyTimeout?.cancel();
    _frameSafetyTimeout = Timer(const Duration(milliseconds: 250), () {
      _canSendFrame = true;
    });

    return true;
  }

  void sendStaticImage(Uint8List oled1024Bytes) {
    sendText('I');
    _canSendFrame = true;
    sendFrame(oled1024Bytes);
  }

  void startFrameStream(List<Uint8List> frames, int fps) {
    _videoStreamTimer?.cancel();
    sendText('V');
    _canSendFrame = true;
    _framesSent = 0;

    int frameIndex = 0;
    final intervalMs = (1000 / fps).round();

    _videoStreamTimer = Timer.periodic(Duration(milliseconds: intervalMs), (timer) {
      if (_status != ConnectionStatus.connected || frameIndex >= frames.length) {
        stopStream();
        return;
      }
      if (_canSendFrame) {
        sendFrame(frames[frameIndex]);
        frameIndex++;
      }
    });
  }

  void stopStream() {
    _videoStreamTimer?.cancel();
    _videoStreamTimer = null;
    sendText('E');
    _canSendFrame = true;
    notifyListeners();
  }

  void syncPhoneTime() {
    final now = DateTime.now();
    final fmt = DateFormat('yyyy-MM-dd HH:mm:ss');
    final stamp = fmt.format(now);
    sendText('T$stamp');
  }

  void setCustomTime(DateTime dt) {
    final fmt = DateFormat('yyyy-MM-dd HH:mm:ss');
    final stamp = fmt.format(dt);
    sendText('T$stamp');
  }

  void sendLiveText(int fontLevel, String text) {
    final clean = text.replaceAll('\r', '');
    sendText('M$fontLevel$clean');
  }

  void changePassword({
    required String oldPassword,
    required String newPassword,
  }) {
    _passwordStatus = PasswordChangeStatus.sending;
    _passwordMessage = 'Verifying and updating password...';
    notifyListeners();
    sendText('W:$oldPassword|$newPassword');
  }

  void resetPasswordStatus() {
    _passwordStatus = PasswordChangeStatus.idle;
    _passwordMessage = '';
    notifyListeners();
  }

  @override
  void dispose() {
    disconnect();
    super.dispose();
  }
}
