import 'dart:typed_data';
import 'package:flutter/material.dart';
import 'package:image_picker/image_picker.dart';
import 'package:image/image.dart' as img;
import 'package:provider/provider.dart';
import '../services/image_processor.dart';
import '../services/keychain_service.dart';

class MediaScreen extends StatefulWidget {
  const MediaScreen({super.key});

  @override
  State<MediaScreen> createState() => _MediaScreenState();
}

class _MediaScreenState extends State<MediaScreen> {
  final ImagePicker _picker = ImagePicker();
  img.Image? _loadedImage;
  List<img.Image>? _gifFrames;
  Uint8List? _processedOledBuffer;

  DitherMethod _method = DitherMethod.auto;
  FitMode _fit = FitMode.crop;
  double _zoom = 1.0;
  double _panX = 0.0;
  double _panY = 0.0;
  int _rotation = 0;
  int _brightness = 0;
  bool _invert = false;
  bool _sharpen = true;
  int _threshold = 128;
  int _sensitivity = 12;
  int _fps = 12;
  bool _isProcessing = false;

  Future<void> _pickMedia(ImageSource source) async {
    final XFile? file = await _picker.pickImage(source: source);
    if (file == null) return;

    setState(() => _isProcessing = true);
    final bytes = await file.readAsBytes();

    // Check if GIF
    if (file.name.toLowerCase().endsWith('.gif')) {
      final anim = img.decodeGif(bytes);
      if (anim != null && anim.numFrames > 1) {
        _gifFrames = anim.frames;
        _loadedImage = anim.frames.first;
      } else {
        _gifFrames = null;
        _loadedImage = img.decodeImage(bytes);
      }
    } else {
      _gifFrames = null;
      _loadedImage = img.decodeImage(bytes);
    }

    _reprocess();
  }

  void _reprocess() {
    if (_loadedImage == null) {
      setState(() => _isProcessing = false);
      return;
    }
    setState(() => _isProcessing = true);

    final buf = ImageProcessor.processToOledBuffer(
      _loadedImage!,
      method: _method,
      fit: _fit,
      zoom: _zoom,
      panX: _panX,
      panY: _panY,
      rotationDegrees: _rotation,
      brightness: _brightness,
      invert: _invert,
      sharpen: _sharpen,
      threshold: _threshold,
      textSensitivity: _sensitivity,
    );

    setState(() {
      _processedOledBuffer = buf;
      _isProcessing = false;
    });
  }

  void _sendToOled() {
    if (_processedOledBuffer == null) return;
    final keychain = context.read<KeychainService>();

    if (_gifFrames != null && _gifFrames!.isNotEmpty) {
      // Process all GIF frames into 1024-byte OLED buffers
      final List<Uint8List> streamFrames = [];
      for (final f in _gifFrames!) {
        streamFrames.add(ImageProcessor.processToOledBuffer(
          f,
          method: _method,
          fit: _fit,
          zoom: _zoom,
          panX: _panX,
          panY: _panY,
          rotationDegrees: _rotation,
          brightness: _brightness,
          invert: _invert,
          sharpen: _sharpen,
        ));
      }
      keychain.startFrameStream(streamFrames, _fps);
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(content: Text('Streaming animated GIF to OLED...')),
      );
    } else {
      keychain.sendStaticImage(_processedOledBuffer!);
      ScaffoldMessenger.of(context).showSnackBar(
        const SnackBar(content: Text('Static image displayed on OLED.')),
      );
    }
  }

  @override
  Widget build(BuildContext context) {
    final keychain = context.watch<KeychainService>();
    final isConnected = keychain.status == ConnectionStatus.connected;

    return Scaffold(
      backgroundColor: const Color(0xFF0C1017),
      appBar: AppBar(
        backgroundColor: const Color(0xFF151B23),
        title: const Text('Media & Image Studio', style: TextStyle(color: Colors.white, fontSize: 16)),
      ),
      body: SingleChildScrollView(
        padding: const EdgeInsets.all(16),
        child: Column(
          crossAxisAlignment: CrossAxisAlignment.stretch,
          children: [
            // Simulated 128x64 OLED Bezel Canvas
            Container(
              padding: const EdgeInsets.all(14),
              decoration: BoxDecoration(
                color: const Color(0xFF161E28),
                borderRadius: BorderRadius.circular(16),
                border: Border.all(color: const Color(0xFF2C394B)),
              ),
              child: Column(
                children: [
                  Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      const Text(
                        'OLED 128×64 BITMAP PREVIEW',
                        style: TextStyle(
                          fontFamily: 'monospace',
                          fontSize: 11,
                          fontWeight: FontWeight.bold,
                          color: Color(0xFF8B949E),
                        ),
                      ),
                      if (_isProcessing)
                        const SizedBox(
                          width: 14,
                          height: 14,
                          child: CircularProgressIndicator(strokeWidth: 2, color: Color(0xFF00F2FE)),
                        ),
                    ],
                  ),
                  const SizedBox(height: 10),

                  // OLED Pixel Matrix Renderer
                  Container(
                    width: double.infinity,
                    height: 128,
                    decoration: BoxDecoration(
                      color: Colors.black,
                      borderRadius: BorderRadius.circular(8),
                      border: Border.all(color: const Color(0xFF233040)),
                      boxShadow: const [
                        BoxShadow(color: Color(0x3300F2FE), blurRadius: 10),
                      ],
                    ),
                    child: _processedOledBuffer != null
                        ? CustomPaint(
                            painter: OledBitmapPainter(_processedOledBuffer!),
                          )
                        : const Center(
                            child: Text(
                              'Pick an image or GIF to preview',
                              style: TextStyle(color: Color(0xFF8B949E), fontSize: 12),
                            ),
                          ),
                  ),
                  const SizedBox(height: 8),

                  Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      Text(
                        _gifFrames != null
                            ? 'GIF: ${_gifFrames!.length} frames'
                            : (_loadedImage != null
                                ? 'Image: ${_loadedImage!.width}×${_loadedImage!.height}'
                                : 'No media loaded'),
                        style: const TextStyle(color: Color(0xFF8B949E), fontSize: 11, fontFamily: 'monospace'),
                      ),
                      Text(
                        'Format: 1024 Bytes',
                        style: const TextStyle(color: Color(0xFF00F2FE), fontSize: 11, fontFamily: 'monospace'),
                      ),
                    ],
                  ),
                ],
              ),
            ),
            const SizedBox(height: 14),

            // Media Picker Buttons
            Row(
              children: [
                Expanded(
                  child: ElevatedButton.icon(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: const Color(0xFF21262D),
                      foregroundColor: Colors.white,
                      padding: const EdgeInsets.symmetric(vertical: 12),
                    ),
                    icon: const Icon(Icons.photo_library, size: 18),
                    label: const Text('Pick Image/GIF'),
                    onPressed: () => _pickMedia(ImageSource.gallery),
                  ),
                ),
                const SizedBox(width: 8),
                Expanded(
                  child: ElevatedButton.icon(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: const Color(0xFF21262D),
                      foregroundColor: Colors.white,
                      padding: const EdgeInsets.symmetric(vertical: 12),
                    ),
                    icon: const Icon(Icons.camera_alt, size: 18),
                    label: const Text('Camera'),
                    onPressed: () => _pickMedia(ImageSource.camera),
                  ),
                ),
              ],
            ),
            const SizedBox(height: 12),

            // Send to Keychain Button
            ElevatedButton.icon(
              style: ElevatedButton.styleFrom(
                backgroundColor: const Color(0xFF00F2FE),
                foregroundColor: Colors.black,
                padding: const EdgeInsets.symmetric(vertical: 14),
                shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
              ),
              icon: const Icon(Icons.send_to_mobile, size: 20),
              label: Text(
                _gifFrames != null ? 'Stream Animated GIF to OLED' : 'Send Image to OLED',
                style: const TextStyle(fontWeight: FontWeight.bold, fontSize: 15),
              ),
              onPressed: (isConnected && _processedOledBuffer != null) ? _sendToOled : null,
            ),
            const SizedBox(height: 16),

            // Controls & Tuning Panel
            _buildTuningSection(),
          ],
        ),
      ),
    );
  }

  Widget _buildTuningSection() {
    return Container(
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
            'IMAGE TUNING & DITHERING',
            style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: Color(0xFF8B949E)),
          ),
          const SizedBox(height: 12),

          // Dither Method Dropdown
          DropdownButtonFormField<DitherMethod>(
            value: _method,
            dropdownColor: const Color(0xFF1C2430),
            decoration: const InputDecoration(
              labelText: 'Conversion Algorithm',
              labelStyle: TextStyle(color: Color(0xFF8B949E), fontSize: 13),
              border: OutlineInputBorder(),
              contentPadding: EdgeInsets.symmetric(horizontal: 12, vertical: 8),
            ),
            items: const [
              DropdownMenuItem(value: DitherMethod.auto, child: Text('Auto (Smart Detection)')),
              DropdownMenuItem(value: DitherMethod.bayer, child: Text('Ordered Dots (Bayer 8x8)')),
              DropdownMenuItem(value: DitherMethod.floydSteinberg, child: Text('Floyd-Steinberg')),
              DropdownMenuItem(value: DitherMethod.atkinson, child: Text('Atkinson (Sharp Photos)')),
              DropdownMenuItem(value: DitherMethod.adaptive, child: Text('Adaptive (Text/Doc)')),
              DropdownMenuItem(value: DitherMethod.threshold, child: Text('Fixed Threshold')),
            ],
            onChanged: (val) {
              if (val != null) {
                _method = val;
                _reprocess();
              }
            },
          ),
          const SizedBox(height: 12),

          // Fit Mode Dropdown
          DropdownButtonFormField<FitMode>(
            value: _fit,
            dropdownColor: const Color(0xFF1C2430),
            decoration: const InputDecoration(
              labelText: 'Fit & Scale Mode',
              labelStyle: TextStyle(color: Color(0xFF8B949E), fontSize: 13),
              border: OutlineInputBorder(),
              contentPadding: EdgeInsets.symmetric(horizontal: 12, vertical: 8),
            ),
            items: const [
              DropdownMenuItem(value: FitMode.crop, child: Text('Fill Screen (Crop Edges)')),
              DropdownMenuItem(value: FitMode.letterbox, child: Text('Fit Whole (Black Bars)')),
              DropdownMenuItem(value: FitMode.stretch, child: Text('Stretch to 128x64')),
            ],
            onChanged: (val) {
              if (val != null) {
                _fit = val;
                _reprocess();
              }
            },
          ),
          const SizedBox(height: 14),

          // Brightness Slider
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              const Text('Brightness', style: TextStyle(color: Color(0xFF8B949E), fontSize: 13)),
              Text('$_brightness', style: const TextStyle(color: Color(0xFF00F2FE), fontWeight: FontWeight.bold)),
            ],
          ),
          Slider(
            min: -100,
            max: 100,
            value: _brightness.toDouble(),
            activeColor: const Color(0xFF00F2FE),
            onChanged: (val) {
              setState(() => _brightness = val.round());
            },
            onChangeEnd: (_) => _reprocess(),
          ),

          // Zoom Slider
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              const Text('Digital Zoom', style: TextStyle(color: Color(0xFF8B949E), fontSize: 13)),
              Text('${_zoom.toStringAsFixed(1)}x', style: const TextStyle(color: Color(0xFF00F2FE), fontWeight: FontWeight.bold)),
            ],
          ),
          Slider(
            min: 1.0,
            max: 4.0,
            value: _zoom,
            activeColor: const Color(0xFF00F2FE),
            onChanged: (val) {
              setState(() => _zoom = val);
            },
            onChangeEnd: (_) => _reprocess(),
          ),

          // Toggles: Invert & Sharpen & Rotate
          Row(
            children: [
              Expanded(
                child: CheckboxListTile(
                  contentPadding: EdgeInsets.zero,
                  title: const Text('Invert', style: TextStyle(fontSize: 13, color: Colors.white)),
                  value: _invert,
                  activeColor: const Color(0xFF00F2FE),
                  onChanged: (val) {
                    setState(() => _invert = val ?? false);
                    _reprocess();
                  },
                ),
              ),
              Expanded(
                child: CheckboxListTile(
                  contentPadding: EdgeInsets.zero,
                  title: const Text('Sharpen', style: TextStyle(fontSize: 13, color: Colors.white)),
                  value: _sharpen,
                  activeColor: const Color(0xFF00F2FE),
                  onChanged: (val) {
                    setState(() => _sharpen = val ?? true);
                    _reprocess();
                  },
                ),
              ),
            ],
          ),

          // Rotate button
          ElevatedButton.icon(
            style: ElevatedButton.styleFrom(
              backgroundColor: const Color(0xFF21262D),
              foregroundColor: Colors.white,
            ),
            icon: const Icon(Icons.rotate_right, size: 18),
            label: Text('Rotate: $_rotation°'),
            onPressed: () {
              setState(() => _rotation = (_rotation + 90) % 360);
              _reprocess();
            },
          ),
        ],
      ),
    );
  }
}

class OledBitmapPainter extends CustomPainter {
  final Uint8List buffer;
  OledBitmapPainter(this.buffer);

  @override
  void paint(Canvas canvas, Size size) {
    const int w = 128;
    const int h = 64;
    final double pixelW = size.width / w;
    final double pixelH = size.height / h;

    final paintOn = Paint()
      ..color = const Color(0xFF00F2FE)
      ..style = PaintingStyle.fill;

    // Buffer has 8 pages (each 8 vertical pixels), 128 bytes per page
    for (int y = 0; y < h; y++) {
      final int page = y >> 3;
      final int bit = y & 7;
      for (int x = 0; x < w; x++) {
        final byte = buffer[page * w + x];
        final bool isOn = (byte & (1 << bit)) != 0;
        if (isOn) {
          canvas.drawRect(
            Rect.fromLTWH(x * pixelW, y * pixelH, pixelW * 0.9, pixelH * 0.9),
            paintOn,
          );
        }
      }
    }
  }

  @override
  bool shouldRepaint(covariant OledBitmapPainter oldDelegate) => oldDelegate.buffer != buffer;
}
