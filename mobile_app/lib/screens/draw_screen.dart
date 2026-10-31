import 'dart:math';
import 'dart:typed_data';
import 'package:flutter/material.dart';
import 'package:provider/provider.dart';
import '../services/keychain_service.dart';

class DrawScreen extends StatefulWidget {
  const DrawScreen({super.key});

  @override
  State<DrawScreen> createState() => _DrawScreenState();
}

class _DrawScreenState extends State<DrawScreen> {
  static const int oledW = 128;
  static const int oledH = 64;

  // 128x64 monochrome pixel buffer: 1 = pixel ON (cyan/white), 0 = pixel OFF (black)
  final Uint8List _pixelMatrix = Uint8List(oledW * oledH);

  int _penSize = 2; // 1 to 8 px
  bool _liveMirror = true;

  int? _lastX;
  int? _lastY;
  final List<String> _pendingCmds = [];

  void _clearCanvas() {
    setState(() {
      _pixelMatrix.fillRange(0, _pixelMatrix.length, 0);
    });
    final keychain = context.read<KeychainService>();
    if (keychain.status == ConnectionStatus.connected) {
      keychain.sendText('CLR');
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(content: Text('Draw pad & OLED cleared.')),
      );
    }
  }

  void _setPixel(int x, int y, int val) {
    if (x >= 0 && x < oledW && y >= 0 && y < oledH) {
      _pixelMatrix[y * oledW + x] = val;
    }
  }

  void _drawDotOnMatrix(int cx, int cy, int size) {
    final int r = size ~/ 2;
    if (r <= 0) {
      _setPixel(cx, cy, 1);
      return;
    }
    for (int dy = -r; dy <= r; dy++) {
      for (int dx = -r; dx <= r; dx++) {
        if (dx * dx + dy * dy <= r * r) {
          _setPixel(cx + dx, cy + dy, 1);
        }
      }
    }
  }

  void _drawLineOnMatrix(int x0, int y0, int x1, int y1, int size) {
    int dx = (x1 - x0).abs();
    int dy = -(y1 - y0).abs();
    int sx = x0 < x1 ? 1 : -1;
    int sy = y0 < y1 ? 1 : -1;
    int err = dx + dy;

    int curX = x0;
    int curY = y0;

    while (true) {
      _drawDotOnMatrix(curX, curY, size);
      if (curX == x1 && curY == y1) break;
      int e2 = 2 * err;
      if (e2 >= dy) {
        err += dy;
        curX += sx;
      }
      if (e2 <= dx) {
        err += dx;
        curY += sy;
      }
    }
  }

  void _onPointerDown(Offset localPos, Size boxSize) {
    final pt = _transformPoint(localPos, boxSize);
    if (pt == null) return;

    _lastX = pt.dx.round();
    _lastY = pt.dy.round();

    setState(() {
      _drawDotOnMatrix(_lastX!, _lastY!, _penSize);
    });

    if (_liveMirror) {
      _sendBatch('P,$_lastX,$_lastY,$_penSize');
    }
  }

  void _onPointerMove(Offset localPos, Size boxSize) {
    final pt = _transformPoint(localPos, boxSize);
    if (pt == null || _lastX == null || _lastY == null) return;

    final curX = pt.dx.round();
    final curY = pt.dy.round();

    if (curX == _lastX && curY == _lastY) return;

    setState(() {
      _drawLineOnMatrix(_lastX!, _lastY!, curX, curY, _penSize);
    });

    if (_liveMirror) {
      _sendBatch('L,$_lastX,$_lastY,$curX,$curY,$_penSize');
    }

    _lastX = curX;
    _lastY = curY;
  }

  void _onPointerUp() {
    _lastX = null;
    _lastY = null;
    _flushBatch();
  }

  Offset? _transformPoint(Offset localPos, Size boxSize) {
    if (boxSize.width <= 0 || boxSize.height <= 0) return null;
    double x = (localPos.dx / boxSize.width) * oledW;
    double y = (localPos.dy / boxSize.height) * oledH;
    x = x.clamp(0.0, (oledW - 1).toDouble());
    y = y.clamp(0.0, (oledH - 1).toDouble());
    return Offset(x, y);
  }

  void _sendBatch(String cmd) {
    final keychain = context.read<KeychainService>();
    if (keychain.status != ConnectionStatus.connected) return;
    _pendingCmds.add(cmd);
    if (_pendingCmds.length >= 3) {
      _flushBatch();
    }
  }

  void _flushBatch() {
    if (_pendingCmds.isEmpty) return;
    final keychain = context.read<KeychainService>();
    if (keychain.status == ConnectionStatus.connected) {
      keychain.sendText(_pendingCmds.join(';'));
    }
    _pendingCmds.clear();
  }

  // Packs 128x64 matrix into standard 1024-byte SSD1306 page buffer
  Uint8List _packOledBuffer() {
    final buf = Uint8List(1024);
    for (int y = 0; y < oledH; y++) {
      final int page = y >> 3;
      final int bit = y & 7;
      for (int x = 0; x < oledW; x++) {
        if (_pixelMatrix[y * oledW + x] != 0) {
          buf[page * oledW + x] |= (1 << bit);
        }
      }
    }
    return buf;
  }

  void _sendFullToOled() {
    final keychain = context.read<KeychainService>();
    if (keychain.status != ConnectionStatus.connected) {
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(content: Text('Not connected to Keychain Wi-Fi.')),
      );
      return;
    }

    final buf = _packOledBuffer();
    keychain.sendStaticImage(buf);
    ScaffoldMessenger.of(context).showSnackBar(
      const SnackBar(content: Text('Canvas frame displayed on OLED.')),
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
          'Live OLED Draw Pad',
          style: TextStyle(color: textPrimary, fontSize: 16, fontWeight: FontWeight.bold),
        ),
      ),
      body: SingleChildScrollView(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            // Simulated 128x64 OLED Drawing Bezel
            Container(
              padding: const EdgeInsets.all(14),
              decoration: BoxDecoration(
                color: isDark ? const Color(0xFF161E28) : Colors.white,
                borderRadius: BorderRadius.circular(16),
                border: Border.all(color: borderColor),
                boxShadow: [
                  BoxShadow(color: Colors.black.withOpacity(0.06), blurRadius: 8, offset: const Offset(0, 2)),
                ],
              ),
              child: Column(
                children: [
                  Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      Text(
                        'DRAW-PAD SSD1306 • 128×64',
                        style: TextStyle(
                          fontFamily: 'monospace',
                          fontSize: 11,
                          fontWeight: FontWeight.bold,
                          color: textMuted,
                        ),
                      ),
                      Container(
                        padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 3),
                        decoration: BoxDecoration(
                          color: accentColor.withOpacity(0.15),
                          borderRadius: BorderRadius.circular(10),
                        ),
                        child: Text(
                          _liveMirror ? '● Live Mirror Active' : '○ Standby',
                          style: TextStyle(
                            fontFamily: 'monospace',
                            fontSize: 10,
                            fontWeight: FontWeight.bold,
                            color: accentColor,
                          ),
                        ),
                      ),
                    ],
                  ),
                  const SizedBox(height: 10),

                  // OLED Interactive Touch Canvas
                  LayoutBuilder(
                    builder: (context, constraints) {
                      final canvasWidth = constraints.maxWidth;
                      final canvasHeight = canvasWidth / 2.0; // 128:64 = 2:1 aspect ratio

                      return Container(
                        width: canvasWidth,
                        height: canvasHeight,
                        decoration: BoxDecoration(
                          color: Colors.black,
                          borderRadius: BorderRadius.circular(8),
                          border: Border.all(color: const Color(0xFF233040), width: 1.5),
                          boxShadow: const [
                            BoxShadow(color: Color(0x3300F2FE), blurRadius: 10),
                          ],
                        ),
                        child: ClipRRect(
                          borderRadius: BorderRadius.circular(6),
                          child: GestureDetector(
                            onPanStart: (details) => _onPointerDown(details.localPosition, Size(canvasWidth, canvasHeight)),
                            onPanUpdate: (details) => _onPointerMove(details.localPosition, Size(canvasWidth, canvasHeight)),
                            onPanEnd: (_) => _onPointerUp(),
                            onPanCancel: () => _onPointerUp(),
                            child: CustomPaint(
                              painter: _DrawPadPainter(_pixelMatrix),
                              size: Size(canvasWidth, canvasHeight),
                            ),
                          ),
                        ),
                      );
                    },
                  ),
                  const SizedBox(height: 10),

                  Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      Text(
                        'Touch or drag to draw with finger',
                        style: TextStyle(color: textMuted, fontSize: 11),
                      ),
                      Text(
                        'Pen: ${_penSize}px',
                        style: TextStyle(color: accentColor, fontSize: 11, fontFamily: 'monospace', fontWeight: FontWeight.bold),
                      ),
                    ],
                  ),
                ],
              ),
            ),
            const SizedBox(height: 16),

            // Controls Card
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
                    'DRAWING CONTROLS',
                    style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: textMuted),
                  ),
                  const SizedBox(height: 12),

                  // Pen Size Slider
                  Row(
                    children: [
                      Text('Pen Size', style: TextStyle(color: textPrimary, fontSize: 13, fontWeight: FontWeight.w600)),
                      const Spacer(),
                      Container(
                        width: max(8.0, _penSize * 3.0),
                        height: max(8.0, _penSize * 3.0),
                        decoration: BoxDecoration(
                          color: accentColor,
                          shape: BoxShape.circle,
                        ),
                      ),
                      const SizedBox(width: 8),
                      Text('${_penSize}px', style: TextStyle(color: accentColor, fontWeight: FontWeight.bold, fontFamily: 'monospace')),
                    ],
                  ),
                  Slider(
                    min: 1,
                    max: 8,
                    divisions: 7,
                    value: _penSize.toDouble(),
                    activeColor: accentColor,
                    onChanged: (val) {
                      setState(() => _penSize = val.round());
                    },
                  ),
                  const SizedBox(height: 8),

                  // Live Mirror Toggle
                  SwitchListTile(
                    contentPadding: EdgeInsets.zero,
                    title: Text('Live OLED Mirror', style: TextStyle(color: textPrimary, fontSize: 14)),
                    subtitle: Text('Stream strokes in real-time as your finger moves', style: TextStyle(color: textMuted, fontSize: 12)),
                    value: _liveMirror,
                    activeColor: accentColor,
                    onChanged: (val) {
                      setState(() => _liveMirror = val);
                    },
                  ),
                ],
              ),
            ),
            const SizedBox(height: 16),

            // Action Buttons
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
                    icon: const Icon(Icons.send_to_mobile, size: 20),
                    label: const Text('Show on OLED', style: TextStyle(fontWeight: FontWeight.bold, fontSize: 14)),
                    onPressed: isConnected ? _sendFullToOled : null,
                  ),
                ),
                const SizedBox(width: 10),
                ElevatedButton.icon(
                  style: ElevatedButton.styleFrom(
                    backgroundColor: const Color(0xFFB71C1C),
                    foregroundColor: Colors.white,
                    padding: const EdgeInsets.symmetric(vertical: 14, horizontal: 16),
                    shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
                  ),
                  icon: const Icon(Icons.clear, size: 18),
                  label: const Text('Clear', style: TextStyle(fontWeight: FontWeight.bold)),
                  onPressed: _clearCanvas,
                ),
              ],
            ),
          ],
        ),
      ),
    );
  }
}

class _DrawPadPainter extends CustomPainter {
  final Uint8List pixelMatrix;
  _DrawPadPainter(this.pixelMatrix);

  @override
  void paint(Canvas canvas, Size size) {
    const int w = 128;
    const int h = 64;
    final double pixelW = size.width / w;
    final double pixelH = size.height / h;

    final paintOn = Paint()
      ..color = const Color(0xFF00F2FE)
      ..style = PaintingStyle.fill;

    for (int y = 0; y < h; y++) {
      for (int x = 0; x < w; x++) {
        if (pixelMatrix[y * w + x] != 0) {
          canvas.drawRect(
            Rect.fromLTWH(x * pixelW, y * pixelH, pixelW * 0.95, pixelH * 0.95),
            paintOn,
          );
        }
      }
    }
  }

  @override
  bool shouldRepaint(covariant _DrawPadPainter oldDelegate) => true;
}
