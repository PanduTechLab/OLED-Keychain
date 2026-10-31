import 'dart:math' as math;
import 'dart:typed_data';
import 'package:image/image.dart' as img;

enum DitherMethod {
  auto,
  bayer,
  floydSteinberg,
  atkinson,
  adaptive,
  threshold,
}

enum FitMode {
  crop,      // Fill screen, crop edges
  letterbox, // Fit entire image, add black bars
  stretch,   // Stretch to 128x64
}

class ImageProcessor {
  static const int oledWidth = 128;
  static const int oledHeight = 64;
  static const int frameBytes = 1024; // 128 * 64 / 8

  // Bayer 8x8 matrix
  static const List<int> bayerMatrix8x8 = [
    0, 32,  8, 40,  2, 34, 10, 42,
    48, 16, 56, 24, 50, 18, 58, 26,
    12, 44,  4, 36, 14, 46,  6, 38,
    60, 28, 52, 20, 62, 30, 54, 22,
     3, 35, 11, 43,  1, 33,  9, 41,
    51, 19, 59, 27, 49, 17, 57, 25,
    15, 47,  7, 39, 13, 45,  5, 37,
    63, 31, 55, 23, 61, 29, 53, 21,
  ];

  /// Process image bytes and output a 1024-byte OLED bitmap buffer (SSD1306 8-page format).
  static Uint8List processToOledBuffer(
    img.Image src, {
    DitherMethod method = DitherMethod.auto,
    FitMode fit = FitMode.crop,
    double zoom = 1.0,
    double panX = 0.0, // -1.0 to 1.0
    double panY = 0.0, // -1.0 to 1.0
    int rotationDegrees = 0,
    int brightness = 0, // -100 to 100
    bool invert = false,
    bool sharpen = true,
    int threshold = 128,
    int textSensitivity = 12,
  }) {
    // 1. Rotation
    img.Image transformed = src;
    if (rotationDegrees % 360 == 90) {
      transformed = img.copyRotate(src, angle: 90);
    } else if (rotationDegrees % 360 == 180) {
      transformed = img.copyRotate(src, angle: 180);
    } else if (rotationDegrees % 360 == 270) {
      transformed = img.copyRotate(src, angle: 270);
    }

    // 2. Framing & Canvas Scaling
    final canvas = img.Image(width: oledWidth, height: oledHeight);
    img.fill(canvas, color: img.ColorRgb8(0, 0, 0));

    final double sw = transformed.width.toDouble();
    final double sh = transformed.height.toDouble();

    double kx, ky;
    if (fit == FitMode.crop) {
      final scale = math.max(oledWidth / sw, oledHeight / sh) * zoom;
      kx = ky = scale;
    } else if (fit == FitMode.letterbox) {
      final scale = math.min(oledWidth / sw, oledHeight / sh) * zoom;
      kx = ky = scale;
    } else {
      kx = (oledWidth / sw) * zoom;
      ky = (oledHeight / sh) * zoom;
    }

    final double scaledW = sw * kx;
    final double scaledH = sh * ky;

    final double maxOffsetX = math.max(0.0, (scaledW - oledWidth) / 2.0);
    final double maxOffsetY = math.max(0.0, (scaledH - oledHeight) / 2.0);

    final double ox = -panX * maxOffsetX;
    final double oy = -panY * maxOffsetY;

    final int dstX = ((oledWidth - scaledW) / 2.0 + ox).round();
    final int dstY = ((oledHeight - scaledH) / 2.0 + oy).round();

    // Scale and composite onto black canvas
    final scaled = img.copyResize(
      transformed,
      width: scaledW.round().clamp(1, 4096),
      height: scaledH.round().clamp(1, 4096),
      interpolation: img.Interpolation.linear,
    );

    img.compositeImage(
      canvas,
      scaled,
      dstX: dstX,
      dstY: dstY,
    );

    // 3. Extract Grayscale Luminance Float Buffer
    final Float32List gray = Float32List(oledWidth * oledHeight);
    for (int y = 0; y < oledHeight; y++) {
      for (int x = 0; x < oledWidth; x++) {
        final pixel = canvas.getPixel(x, y);
        // ITU-R BT.601 luminance
        final lum = 0.299 * pixel.r + 0.587 * pixel.g + 0.114 * pixel.b;
        gray[y * oledWidth + x] = lum;
      }
    }

    // 4. Tone Mapping (Contrast Stretching) & Brightness
    _toneMap(gray, brightness);

    // 5. Sharpening filter
    Float32List filtered = gray;
    if (sharpen) {
      filtered = _applySharpen(gray);
    }

    // 6. Select Dither Method
    DitherMethod activeMethod = method;
    if (activeMethod == DitherMethod.auto) {
      activeMethod = _looksLikeText(filtered) ? DitherMethod.adaptive : DitherMethod.floydSteinberg;
    }

    // 7. Dithering
    Uint8List binaryBits;
    switch (activeMethod) {
      case DitherMethod.bayer:
        binaryBits = _bayerDither(filtered);
        break;
      case DitherMethod.atkinson:
        binaryBits = _atkinsonDither(Float32List.fromList(filtered));
        break;
      case DitherMethod.adaptive:
        binaryBits = _adaptiveThreshold(filtered, textSensitivity);
        break;
      case DitherMethod.threshold:
        binaryBits = _fixedThreshold(filtered, threshold);
        break;
      case DitherMethod.floydSteinberg:
      default:
        binaryBits = _floydSteinbergDither(Float32List.fromList(filtered));
        break;
    }

    // 8. Pack 128x64 bits into 1024-byte OLED SSD1306/SH1106 8-page format
    final Uint8List oledBuffer = Uint8List(frameBytes);
    for (int y = 0; y < oledHeight; y++) {
      final int page = y >> 3; // y / 8
      final int bit = y & 7;   // y % 8
      for (int x = 0; x < oledWidth; x++) {
        bool on = binaryBits[y * oledWidth + x] == 1;
        if (invert) on = !on;
        if (on) {
          oledBuffer[page * oledWidth + x] |= (1 << bit);
        }
      }
    }

    return oledBuffer;
  }

  static void _toneMap(Float32List g, int brightness) {
    final hist = Uint32List(256);
    final n = g.length;
    for (int i = 0; i < n; i++) {
      hist[g[i].round().clamp(0, 255)]++;
    }

    int acc = 0;
    int lo = 0;
    for (int i = 0; i < 256; i++) {
      acc += hist[i];
      if (acc >= n * 0.01) { lo = i; break; }
    }

    acc = 0;
    int hi = 255;
    for (int i = 255; i >= 0; i--) {
      acc += hist[i];
      if (acc >= n * 0.01) { hi = i; break; }
    }

    if (hi - lo < 24) {
      final m = (hi + lo) / 2;
      lo = (m - 12).round();
      hi = (m + 12).round();
    }

    final range = hi - lo;
    for (int i = 0; i < n; i++) {
      final val = (g[i] - lo) * 255.0 / range + brightness;
      g[i] = val.clamp(0.0, 255.0);
    }
  }

  static Float32List _applySharpen(Float32List g) {
    final out = Float32List(g.length);
    for (int y = 0; y < oledHeight; y++) {
      for (int x = 0; x < oledWidth; x++) {
        final i = y * oledWidth + x;
        final cc = g[i];
        final u = g[y > 0 ? i - oledWidth : i];
        final d = g[y < oledHeight - 1 ? i + oledWidth : i];
        final l = g[x > 0 ? i - 1 : i];
        final r = g[x < oledWidth - 1 ? i + 1 : i];
        final val = cc + 1.2 * (cc - (u + d + l + r) / 4.0);
        out[i] = val.clamp(0.0, 255.0);
      }
    }
    return out;
  }

  static Uint8List _floydSteinbergDither(Float32List g) {
    final bits = Uint8List(oledWidth * oledHeight);
    for (int y = 0; y < oledHeight; y++) {
      for (int x = 0; x < oledWidth; x++) {
        final i = y * oledWidth + x;
        final oldVal = g[i];
        final newVal = oldVal < 128.0 ? 0.0 : 255.0;
        final err = oldVal - newVal;
        bits[i] = newVal > 0.0 ? 1 : 0;

        if (x + 1 < oledWidth) g[i + 1] += err * 7.0 / 16.0;
        if (y + 1 < oledHeight) {
          if (x > 0) g[i + oledWidth - 1] += err * 3.0 / 16.0;
          g[i + oledWidth] += err * 5.0 / 16.0;
          if (x + 1 < oledWidth) g[i + oledWidth + 1] += err * 1.0 / 16.0;
        }
      }
    }
    return bits;
  }

  static Uint8List _atkinsonDither(Float32List g) {
    final bits = Uint8List(oledWidth * oledHeight);
    for (int y = 0; y < oledHeight; y++) {
      for (int x = 0; x < oledWidth; x++) {
        final i = y * oledWidth + x;
        final oldVal = g[i];
        final newVal = oldVal < 128.0 ? 0.0 : 255.0;
        final err = (oldVal - newVal) / 8.0;
        bits[i] = newVal > 0.0 ? 1 : 0;

        if (x + 1 < oledWidth) g[i + 1] += err;
        if (x + 2 < oledWidth) g[i + 2] += err;
        if (y + 1 < oledHeight) {
          if (x > 0) g[i + oledWidth - 1] += err;
          g[i + oledWidth] += err;
          if (x + 1 < oledWidth) g[i + oledWidth + 1] += err;
        }
        if (y + 2 < oledHeight) g[i + 2 * oledWidth] += err;
      }
    }
    return bits;
  }

  static Uint8List _bayerDither(Float32List g) {
    final bits = Uint8List(oledWidth * oledHeight);
    for (int y = 0; y < oledHeight; y++) {
      for (int x = 0; x < oledWidth; x++) {
        final bayerVal = bayerMatrix8x8[(y & 7) * 8 + (x & 7)];
        final threshold = (bayerVal + 0.5) * 255.0 / 64.0;
        bits[y * oledWidth + x] = g[y * oledWidth + x] > threshold ? 1 : 0;
      }
    }
    return bits;
  }

  static Uint8List _adaptiveThreshold(Float32List g, int sensitivity) {
    final bits = Uint8List(oledWidth * oledHeight);
    const int r = 7;
    final int iw = oledWidth + 1;
    final Float64List ii = Float64List(iw * (oledHeight + 1));

    for (int y = 0; y < oledHeight; y++) {
      double rowSum = 0;
      for (int x = 0; x < oledWidth; x++) {
        rowSum += g[y * oledWidth + x];
        ii[(y + 1) * iw + x + 1] = ii[y * iw + x + 1] + rowSum;
      }
    }

    final double otsuThresh = _calcOtsu(g);

    for (int y = 0; y < oledHeight; y++) {
      for (int x = 0; x < oledWidth; x++) {
        final x0 = math.max(0, x - r);
        final x1 = math.min(oledWidth, x + r + 1);
        final y0 = math.max(0, y - r);
        final y1 = math.min(oledHeight, y + r + 1);

        final mean = (ii[y1 * iw + x1] - ii[y0 * iw + x1] - ii[y1 * iw + x0] + ii[y0 * iw + x0]) /
            ((x1 - x0) * (y1 - y0));
        final diff = g[y * oledWidth + x] - mean;

        if (diff > sensitivity) {
          bits[y * oledWidth + x] = 1;
        } else if (diff < -sensitivity) {
          bits[y * oledWidth + x] = 0;
        } else {
          bits[y * oledWidth + x] = g[y * oledWidth + x] > otsuThresh ? 1 : 0;
        }
      }
    }
    return bits;
  }

  static double _calcOtsu(Float32List g) {
    final hist = Uint32List(256);
    final n = g.length;
    double sum = 0;
    for (int i = 0; i < n; i++) {
      final v = g[i].round().clamp(0, 255);
      hist[v]++;
      sum += v;
    }

    double sB = 0, wB = 0, maxVar = 0;
    double bestThresh = 128;
    for (int t = 0; t < 256; t++) {
      wB += hist[t];
      if (wB == 0) continue;
      final wF = n - wB;
      if (wF == 0) break;
      sB += t * hist[t];
      final mB = sB / wB;
      final mF = (sum - sB) / wF;
      final betweenVar = wB * wF * (mB - mF) * (mB - mF);
      if (betweenVar > maxVar) {
        maxVar = betweenVar;
        bestThresh = t.toDouble();
      }
    }
    return bestThresh;
  }

  static Uint8List _fixedThreshold(Float32List g, int threshold) {
    final bits = Uint8List(oledWidth * oledHeight);
    for (int i = 0; i < g.length; i++) {
      bits[i] = g[i] > threshold ? 1 : 0;
    }
    return bits;
  }

  static bool _looksLikeText(Float32List g) {
    final hist = Uint32List(16);
    int maxBin = 0, maxCount = 0;
    for (int i = 0; i < g.length; i++) {
      final bin = (g[i].toInt() >> 4).clamp(0, 15);
      hist[bin]++;
      if (hist[bin] > maxCount) {
        maxCount = hist[bin];
        maxBin = bin;
      }
    }
    return (maxCount / g.length > 0.55) && (maxBin <= 2 || maxBin >= 13);
  }
}
