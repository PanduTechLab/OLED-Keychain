import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/keychain_service.dart';

class TextScreen extends StatefulWidget {
  const TextScreen({super.key});

  @override
  State<TextScreen> createState() => _TextScreenState();
}

class _TextScreenState extends State<TextScreen> {
  final TextEditingController _ctrl = TextEditingController();
  int _fontSize = 1; // 1: Small, 2: Med, 3: Large

  final Map<int, FontSpec> _specs = {
    1: FontSpec(cols: 21, rows: 6, maxChars: 126, name: 'Small (21x6)'),
    2: FontSpec(cols: 18, rows: 4, maxChars: 72, name: 'Medium (18x4)'),
    3: FontSpec(cols: 12, rows: 3, maxChars: 36, name: 'Large (12x3)'),
  };

  String _cleanText(String s) {
    return s.replaceAll(RegExp(r'[^\x20-\x7E\n]'), '?');
  }

  List<String> _layoutText(String text, int cols, int rows) {
    final List<String> lines = [];
    final paras = text.split('\n');

    for (final p in paras) {
      String cur = '';
      final words = p.split(' ').where((w) => w.isNotEmpty).toList();
      for (var word in words) {
        while (word.length > cols) {
          if (cur.isNotEmpty) {
            lines.add(cur);
            cur = '';
          }
          lines.add(word.substring(0, cols));
          word = word.substring(cols);
        }
        if (cur.isEmpty) {
          cur = word;
        } else if (cur.length + 1 + word.length <= cols) {
          cur += ' $word';
        } else {
          lines.add(cur);
          cur = word;
        }
      }
      lines.add(cur);
    }
    return lines.take(rows).toList();
  }

  void _sendTextToOled() {
    final keychain = context.read<KeychainService>();
    final cleaned = _cleanText(_ctrl.text);
    keychain.sendLiveText(_fontSize, cleaned);
    ScaffoldMessenger.of(context).showSnackBar(
      const SnackBar(content: Text('Transmitted to OLED screen.')),
    );
  }

  void _clearText() {
    _ctrl.clear();
    final keychain = context.read<KeychainService>();
    keychain.sendLiveText(_fontSize, '');
    setState(() {});
  }

  @override
  Widget build(BuildContext context) {
    final spec = _specs[_fontSize]!;
    final cleaned = _cleanText(_ctrl.text);
    final wrappedLines = _layoutText(cleaned, spec.cols, spec.rows);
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
        title: Text('Live OLED Text', style: TextStyle(color: textPrimary, fontSize: 16, fontWeight: FontWeight.bold)),
      ),
      body: SingleChildScrollView(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            // Typographic Size Selector
            Container(
              padding: const EdgeInsets.all(14),
              decoration: BoxDecoration(
                color: cardBg,
                borderRadius: BorderRadius.circular(14),
                border: Border.all(color: borderColor),
              ),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Text(
                    'FONT SIZE SELECTION',
                    style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: textMuted),
                  ),
                  const SizedBox(height: 10),
                  Row(
                    children: [1, 2, 3].map((sz) {
                      final isSelected = _fontSize == sz;
                      return Expanded(
                        child: Padding(
                          padding: const EdgeInsets.symmetric(horizontal: 4.0),
                          child: ChoiceChip(
                            label: Text(_specs[sz]!.name.split(' ')[0]),
                            selected: isSelected,
                            selectedColor: accentColor,
                            backgroundColor: isDark ? const Color(0xFF21262D) : const Color(0xFFEAEEF2),
                            labelStyle: TextStyle(
                              color: isSelected ? Colors.black : textPrimary,
                              fontWeight: FontWeight.bold,
                              fontSize: 12,
                            ),
                            onSelected: (_) {
                              setState(() => _fontSize = sz);
                            },
                          ),
                        ),
                      );
                    }).toList(),
                  ),
                ],
              ),
            ),
            const SizedBox(height: 16),

            // Text Input
            TextField(
              controller: _ctrl,
              maxLines: 4,
              maxLength: spec.maxChars,
              style: TextStyle(color: textPrimary, fontSize: 15),
              decoration: InputDecoration(
                filled: true,
                fillColor: cardBg,
                hintText: 'Type your message to display on the OLED keychain...',
                hintStyle: TextStyle(color: textMuted, fontSize: 13),
                border: OutlineInputBorder(
                  borderRadius: BorderRadius.circular(12),
                  borderSide: BorderSide(color: borderColor),
                ),
                enabledBorder: OutlineInputBorder(
                  borderRadius: BorderRadius.circular(12),
                  borderSide: BorderSide(color: borderColor),
                ),
                focusedBorder: OutlineInputBorder(
                  borderRadius: BorderRadius.circular(12),
                  borderSide: BorderSide(color: accentColor),
                ),
              ),
              onChanged: (_) => setState(() {}),
            ),
            const SizedBox(height: 12),

            // OLED Pixel Simulation Box (always dark screen to simulate real OLED hardware)
            Container(
              padding: const EdgeInsets.all(14),
              decoration: BoxDecoration(
                color: Colors.black,
                borderRadius: BorderRadius.circular(14),
                border: Border.all(color: const Color(0xFF2B3340), width: 1.5),
                boxShadow: const [
                  BoxShadow(color: Color(0x3300F2FE), blurRadius: 10),
                ],
              ),
              child: Column(
                crossAxisAlignment: CrossAxisAlignment.start,
                children: [
                  Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      const Text(
                        'OLED LIVE PREVIEW',
                        style: TextStyle(
                          color: Color(0xFF8B949E),
                          fontSize: 11,
                          fontFamily: 'monospace',
                          fontWeight: FontWeight.bold,
                        ),
                      ),
                      Text(
                        '${spec.cols}×${spec.rows}',
                        style: const TextStyle(
                          color: Color(0xFF00F2FE),
                          fontSize: 11,
                          fontFamily: 'monospace',
                        ),
                      ),
                    ],
                  ),
                  const Divider(color: Color(0xFF263242)),
                  Container(
                    width: double.infinity,
                    constraints: const BoxConstraints(minHeight: 80),
                    alignment: Alignment.center,
                    child: Text(
                      wrappedLines.join('\n'),
                      textAlign: TextAlign.center,
                      style: TextStyle(
                        color: const Color(0xFF00F2FE),
                        fontFamily: 'monospace',
                        fontSize: _fontSize == 1 ? 14 : (_fontSize == 2 ? 16 : 20),
                        fontWeight: FontWeight.w600,
                        letterSpacing: 1.2,
                        height: 1.4,
                      ),
                    ),
                  ),
                ],
              ),
            ),
            const SizedBox(height: 16),

            // Actions
            Row(
              children: [
                Expanded(
                  child: ElevatedButton.icon(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: const Color(0xFF00F2FE),
                      foregroundColor: Colors.black,
                      padding: const EdgeInsets.symmetric(vertical: 14),
                      shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                    ),
                    icon: const Icon(Icons.send, size: 18),
                    label: const Text('Show on OLED', style: TextStyle(fontWeight: FontWeight.bold)),
                    onPressed: isConnected ? _sendTextToOled : null,
                  ),
                ),
                const SizedBox(width: 10),
                ElevatedButton.icon(
                  style: ElevatedButton.styleFrom(
                    backgroundColor: cardBg,
                    foregroundColor: textPrimary,
                    side: BorderSide(color: borderColor),
                    padding: const EdgeInsets.symmetric(vertical: 14, horizontal: 16),
                    shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                  ),
                  icon: const Icon(Icons.clear, size: 18),
                  label: const Text('Clear'),
                  onPressed: _clearText,
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }
}

class FontSpec {
  final int cols;
  final int rows;
  final int maxChars;
  final String name;
  FontSpec({required this.cols, required this.rows, required this.maxChars, required this.name});
}
