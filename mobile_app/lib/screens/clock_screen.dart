import 'package:flutter/material.dart';
import 'package:intl/intl.dart';
import 'package:provider/provider.dart';
import '../services/keychain_service.dart';

class ClockScreen extends StatefulWidget {
  const ClockScreen({super.key});

  @override
  State<ClockScreen> createState() => _ClockScreenState();
}

class _ClockScreenState extends State<ClockScreen> {
  DateTime _selectedDate = DateTime.now();
  TimeOfDay _selectedTime = TimeOfDay.now();

  Future<void> _pickDateTime() async {
    final pickedDate = await showDatePicker(
      context: context,
      initialDate: _selectedDate,
      firstDate: DateTime(2000),
      lastDate: DateTime(2099),
    );
    if (pickedDate == null) return;

    if (!mounted) return;
    final pickedTime = await showTimePicker(
      context: context,
      initialTime: _selectedTime,
    );
    if (pickedTime == null) return;

    setState(() {
      _selectedDate = pickedDate;
      _selectedTime = pickedTime;
    });
  }

  void _sendCustomTime() {
    final dt = DateTime(
      _selectedDate.year,
      _selectedDate.month,
      _selectedDate.day,
      _selectedTime.hour,
      _selectedTime.minute,
    );
    context.read<KeychainService>().setCustomTime(dt);
    ScaffoldMessenger.of(context).showSnackBar(
      SnackBar(content: Text('Custom time sent: ${DateFormat('yyyy-MM-dd HH:mm:ss').format(dt)}')),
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

    return Scaffold(
      backgroundColor: bg,
      appBar: AppBar(
        backgroundColor: cardBg,
        title: Text(
          'RTC Clock & Time Format',
          style: TextStyle(color: textPrimary, fontSize: 16, fontWeight: FontWeight.bold),
        ),
      ),
      body: SingleChildScrollView(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            // Prominent Digital Clock Readout
            Container(
              padding: const EdgeInsets.symmetric(vertical: 24, horizontal: 16),
              decoration: BoxDecoration(
                color: Colors.black,
                borderRadius: BorderRadius.circular(16),
                border: Border.all(color: const Color(0xFF233040), width: 1.5),
                boxShadow: const [
                  BoxShadow(color: Color(0x3300F2FE), blurRadius: 12),
                ],
              ),
              child: Column(
                children: [
                  const Text(
                    'KEYCHAIN RTC TIME',
                    style: TextStyle(
                      color: Color(0xFF8B949E),
                      fontFamily: 'monospace',
                      fontSize: 11,
                      letterSpacing: 1.2,
                    ),
                  ),
                  const SizedBox(height: 8),
                  Text(
                    keychain.rtcTime,
                    textAlign: TextAlign.center,
                    style: const TextStyle(
                      fontFamily: 'monospace',
                      fontSize: 26,
                      fontWeight: FontWeight.bold,
                      color: Color(0xFF00F2FE),
                      letterSpacing: 2,
                    ),
                  ),
                  const SizedBox(height: 8),
                  Container(
                    padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 4),
                    decoration: BoxDecoration(
                      color: keychain.rtcUnset ? const Color(0x33D29922) : const Color(0x333FB950),
                      borderRadius: BorderRadius.circular(12),
                    ),
                    child: Text(
                      keychain.rtcUnset
                          ? '⚠️ Oscillator Reset / Time Unset'
                          : (keychain.rtcPresent ? '✓ DS3231 Synchronized' : 'Hardware Not Detected'),
                      style: TextStyle(
                        fontSize: 11,
                        color: keychain.rtcUnset ? const Color(0xFFD29922) : const Color(0xFF3FB950),
                        fontWeight: FontWeight.w600,
                      ),
                    ),
                  ),
                ],
              ),
            ),
            const SizedBox(height: 16),

            // 12-Hour vs 24-Hour Format Switcher Card
            Container(
              padding: const EdgeInsets.all(16),
              decoration: BoxDecoration(
                color: cardBg,
                borderRadius: BorderRadius.circular(14),
                border: Border.all(color: borderColor),
                boxShadow: [
                  BoxShadow(color: Colors.black.withOpacity(0.04), blurRadius: 6, offset: const Offset(0, 2)),
                ],
              ),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      Text(
                        'CLOCK DISPLAY FORMAT',
                        style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: textMuted),
                      ),
                      Container(
                        padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
                        decoration: BoxDecoration(
                          color: accentColor.withOpacity(0.12),
                          borderRadius: BorderRadius.circular(8),
                        ),
                        child: Text(
                          keychain.is24Hour ? 'Active: 24-Hour' : 'Active: 12-Hour (AM/PM)',
                          style: TextStyle(fontSize: 11, fontWeight: FontWeight.bold, color: accentColor),
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 12),
                  Row(
                    children: [
                      Expanded(
                        child: OutlinedButton.icon(
                          style: OutlinedButton.styleFrom(
                            backgroundColor: !keychain.is24Hour
                                ? accentColor.withOpacity(0.15)
                                : Colors.transparent,
                            side: BorderSide(
                              color: !keychain.is24Hour ? accentColor : borderColor,
                              width: !keychain.is24Hour ? 2 : 1,
                            ),
                            padding: const EdgeInsets.symmetric(vertical: 12),
                            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                          ),
                          icon: Icon(
                            Icons.schedule,
                            size: 18,
                            color: !keychain.is24Hour ? accentColor : textMuted,
                          ),
                          label: Text(
                            '12-Hour (AM/PM)',
                            style: TextStyle(
                              color: !keychain.is24Hour ? textPrimary : textMuted,
                              fontWeight: !keychain.is24Hour ? FontWeight.bold : FontWeight.normal,
                            ),
                          ),
                          onPressed: () {
                            keychain.setClockFormat(false);
                            ScaffoldMessenger.of(context).showSnackBar(
                              const SnackBar(content: Text('Switched to 12-Hour Clock (AM/PM)')),
                            );
                          },
                        ),
                      ),
                      const SizedBox(width: 10),
                      Expanded(
                        child: OutlinedButton.icon(
                          style: OutlinedButton.styleFrom(
                            backgroundColor: keychain.is24Hour
                                ? accentColor.withOpacity(0.15)
                                : Colors.transparent,
                            side: BorderSide(
                              color: keychain.is24Hour ? accentColor : borderColor,
                              width: keychain.is24Hour ? 2 : 1,
                            ),
                            padding: const EdgeInsets.symmetric(vertical: 12),
                            shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                          ),
                          icon: Icon(
                            Icons.access_time_filled,
                            size: 18,
                            color: keychain.is24Hour ? accentColor : textMuted,
                          ),
                          label: Text(
                            '24-Hour Clock',
                            style: TextStyle(
                              color: keychain.is24Hour ? textPrimary : textMuted,
                              fontWeight: keychain.is24Hour ? FontWeight.bold : FontWeight.normal,
                            ),
                          ),
                          onPressed: () {
                            keychain.setClockFormat(true);
                            ScaffoldMessenger.of(context).showSnackBar(
                              const SnackBar(content: Text('Switched to 24-Hour Clock')),
                            );
                          },
                        ),
                      ),
                    ],
                  ),
                ],
              ),
            ),
            const SizedBox(height: 16),

            // One-tap Sync Phone Time
            ElevatedButton.icon(
              style: ElevatedButton.styleFrom(
                backgroundColor: const Color(0xFF00F2FE),
                foregroundColor: Colors.black,
                padding: const EdgeInsets.symmetric(vertical: 14),
                shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
              ),
              icon: const Icon(Icons.sync, size: 20),
              label: const Text(
                'Sync Keychain with Phone Time',
                style: TextStyle(fontWeight: FontWeight.bold, fontSize: 14),
              ),
              onPressed: isConnected
                  ? () {
                      keychain.syncPhoneTime();
                      ScaffoldMessenger.of(context).showSnackBar(
                        const SnackBar(content: Text('Local phone time sent to DS3231 RTC.')),
                      );
                    }
                  : null,
            ),
            const SizedBox(height: 16),

            // Manual Time Picker Card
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
                    'MANUAL DATE & TIME OVERRIDE',
                    style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: textMuted),
                  ),
                  const SizedBox(height: 12),
                  ListTile(
                    contentPadding: EdgeInsets.zero,
                    title: Text('Target Date & Time', style: TextStyle(color: textPrimary, fontSize: 14)),
                    subtitle: Text(
                      '${DateFormat('yyyy-MM-dd').format(_selectedDate)}  ${_selectedTime.format(context)}',
                      style: TextStyle(color: accentColor, fontFamily: 'monospace', fontWeight: FontWeight.bold),
                    ),
                    trailing: ElevatedButton(
                      style: ElevatedButton.styleFrom(
                        backgroundColor: cardBg,
                        foregroundColor: textPrimary,
                        side: BorderSide(color: borderColor),
                      ),
                      onPressed: _pickDateTime,
                      child: const Text('Change'),
                    ),
                  ),
                  const SizedBox(height: 10),
                  ElevatedButton(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: cardBg,
                      foregroundColor: textPrimary,
                      side: BorderSide(color: borderColor),
                      padding: const EdgeInsets.symmetric(vertical: 12),
                      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(8)),
                    ),
                    onPressed: isConnected ? _sendCustomTime : null,
                    child: const Center(child: Text('Set Custom Time on Keychain')),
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
