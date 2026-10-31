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

    return Scaffold(
      backgroundColor: const Color(0xFF0C1017),
      appBar: AppBar(
        backgroundColor: const Color(0xFF151B23),
        title: const Text('Real-Time Clock (DS3231)', style: TextStyle(color: Colors.white, fontSize: 16)),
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
                  const SizedBox(height: 6),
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
            const SizedBox(height: 20),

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
            const SizedBox(height: 20),

            // Manual Time Picker Card
            Container(
              padding: const EdgeInsets.all(16),
              decoration: BoxDecoration(
                color: const Color(0xFF151B23),
                borderRadius: BorderRadius.circular(14),
                border: Border.all(color: const Color(0xFF2B3340)),
              ),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  const Text(
                    'MANUAL DATE & TIME OVERRIDE',
                    style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: Color(0xFF8B949E)),
                  ),
                  const SizedBox(height: 12),
                  ListTile(
                    contentPadding: EdgeInsets.zero,
                    title: const Text('Target Date & Time', style: TextStyle(color: Colors.white, fontSize: 14)),
                    subtitle: Text(
                      '${DateFormat('yyyy-MM-dd').format(_selectedDate)}  ${_selectedTime.format(context)}',
                      style: const TextStyle(color: Color(0xFF00F2FE), fontFamily: 'monospace'),
                    ),
                    trailing: ElevatedButton(
                      style: ElevatedButton.styleFrom(
                        backgroundColor: const Color(0xFF21262D),
                        foregroundColor: Colors.white,
                      ),
                      onPressed: _pickDateTime,
                      child: const Text('Change'),
                    ),
                  ),
                  const SizedBox(height: 10),
                  ElevatedButton(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: const Color(0xFF21262D),
                      foregroundColor: Colors.white,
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
