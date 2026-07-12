import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:syntshader/models/visual_params.dart';

class WavesPainter extends CustomPainter {
  final double time;
  final VisualParams cc;
  final List<ActiveNote> activeNotes;
  final List<NoteTrigger> recentTriggers;
  final List<NoteTrigger> drumTriggers;
  final double bpm;

  WavesPainter({
    required this.time,
    required this.cc,
    required this.activeNotes,
    required this.recentTriggers,
    required this.drumTriggers,
    required this.bpm,
  });

  @override
  void paint(Canvas canvas, Size size) {
    final hue = cc.slider1 * 360.0;
    canvas.drawRect(
      Offset.zero & size,
      Paint()..color = HSLColor.fromAHSL((1.0).clamp(0.0, 1.0), hue % 360.0, (cc.slider2).clamp(0.0, 1.0), (0.06 + cc.slider4 * 0.1).clamp(0.0, 1.0)).toColor(),
    );

    final waveCount = (2.0 + cc.slider2 * 14.0).round();
    final speed = 1.0 + cc.slider3 * 4.0;
    final ampScale = 0.6 + cc.slider3 * 1.5;
    final zoom = 4.0 + cc.slider3 * 10.0;

    _horizontalWaves(canvas, size, waveCount, speed, ampScale, zoom);
    _verticalLines(canvas, size, waveCount, speed, ampScale, zoom);
    _noteMarkers(canvas, size);
    _drumSplashes(canvas, size);
    _triggerFlashes(canvas, size);
  }

  void _horizontalWaves(Canvas canvas, Size size, int count, double speed, double amp, double zoom) {
    final hue = cc.slider1 * 360.0;
    for (int w = 0; w < count; w++) {
      final yOff = (w / count - 0.5) * 0.3;
      final path = Path();
      var first = true;
      for (double x = 0; x <= size.width; x += 2) {
        final xNorm = x / size.width;
        final y = size.height * (0.4 + yOff +
            math.sin(xNorm * zoom + time * speed * (1.0 + w * 0.3)) * 0.08 * amp +
            math.sin(xNorm * zoom * 1.7 + time * speed * 0.7 * w) * 0.04 * amp);
        if (first) { path.moveTo(x, y); first = false; } else { path.lineTo(x, y); }
      }
      canvas.drawPath(
        path,
            Paint()
          ..color = HSLColor.fromAHSL(((0.3 + w * 0.1).clamp(0.0, 1.0)).clamp(0.0, 1.0), ((hue + w * 40) % 360.0), (0.7).clamp(0.0, 1.0), (0.6).clamp(0.0, 1.0)).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 1.5 + w * 0.3,
      );
    }
  }

  void _verticalLines(Canvas canvas, Size size, int count, double speed, double amp, double zoom) {
    final hue = cc.slider1 * 360.0;
    for (int i = 0; i < 6; i++) {
      final x = size.width * (0.1 + i * 0.16);
      for (double y = 0; y < size.height; y += 3) {
        final glow = (math.sin(y / size.height * zoom * 0.5 + time * speed * 0.5) * 0.5 + 0.5) *
            (math.sin(i * 1.5 + time * 0.3) * 0.5 + 0.5) * cc.slider4 * 0.15;
        if (glow < 0.01) continue;
        canvas.drawCircle(
          Offset(x + math.sin(y * 0.02 + time) * 3, y),
          2.5 * glow,
          Paint()..color = HSLColor.fromAHSL((glow).clamp(0.0, 1.0), (hue + i * 30) % 360.0, (0.7).clamp(0.0, 1.0), (0.5).clamp(0.0, 1.0)).toColor(),
        );
      }
    }
  }

  void _noteMarkers(Canvas canvas, Size size) {
    for (final n in activeNotes) {
      final x = size.width * (0.1 + n.normalizedPitch * 0.8);
      final a = (n.velocity * 0.5 * cc.slider4).clamp(0.0, 1.0);
      final h = (cc.slider1 * 360.0 + n.normalizedPitch * 180.0) % 360.0;
      canvas.drawLine(
        Offset(x, 0), Offset(x, size.height),
        Paint()
          ..color = HSLColor.fromAHSL((a).clamp(0.0, 1.0), h % 360.0, (0.8).clamp(0.0, 1.0), (0.5).clamp(0.0, 1.0)).toColor()
          ..strokeWidth = 3.0 * n.velocity * cc.slider4,
      );
    }
  }

  void _triggerFlashes(Canvas canvas, Size size) {
    for (final t in recentTriggers) {
      if (t.age > 1.5) continue;
      final decay = (1.0 - t.age / 1.5).clamp(0.0, 1.0);
      final x = size.width * (0.1 + t.normalizedPitch * 0.8);
      final a = (decay * 0.5 * cc.slider4).clamp(0.0, 1.0);
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 120.0) % 360.0;
      canvas.drawCircle(
        Offset(x, size.height / 2),
        decay * 60.0 * cc.slider3,
        Paint()..color = HSLColor.fromAHSL((a).clamp(0.0, 1.0), h % 360.0, (0.95).clamp(0.0, 1.0), (0.8).clamp(0.0, 1.0)).toColor(),
      );
    }
  }

  void _drumSplashes(Canvas canvas, Size size) {
    for (final t in drumTriggers) {
      if (t.age > 1.0) continue;
      final decay = (1.0 - t.age / 1.0).clamp(0.0, 1.0);
      final x = size.width * (0.1 + t.normalizedPitch * 0.8);
      final y = size.height * (0.2 + t.velocity * 0.6);
      final r = decay * size.shortestSide * 0.5;
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 180.0) % 360.0;
      final a = decay * (0.7 + 0.3 * t.velocity);

      for (int i = 0; i < 3; i++) {
        final rr = r * (0.4 + i * 0.3);
        canvas.drawCircle(
          Offset(x, y), rr,
          Paint()
            ..color = HSLColor.fromAHSL((a * (1.0 - i * 0.2)).clamp(0.0, 1.0), h % 360.0, 0.9, 0.6).toColor()
            ..style = PaintingStyle.stroke
            ..strokeWidth = 4.0 * decay * (1.0 - i * 0.2),
        );
      }

      canvas.drawCircle(
        Offset(x, y), r * 0.2,
        Paint()
          ..color = HSLColor.fromAHSL((a * 0.6).clamp(0.0, 1.0), (h + 30) % 360.0, 0.6, 0.9).toColor()
          ..maskFilter = const MaskFilter.blur(BlurStyle.normal, 20),
      );

      canvas.drawCircle(
        Offset(x, y), size.shortestSide * 0.015 * decay,
        Paint()..color = const Color.fromARGB(255, 255, 255, 230).withAlpha((decay * 200).round().clamp(0, 255)),
      );
    }
  }

  @override
  bool shouldRepaint(covariant WavesPainter old) => true;
}


