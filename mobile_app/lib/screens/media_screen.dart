import 'dart:typed_data';
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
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
  static const MethodChannel _videoChannel = MethodChannel('com.pandutechlab.oledkeychain/video');

  final ImagePicker _picker = ImagePicker();
  img.Image? _loadedImage;
  List<img.Image>? _animFrames; // Stores frames from GIF or extracted from Video
  String _mediaType = 'none'; // 'image', 'gif', 'video'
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
  int _fps = 10;
  bool _isProcessing = false;
  String _processingStatus = '';

  Future<void> _pickImage(ImageSource source) async {
    try {
      final XFile? file = await _picker.pickImage(source: source);
      if (file == null) return;

      setState(() {
        _isProcessing = true;
        _processingStatus = 'Decoding media...';
      });

      final bytes = await file.readAsBytes();

      if (file.name.toLowerCase().endsWith('.gif')) {
        final anim = img.decodeGif(bytes);
        if (anim != null && anim.numFrames > 1) {
          _animFrames = anim.frames;
          _loadedImage = anim.frames.first;
          _mediaType = 'gif';
        } else {
          _animFrames = null;
          _loadedImage = img.decodeImage(bytes);
          _mediaType = 'image';
        }
      } else {
        _animFrames = null;
        _loadedImage = img.decodeImage(bytes);
        _mediaType = 'image';
      }

      _reprocess();
    } catch (e) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text('Failed to load image: $e')),
      );
    } finally {
      setState(() => _isProcessing = false);
    }
  }

  Future<void> _pickVideo() async {
    try {
      final XFile? file = await _picker.pickVideo(
        source: ImageSource.gallery,
        maxDuration: const Duration(seconds: 45),
      );
      if (file == null) return;

      setState(() {
        _isProcessing = true;
        _processingStatus = 'Extracting video frames...';
      });

      // Call native Android hardware decoder via MethodChannel
      final List<dynamic>? rawFrames = await _videoChannel.invokeMethod('extractFrames', {
        'path': file.path,
        'fps': _fps,
        'maxSec': 25,
      });

      if (rawFrames == null || rawFrames.isEmpty) {
        throw Exception('No frames could be extracted from video');
      }

      final List<img.Image> decoded = [];
      for (final raw in rawFrames) {
        final decodedFrame = img.decodeImage(raw as Uint8List);
        if (decodedFrame != null) {
          decoded.add(decodedFrame);
        }
      }

      if (decoded.isEmpty) {
        throw Exception('Frame conversion failed');
      }

      setState(() {
        _animFrames = decoded;
        _loadedImage = decoded.first;
        _mediaType = 'video';
      });

      _reprocess();

      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text('Video processed: ${decoded.length} frames ready for OLED')),
      );
    } catch (e) {
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text('Video import notice: $e')),
      );
    } finally {
      setState(() => _isProcessing = false);
    }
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

    if (_animFrames != null && _animFrames!.isNotEmpty) {
      // Process all frames into 1024-byte OLED buffers
      final List<Uint8List> streamFrames = [];
      for (final f in _animFrames!) {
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
      final label = _mediaType == 'video' ? 'video' : 'animated GIF';
      ScaffoldMessenger.of(context).showSnackBar(
        SnackBar(content: Text('Streaming $label (${streamFrames.length} frames) to OLED @ ${_fps} FPS...')),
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
          'Media Studio (Video, Photo, GIF)',
          style: TextStyle(color: textPrimary, fontSize: 16, fontWeight: FontWeight.bold),
        ),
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
                color: isDark ? const Color(0xFF161E28) : const Color(0xFFFFFFFF),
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
                        'OLED 128×64 BITMAP PREVIEW',
                        style: TextStyle(
                          fontFamily: 'monospace',
                          fontSize: 11,
                          fontWeight: FontWeight.bold,
                          color: textMuted,
                        ),
                      ),
                      if (_isProcessing)
                        Row(
                          children: [
                            Text(
                              _processingStatus,
                              style: TextStyle(fontSize: 10, color: accentColor, fontFamily: 'monospace'),
                            ),
                            const SizedBox(width: 6),
                            SizedBox(
                              width: 14,
                              height: 14,
                              child: CircularProgressIndicator(strokeWidth: 2, color: accentColor),
                            ),
                          ],
                        ),
                    ],
                  ),
                  const SizedBox(height: 10),

                  // OLED Pixel Matrix Renderer (always dark screen to simulate real OLED hardware)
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
                        : Center(
                            child: Text(
                              'Pick a video, GIF, or image to preview',
                              style: TextStyle(color: textMuted, fontSize: 12),
                            ),
                          ),
                  ),
                  const SizedBox(height: 8),

                  Row(
                    mainAxisAlignment: MainAxisAlignment.spaceBetween,
                    children: [
                      Text(
                        _animFrames != null
                            ? '${_mediaType.toUpperCase()}: ${_animFrames!.length} frames'
                            : (_loadedImage != null
                                ? 'Image: ${_loadedImage!.width}×${_loadedImage!.height}'
                                : 'No media loaded'),
                        style: TextStyle(color: textMuted, fontSize: 11, fontFamily: 'monospace'),
                      ),
                      Text(
                        'Buffer: 1024 Bytes / Frame',
                        style: TextStyle(color: accentColor, fontSize: 11, fontFamily: 'monospace'),
                      ),
                    ],
                  ),
                ],
              ),
            ),
            const SizedBox(height: 14),

            // Media Picker Row (Pick Image/GIF, Camera, Pick Video)
            Row(
              children: [
                Expanded(
                  child: ElevatedButton.icon(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: cardBg,
                      foregroundColor: textPrimary,
                      elevation: 1,
                      side: BorderSide(color: borderColor),
                      padding: const EdgeInsets.symmetric(vertical: 12),
                    ),
                    icon: const Icon(Icons.photo_library, size: 18),
                    label: const Text('Image / GIF', style: TextStyle(fontSize: 12)),
                    onPressed: () => _pickImage(ImageSource.gallery),
                  ),
                ),
                const SizedBox(width: 8),
                Expanded(
                  child: ElevatedButton.icon(
                    style: ElevatedButton.styleFrom(
                      backgroundColor: cardBg,
                      foregroundColor: textPrimary,
                      elevation: 1,
                      side: BorderSide(color: borderColor),
                      padding: const EdgeInsets.symmetric(vertical: 12),
                    ),
                    icon: const Icon(Icons.videocam, size: 18, color: Color(0xFF00F2FE)),
                    label: const Text('Pick Video', style: TextStyle(fontSize: 12)),
                    onPressed: _pickVideo,
                  ),
                ),
                const SizedBox(width: 8),
                IconButton(
                  style: IconButton.styleFrom(
                    backgroundColor: cardBg,
                    foregroundColor: textPrimary,
                    side: BorderSide(color: borderColor),
                  ),
                  tooltip: 'Camera',
                  icon: const Icon(Icons.camera_alt, size: 18),
                  onPressed: () => _pickImage(ImageSource.camera),
                ),
              ],
            ),
            const SizedBox(height: 12),

            // Send to Keychain Action Button
            ElevatedButton.icon(
              style: ElevatedButton.styleFrom(
                backgroundColor: const Color(0xFF00F2FE),
                foregroundColor: Colors.black,
                padding: const EdgeInsets.symmetric(vertical: 14),
                shape: RoundedRectangleBorder(borderRadius: BorderRadius.circular(10)),
              ),
              icon: const Icon(Icons.send_to_mobile, size: 20),
              label: Text(
                _animFrames != null
                    ? (_mediaType == 'video'
                        ? 'Stream Video to OLED (${_animFrames!.length} frames)'
                        : 'Stream Animated GIF to OLED')
                    : 'Send Image to OLED',
                style: const TextStyle(fontWeight: FontWeight.bold, fontSize: 14),
              ),
              onPressed: (isConnected && _processedOledBuffer != null) ? _sendToOled : null,
            ),
            const SizedBox(height: 16),

            // Tuning & Dithering Controls
            _buildTuningSection(cardBg, borderColor, textMuted, textPrimary, accentColor),
          ],
        ),
      ),
    );
  }

  Widget _buildTuningSection(Color cardBg, Color borderColor, Color textMuted, Color textPrimary, Color accentColor) {
    return Container(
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
            'IMAGE TUNING & HARDWARE DITHERING',
            style: TextStyle(fontSize: 12, fontWeight: FontWeight.bold, color: textMuted),
          ),
          const SizedBox(height: 12),

          // Dither Algorithm
          DropdownButtonFormField<DitherMethod>(
            value: _method,
            dropdownColor: cardBg,
            style: TextStyle(color: textPrimary, fontSize: 13),
            decoration: InputDecoration(
              labelText: 'Dithering Algorithm',
              labelStyle: TextStyle(color: textMuted, fontSize: 13),
              border: OutlineInputBorder(borderRadius: BorderRadius.circular(8)),
              contentPadding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
            ),
            items: const [
              DropdownMenuItem(value: DitherMethod.auto, child: Text('Auto (Smart Detection)')),
              DropdownMenuItem(value: DitherMethod.bayer, child: Text('Ordered Dots (Bayer 8x8)')),
              DropdownMenuItem(value: DitherMethod.floydSteinberg, child: Text('Floyd-Steinberg Error Diffusion')),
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

          // Fit Mode
          DropdownButtonFormField<FitMode>(
            value: _fit,
            dropdownColor: cardBg,
            style: TextStyle(color: textPrimary, fontSize: 13),
            decoration: InputDecoration(
              labelText: 'Fit & Scale Mode',
              labelStyle: TextStyle(color: textMuted, fontSize: 13),
              border: OutlineInputBorder(borderRadius: BorderRadius.circular(8)),
              contentPadding: const EdgeInsets.symmetric(horizontal: 12, vertical: 8),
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

          // Frame Rate (FPS) Slider for video/animation
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Text('Playback Speed (FPS)', style: TextStyle(color: textMuted, fontSize: 13)),
              Text('$_fps FPS', style: TextStyle(color: accentColor, fontWeight: FontWeight.bold)),
            ],
          ),
          Slider(
            min: 5,
            max: 20,
            divisions: 15,
            value: _fps.toDouble(),
            activeColor: accentColor,
            onChanged: (val) {
              setState(() => _fps = val.round());
            },
          ),
          const SizedBox(height: 6),

          // Brightness Slider
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Text('Brightness Adjustment', style: TextStyle(color: textMuted, fontSize: 13)),
              Text('$_brightness', style: TextStyle(color: accentColor, fontWeight: FontWeight.bold)),
            ],
          ),
          Slider(
            min: -100,
            max: 100,
            value: _brightness.toDouble(),
            activeColor: accentColor,
            onChanged: (val) {
              setState(() => _brightness = val.round());
            },
            onChangeEnd: (_) => _reprocess(),
          ),

          // Zoom Slider
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceBetween,
            children: [
              Text('Digital Zoom', style: TextStyle(color: textMuted, fontSize: 13)),
              Text('${_zoom.toStringAsFixed(1)}x', style: TextStyle(color: accentColor, fontWeight: FontWeight.bold)),
            ],
          ),
          Slider(
            min: 1.0,
            max: 4.0,
            value: _zoom,
            activeColor: accentColor,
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
                  title: Text('Invert', style: TextStyle(fontSize: 13, color: textPrimary)),
                  value: _invert,
                  activeColor: accentColor,
                  onChanged: (val) {
                    setState(() => _invert = val ?? false);
                    _reprocess();
                  },
                ),
              ),
              Expanded(
                child: CheckboxListTile(
                  contentPadding: EdgeInsets.zero,
                  title: Text('Sharpen', style: TextStyle(fontSize: 13, color: textPrimary)),
                  value: _sharpen,
                  activeColor: accentColor,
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
              backgroundColor: cardBg,
              foregroundColor: textPrimary,
              side: BorderSide(color: borderColor),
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
