import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/keychain_service.dart';
import 'media_screen.dart';
import 'draw_screen.dart';
import 'text_screen.dart';
import 'clock_screen.dart';
import 'wifi_screen.dart';

class DashboardScreen extends StatelessWidget {
  const DashboardScreen({super.key});

  @override
  Widget build(BuildContext context) {
    final keychain = context.watch<KeychainService>();
    final isConnected = keychain.status == ConnectionStatus.connected;
    final isConnecting = keychain.status == ConnectionStatus.connecting;
    final isDark = keychain.isDarkMode;

    final cardBg = isDark ? const Color(0xFF151B23) : Colors.white;
    final borderColor = isDark ? const Color(0xFF2B3340) : const Color(0xFFD0D7DE);
    final textMuted = isDark ? const Color(0xFF8B949E) : const Color(0xFF656D76);

    return Scaffold(
      appBar: AppBar(
        title: Row(
          children: [
            Image.asset(
              'assets/robot_logo.png',
              width: 32,
              height: 24,
              fit: BoxFit.contain,
              errorBuilder: (_, __, ___) => const Text('🤖 '),
            ),
            const SizedBox(width: 8),
            Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  'Robo Keychain Hub',
                  style: TextStyle(
                    fontSize: 16,
                    fontWeight: FontWeight.bold,
                    color: isDark ? Colors.white : const Color(0xFF1F2328),
                  ),
                ),
                Text(
                  isConnected ? 'ESP32-C3 Online (192.168.4.1)' : 'Offline - Join Keychain Wi-Fi',
                  style: TextStyle(
                    fontSize: 10,
                    color: isConnected ? const Color(0xFF3FB950) : textMuted,
                  ),
                ),
              ],
            ),
          ],
        ),
        actions: [
          // Theme Toggle Button
          IconButton(
            tooltip: isDark ? 'Switch to Light Mode' : 'Switch to Dark Mode',
            icon: Icon(
              isDark ? Icons.light_mode_outlined : Icons.dark_mode_outlined,
              color: isDark ? const Color(0xFF00F2FE) : const Color(0xFF0969DA),
            ),
            onPressed: () => keychain.toggleTheme(),
          ),
          // Connection Toggle
          IconButton(
            tooltip: isConnected ? 'Disconnect' : 'Connect',
            icon: Icon(
              isConnected ? Icons.wifi : Icons.wifi_off,
              color: isConnected ? const Color(0xFF3FB950) : textMuted,
            ),
            onPressed: () {
              if (isConnected) {
                keychain.disconnect();
              } else {
                keychain.connect();
              }
            },
          ),
        ],
      ),
      body: SingleChildScrollView(
        padding: const EdgeInsets.all(16.0),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            // Status Banner Card
            _buildConnectionCard(context, keychain, isConnected, isConnecting, cardBg, borderColor, textMuted),
            const SizedBox(height: 16),

            // OLED Simulated Hardware Display (Featuring new Robot Logo)
            _buildOledHardwareFrame(context, keychain, isDark),
            const SizedBox(height: 20),

            // Navigation Grid Header
            Row(
              mainAxisAlignment: MainAxisAlignment.spaceBetween,
              children: [
                Text(
                  'CONTROLS & APPS',
                  style: TextStyle(
                    fontSize: 12,
                    fontWeight: FontWeight.bold,
                    letterSpacing: 1.1,
                    color: textMuted,
                  ),
                ),
                InkWell(
                  onTap: () => keychain.setClockFormat(!keychain.is24Hour),
                  borderRadius: BorderRadius.circular(12),
                  child: Container(
                    padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 3),
                    decoration: BoxDecoration(
                      color: isDark ? const Color(0xFF21262D) : const Color(0xFFEAEEF2),
                      borderRadius: BorderRadius.circular(12),
                      border: Border.all(color: borderColor),
                    ),
                    child: Text(
                      keychain.is24Hour ? '24-Hour Format' : '12-Hour (AM/PM)',
                      style: TextStyle(
                        fontSize: 10,
                        fontWeight: FontWeight.bold,
                        color: isDark ? const Color(0xFF00F2FE) : const Color(0xFF0969DA),
                      ),
                    ),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 10),

            GridView.count(
              shrinkWrap: true,
              physics: const NeverScrollableScrollPhysics(),
              crossAxisCount: 2,
              crossAxisSpacing: 12,
              mainAxisSpacing: 12,
              childAspectRatio: 1.15,
              children: [
                _buildActionTile(
                  context,
                  title: 'Media Studio',
                  subtitle: 'Video, Photos & GIFs',
                  icon: Icons.movie_creation_outlined,
                  color: const Color(0xFF00F2FE),
                  cardBg: cardBg,
                  borderColor: borderColor,
                  onTap: () => Navigator.push(
                    context,
                    MaterialPageRoute(builder: (_) => const MediaScreen()),
                  ),
                ),
                _buildActionTile(
                  context,
                  title: 'Live Draw Pad',
                  subtitle: 'Finger Sketch & Mirror',
                  icon: Icons.draw_outlined,
                  color: const Color(0xFFFF7B72),
                  cardBg: cardBg,
                  borderColor: borderColor,
                  onTap: () => Navigator.push(
                    context,
                    MaterialPageRoute(builder: (_) => const DrawScreen()),
                  ),
                ),
                _buildActionTile(
                  context,
                  title: 'Live OLED Text',
                  subtitle: 'Real-time Typography',
                  icon: Icons.text_fields_outlined,
                  color: const Color(0xFF4FACFE),
                  cardBg: cardBg,
                  borderColor: borderColor,
                  onTap: () => Navigator.push(
                    context,
                    MaterialPageRoute(builder: (_) => const TextScreen()),
                  ),
                ),
                _buildActionTile(
                  context,
                  title: 'RTC Clock',
                  subtitle: keychain.is24Hour ? '24H Format' : '12H (AM/PM)',
                  icon: Icons.access_time_outlined,
                  color: const Color(0xFF56D364),
                  cardBg: cardBg,
                  borderColor: borderColor,
                  onTap: () => Navigator.push(
                    context,
                    MaterialPageRoute(builder: (_) => const ClockScreen()),
                  ),
                ),
                _buildActionTile(
                  context,
                  title: 'Wi-Fi Password',
                  subtitle: 'Verified Change',
                  icon: Icons.lock_outline,
                  color: const Color(0xFFF0883E),
                  cardBg: cardBg,
                  borderColor: borderColor,
                  onTap: () => Navigator.push(
                    context,
                    MaterialPageRoute(builder: (_) => const WifiScreen()),
                  ),
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }

  Widget _buildConnectionCard(
    BuildContext context,
    KeychainService keychain,
    bool isConnected,
    bool isConnecting,
    Color cardBg,
    Color borderColor,
    Color textMuted,
  ) {
    return Container(
      padding: const EdgeInsets.all(14),
      decoration: BoxDecoration(
        color: cardBg,
        borderRadius: BorderRadius.circular(14),
        border: Border.all(color: borderColor),
        boxShadow: [
          BoxShadow(
            color: Colors.black.withOpacity(0.05),
            blurRadius: 8,
            offset: const Offset(0, 2),
          ),
        ],
      ),
      child: Row(
        children: [
          Container(
            width: 12,
            height: 12,
            decoration: BoxDecoration(
              shape: BoxShape.circle,
              color: isConnected
                  ? const Color(0xFF3FB950)
                  : (isConnecting ? const Color(0xFFD29922) : const Color(0xFFF85149)),
              boxShadow: [
                if (isConnected)
                  const BoxShadow(color: Color(0xFF3FB950), blurRadius: 8, spreadRadius: 1),
              ],
            ),
          ),
          const SizedBox(width: 12),
          Expanded(
            child: Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  isConnected
                      ? 'Connected to Keychain'
                      : (isConnecting ? 'Connecting...' : 'Disconnected'),
                  style: const TextStyle(fontWeight: FontWeight.bold, fontSize: 14),
                ),
                Text(
                  isConnected
                      ? 'IP: 192.168.4.1 • Port 81'
                      : 'Connect your phone to "Robo-Keychain" Wi-Fi',
                  style: TextStyle(color: textMuted, fontSize: 12),
                ),
              ],
            ),
          ),
          ElevatedButton(
            style: ElevatedButton.styleFrom(
              backgroundColor: isConnected ? const Color(0xFF21262D) : const Color(0xFF00F2FE),
              foregroundColor: isConnected ? Colors.white : Colors.black,
              padding: const EdgeInsets.symmetric(horizontal: 14, vertical: 8),
              shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
            ),
            onPressed: isConnecting
                ? null
                : () {
                    if (isConnected) {
                      keychain.disconnect();
                    } else {
                      keychain.connect();
                    }
                  },
            child: Text(
              isConnected ? 'Disconnect' : 'Connect',
              style: const TextStyle(fontWeight: FontWeight.bold, fontSize: 12),
            ),
          ),
        ],
      ),
    );
  }

  Widget _buildOledHardwareFrame(BuildContext context, KeychainService keychain, bool isDark) {
    return Container(
      padding: const EdgeInsets.all(16),
      decoration: BoxDecoration(
        color: const Color(0xFF1C2430),
        borderRadius: BorderRadius.circular(18),
        border: Border.all(color: const Color(0xFF384355), width: 1.5),
        boxShadow: const [
          BoxShadow(color: Colors.black54, blurRadius: 16, offset: Offset(0, 6)),
        ],
      ),
      child: Column(
        children: [
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Container(
                width: 8,
                height: 8,
                decoration: const BoxDecoration(
                  shape: BoxShape.circle,
                  color: Color(0xFF566275),
                ),
              ),
              const Text(
                '0.96" OLED • SSD1306 128×64',
                style: TextStyle(
                  fontFamily: 'monospace',
                  fontSize: 11,
                  fontWeight: FontWeight.w600,
                  color: Color(0xFF8B949E),
                ),
              ),
              Container(
                width: 8,
                height: 8,
                decoration: const BoxDecoration(
                  shape: BoxShape.circle,
                  color: Color(0xFF566275),
                ),
              ),
            ],
          ),
          const SizedBox(height: 10),

          // Glass Bezel with New Robot Logo
          Container(
            width: double.infinity,
            height: 130,
            decoration: BoxDecoration(
              color: Colors.black,
              borderRadius: BorderRadius.circular(10),
              border: Border.all(color: const Color(0xFF263242)),
              boxShadow: const [
                BoxShadow(color: Color(0x3300F2FE), blurRadius: 12, spreadRadius: -2),
              ],
            ),
            child: Center(
              child: Column(
                mainAxisAlignment: MainAxisAlignment.center,
                children: [
                  Image.asset(
                    'assets/robot_logo.png',
                    width: 70,
                    height: 52,
                    fit: BoxFit.contain,
                    errorBuilder: (_, __, ___) => const Text('🤖', style: TextStyle(fontSize: 32)),
                  ),
                  const SizedBox(height: 6),
                  Text(
                    keychain.status == ConnectionStatus.connected
                        ? 'KeyChain Ready'
                        : 'Awaiting Wi-Fi Link',
                    style: const TextStyle(
                      color: Color(0xFF00F2FE),
                      fontFamily: 'monospace',
                      fontSize: 12,
                      letterSpacing: 1.2,
                    ),
                  ),
                ],
              ),
            ),
          ),
          const SizedBox(height: 10),

          // OLED status stats
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Text(
                'Frames: ${keychain.framesSent}',
                style: const TextStyle(color: Color(0xFF8B949E), fontSize: 11, fontFamily: 'monospace'),
              ),
              Text(
                'Stream: ${keychain.currentFps} FPS',
                style: const TextStyle(color: Color(0xFF00F2FE), fontSize: 11, fontFamily: 'monospace'),
              ),
              Text(
                keychain.is24Hour ? 'Clock: 24H' : 'Clock: 12H',
                style: const TextStyle(color: Color(0xFF8B949E), fontSize: 11, fontFamily: 'monospace'),
              ),
            ],
          ),
        ],
      ),
    );
  }

  Widget _buildActionTile(
    BuildContext context, {
    required String title,
    required String subtitle,
    required IconData icon,
    required Color color,
    required Color cardBg,
    required Color borderColor,
    required VoidCallback onTap,
  }) {
    return InkWell(
      onTap: onTap,
      borderRadius: BorderRadius.circular(14),
      child: Container(
        padding: const EdgeInsets.all(14),
        decoration: BoxDecoration(
          color: cardBg,
          borderRadius: BorderRadius.circular(14),
          border: Border.all(color: borderColor),
          boxShadow: [
            BoxShadow(
              color: Colors.black.withOpacity(0.04),
              blurRadius: 6,
              offset: const Offset(0, 2),
            ),
          ],
        ),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.start,
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Container(
              padding: const EdgeInsets.all(8),
              decoration: BoxDecoration(
                color: color.withOpacity(0.12),
                borderRadius: BorderRadius.circular(10),
              ),
              child: Icon(icon, color: color, size: 24),
            ),
            Column(
              crossAxisAlignment: CrossAxisAlignment.start,
              children: [
                Text(
                  title,
                  style: const TextStyle(fontWeight: FontWeight.bold, fontSize: 14),
                ),
                const SizedBox(height: 2),
                Text(
                  subtitle,
                  style: const TextStyle(fontSize: 11, color: Colors.grey),
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }
}
