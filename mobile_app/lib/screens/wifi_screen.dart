import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/keychain_service.dart';

class WifiScreen extends StatefulWidget {
  const WifiScreen({super.key});

  @override
  State<WifiScreen> createState() => _WifiScreenState();
}

class _WifiScreenState extends State<WifiScreen> {
  final TextEditingController _oldPassCtrl = TextEditingController();
  final TextEditingController _newPassCtrl = TextEditingController();
  final TextEditingController _confirmPassCtrl = TextEditingController();

  bool _obscureOld = true;
  bool _obscureNew = true;
  bool _obscureConfirm = true;

  @override
  void dispose() {
    _oldPassCtrl.dispose();
    _newPassCtrl.dispose();
    _confirmPassCtrl.dispose();
    super.dispose();
  }

  void _submitChange(Color cardBg, Color textPrimary, Color textMuted) {
    final oldPass = _oldPassCtrl.text.trim();
    final newPass = _newPassCtrl.text.trim();
    final confirmPass = _confirmPassCtrl.text.trim();

    if (oldPass.isEmpty) {
      _showSnack('Please enter your current/old password.', isError: true);
      return;
    }
    if (newPass.length < 8 || newPass.length > 63) {
      _showSnack('New password must be between 8 and 63 characters.', isError: true);
      return;
    }
    if (newPass != confirmPass) {
      _showSnack('New password and confirmation do not match!', isError: true);
      return;
    }

    showDialog(
      context: context,
      builder: (ctx) => AlertDialog(
        backgroundColor: cardBg,
        title: Text('Change Wi-Fi Password?', style: TextStyle(color: textPrimary)),
        content: Text(
          'The keychain Wi-Fi network will restart immediately. You will need to join "Robo-Keychain" again with your NEW password.',
          style: TextStyle(color: textMuted),
        ),
        actions: [
          TextButton(
            onPressed: () => Navigator.pop(ctx),
            child: const Text('Cancel', style: TextStyle(color: Colors.grey)),
          ),
          ElevatedButton(
            style: ElevatedButton.styleFrom(backgroundColor: const Color(0xFF00F2FE)),
            onPressed: () {
              Navigator.pop(ctx);
              context.read<KeychainService>().changePassword(
                oldPassword: oldPass,
                newPassword: newPass,
              );
            },
            child: const Text('Confirm & Change', style: TextStyle(color: Colors.black, fontWeight: FontWeight.bold)),
          ),
        ],
      ),
    );
  }

  void _showSnack(String msg, {bool isError = false}) {
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(
        content: Text(msg),
        backgroundColor: isError ? const Color(0xFFB71C1C) : const Color(0xFF1B4B2C),
      ),
    );
  }

  @override
  Widget build(BuildContext context) {
    final keychain = context.watch<KeychainService>();
    final isConnected = keychain.status == ConnectionStatus.connected;
    final isDark = keychain.isDarkMode;

    final bg = isDark ? const Color(0xFF0C1017) : const Color(0xFFF6F8FA);
    final cardBg = isDark ? const Color(0xFF151B23) : Colors.white;
    final borderColor = isDark ? const Color(0xFF2B3340) : const Color(0xFFD0D7DE);
    final textMuted = isDark ? const Color(0xFF8B949E) : const Color(0xFF656D76);
    final textPrimary = isDark ? Colors.white : const Color(0xFF1F2328);
    final accentColor = isDark ? const Color(0xFF00F2FE) : const Color(0xFF0969DA);

    // React to status changes
    if (keychain.passwordStatus == PasswordChangeStatus.success) {
      WidgetsBinding.instance.addPostFrameCallback((_) {
        _showSnack(keychain.passwordMessage);
        _oldPassCtrl.clear();
        _newPassCtrl.clear();
        _confirmPassCtrl.clear();
        keychain.resetPasswordStatus();
      });
    } else if (keychain.passwordStatus == PasswordChangeStatus.wrongOldPassword ||
               keychain.passwordStatus == PasswordChangeStatus.badNewPassword ||
               keychain.passwordStatus == PasswordChangeStatus.flashError) {
      WidgetsBinding.instance.addPostFrameCallback((_) {
        _showSnack(keychain.passwordMessage, isError: true);
        keychain.resetPasswordStatus();
      });
    }

    return Scaffold(
      backgroundColor: bg,
      appBar: AppBar(
        backgroundColor: cardBg,
        title: Text('Wi-Fi Security & Password', style: TextStyle(color: textPrimary, fontSize: 16, fontWeight: FontWeight.bold)),
      ),
      body: SingleChildScrollView(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            // SSID Info Card
            Container(
              padding: const EdgeInsets.all(14),
              decoration: BoxDecoration(
                color: cardBg,
                borderRadius: BorderRadius.circular(14),
                border: Border.all(color: borderColor),
              ),
              child: Row(
                children: [
                  Icon(Icons.wifi_lock, color: accentColor, size: 28),
                  const SizedBox(width: 12),
                  Expanded(
                    child: Column(
                      crossAxisAlignment: CrossAxisAlignment.start,
                      children: [
                        Text('Keychain Access Point', style: TextStyle(color: textPrimary, fontWeight: FontWeight.bold)),
                        Text('SSID: Robo-Keychain (WPA2-PSK)', style: TextStyle(color: textMuted, fontSize: 12)),
                      ],
                    ),
                  ),
                  Container(
                    padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 4),
                    decoration: BoxDecoration(
                      color: accentColor.withOpacity(0.15),
                      borderRadius: BorderRadius.circular(8),
                    ),
                    child: Text('2.4 GHz', style: TextStyle(color: accentColor, fontSize: 11, fontWeight: FontWeight.bold)),
                  ),
                ],
              ),
            ),
            const SizedBox(height: 18),

            // Form Inputs Card
            Container(
              padding: const EdgeInsets.all(16),
              decoration: BoxDecoration(
                color: cardBg,
                borderRadius: BorderRadius.circular(14),
                border: Border.all(color: borderColor),
              ),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    'TWO-FACTOR PASSWORD VERIFICATION',
                    style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: textMuted),
                  ),
                  const SizedBox(height: 14),

                  // Old Password
                  TextField(
                    controller: _oldPassCtrl,
                    obscureText: _obscureOld,
                    style: TextStyle(color: textPrimary),
                    decoration: InputDecoration(
                      labelText: 'Current / Old Password',
                      labelStyle: TextStyle(color: textMuted, fontSize: 13),
                      border: OutlineInputBorder(borderRadius: BorderRadius.circular(8)),
                      enabledBorder: OutlineInputBorder(
                        borderRadius: BorderRadius.circular(8),
                        borderSide: BorderSide(color: borderColor),
                      ),
                      suffixIcon: IconButton(
                        icon: Icon(_obscureOld ? Icons.visibility : Icons.visibility_off, color: textMuted),
                        onPressed: () => setState(() => _obscureOld = !_obscureOld),
                      ),
                    ),
                  ),
                  const SizedBox(height: 14),

                  // New Password
                  TextField(
                    controller: _newPassCtrl,
                    obscureText: _obscureNew,
                    maxLength: 63,
                    style: TextStyle(color: textPrimary),
                    decoration: InputDecoration(
                      labelText: 'New Password (8-63 characters)',
                      labelStyle: TextStyle(color: textMuted, fontSize: 13),
                      border: OutlineInputBorder(borderRadius: BorderRadius.circular(8)),
                      enabledBorder: OutlineInputBorder(
                        borderRadius: BorderRadius.circular(8),
                        borderSide: BorderSide(color: borderColor),
                      ),
                      suffixIcon: IconButton(
                        icon: Icon(_obscureNew ? Icons.visibility : Icons.visibility_off, color: textMuted),
                        onPressed: () => setState(() => _obscureNew = !_obscureNew),
                      ),
                    ),
                  ),
                  const SizedBox(height: 14),

                  // Confirm Password
                  TextField(
                    controller: _confirmPassCtrl,
                    obscureText: _obscureConfirm,
                    maxLength: 63,
                    style: TextStyle(color: textPrimary),
                    decoration: InputDecoration(
                      labelText: 'Confirm New Password',
                      labelStyle: TextStyle(color: textMuted, fontSize: 13),
                      border: OutlineInputBorder(borderRadius: BorderRadius.circular(8)),
                      enabledBorder: OutlineInputBorder(
                        borderRadius: BorderRadius.circular(8),
                        borderSide: BorderSide(color: borderColor),
                      ),
                      suffixIcon: IconButton(
                        icon: Icon(_obscureConfirm ? Icons.visibility : Icons.visibility_off, color: textMuted),
                        onPressed: () => setState(() => _obscureConfirm = !_obscureConfirm),
                      ),
                    ),
                  ),
                  const SizedBox(height: 10),

                  // Submit Button
                  ElevatedButton.icon(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: const Color(0xFF00F2FE),
                      foregroundColor: Colors.black,
                      padding: const EdgeInsets.symmetric(vertical: 14),
                      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                    ),
                    icon: const Icon(Icons.security, size: 20),
                    label: const Center(
                      child: Text(
                        'Verify & Change Password',
                        style: TextStyle(fontWeight: FontWeight.bold, fontSize: 15),
                      ),
                    ),
                    onPressed: isConnected ? () => _submitChange(cardBg, textPrimary, textMuted) : null,
                  ),
                ],
              ),
            ),
            const SizedBox(height: 16),

            // Emergency Password Reset Note
            Container(
              padding: const EdgeInsets.all(12),
              decoration: BoxDecoration(
                color: isDark ? const Color(0xFF1E2837) : const Color(0xFFDEF5FF),
                borderRadius: BorderRadius.circular(10),
                border: Border.all(color: isDark ? const Color(0xFF2E4057) : const Color(0xFFB6E3FF)),
              ),
              child: Row(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Icon(Icons.info_outline, color: accentColor, size: 20),
                  const SizedBox(width: 10),
                  Expanded(
                    child: Text(
                      'Forgot password? Hold the touch sensor while powering on for 3 seconds to restore default password (12345678).',
                      style: TextStyle(color: isDark ? const Color(0xFFE2E8F0) : const Color(0xFF054A78), fontSize: 12),
                    ),
                  ),
                ],
              ),
            ),
          ],
        ),
      ),
    );
  }
}
