import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:syntshader/models/visual_params.dart';

class RingsPainter extends CustomPainter {
  final double time;
  final VisualParams cc;
  final List<ActiveNote> activeNotes;
  final List<NoteTrigger> recentTriggers;
  final List<NoteTrigger> drumTriggers;
  final double bpm;

  RingsPainter({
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
    final bgBright = 0.04 + cc.slider4 * 0.12;

    canvas.drawRect(
      Offset.zero & size,
      Paint()..color = HSLColor.fromAHSL((1.0).clamp(0.0, 1.0), hue % 360.0, (cc.slider2).clamp(0.0, 1.0), (bgBright).clamp(0.0, 1.0)).toColor(),
    );

    _idleGlow(canvas, size);
    _beatPulse(canvas, size);
    _drumImpacts(canvas, size);
    _triggerBursts(canvas, size);
    _noteRings(canvas, size);
    _orbitingDots(canvas, size);
  }

  void _idleGlow(Canvas canvas, Size size) {
    final cx = size.width / 2, cy = size.height / 2;
    final pulse = (math.sin(time * 0.8) * 0.5 + 0.5) * 0.25;
    final hue = (cc.slider1 * 360.0 + time * 8.0) % 360.0;

    for (int i = 0; i < 3; i++) {
      canvas.drawCircle(
        Offset(cx, cy),
        size.shortestSide * (0.15 + i * 0.08 + pulse * 0.05),
        Paint()
          ..color = HSLColor.fromAHSL((0.04 * (1.0 - i * 0.3)).clamp(0.0, 1.0), (hue + i * 60) % 360.0, (0.6).clamp(0.0, 1.0), (0.5).clamp(0.0, 1.0)).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 1.0 + i * 0.5,
      );
    }
  }

  void _beatPulse(Canvas canvas, Size size) {
    if (bpm <= 0) return;
    final phase = (time % (60.0 / bpm)) / (60.0 / bpm);
    final cx = size.width / 2, cy = size.height / 2;
    canvas.drawCircle(
      Offset(cx, cy),
      size.shortestSide * (0.05 + phase * 0.3),
      Paint()
        ..color = HSLColor.fromAHSL((((1.0 - phase) * 0.2 * cc.slider3).clamp(0.0, 1.0)).clamp(0.0, 1.0), (cc.slider1 * 360.0) % 360.0, (0.8).clamp(0.0, 1.0), (0.4).clamp(0.0, 1.0)).toColor()
        ..style = PaintingStyle.stroke
        ..strokeWidth = 2.5,
    );
  }

  void _triggerBursts(Canvas canvas, Size size) {
    final cx = size.width / 2, cy = size.height / 2;

    for (final t in recentTriggers) {
      if (t.age > 2.0) continue;
      final decay = (1.0 - t.age / 2.0).clamp(0.0, 1.0);
      final r = size.shortestSide * (0.08 + t.age * 1.2);
      final a = (decay * 0.7 * cc.slider4).clamp(0.0, 1.0);
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 120.0) % 360.0;

      canvas.drawCircle(
        Offset(cx, cy), r,
        Paint()
          ..color = HSLColor.fromAHSL((a).clamp(0.0, 1.0), h % 360.0, (0.85).clamp(0.0, 1.0), (0.55).clamp(0.0, 1.0)).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 4.0 * decay * cc.slider4,
      );

      for (int s = 0; s < 4; s++) {
        final angle = t.normalizedPitch * math.pi * 2 + s * math.pi / 2;
        canvas.drawCircle(
          Offset(cx + math.cos(angle) * r, cy + math.sin(angle) * r),
          3.5 * decay * cc.slider3,
          Paint()..color = HSLColor.fromAHSL((a).clamp(0.0, 1.0), (h + s * 40) % 360.0, (0.9).clamp(0.0, 1.0), (0.8).clamp(0.0, 1.0)).toColor(),
        );
      }
    }
  }

  void _noteRings(Canvas canvas, Size size) {
    final cx = size.width / 2, cy = size.height / 2;

    for (final n in activeNotes) {
      final r = size.shortestSide * (0.12 + n.normalizedPitch * 0.45);
      final a = (n.velocity * 0.45 * cc.slider4).clamp(0.0, 1.0);
      final h = (cc.slider1 * 360.0 + n.normalizedPitch * 180.0) % 360.0;

      canvas.drawCircle(
        Offset(cx, cy), r,
        Paint()
          ..color = HSLColor.fromAHSL((a).clamp(0.0, 1.0), h % 360.0, (0.75).clamp(0.0, 1.0), (0.5).clamp(0.0, 1.0)).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 5.0 * n.velocity * cc.slider3,
      );
      canvas.drawCircle(
        Offset(cx, cy), r * 0.2,
        Paint()
          ..color = HSLColor.fromAHSL((a * 0.5).clamp(0.0, 1.0), h % 360.0, (0.4).clamp(0.0, 1.0), (0.25).clamp(0.0, 1.0)).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 24.0 * n.velocity,
      );
    }
  }

  void _orbitingDots(Canvas canvas, Size size) {
    final cx = size.width / 2, cy = size.height / 2;

    for (final n in activeNotes) {
      final r = size.shortestSide * (0.12 + n.normalizedPitch * 0.45);
      for (int i = 0; i < 8; i++) {
        final angle = (time * cc.slider3 * 3.0 + i * 2.0 * math.pi / 8 + n.normalizedPitch * 3.0 * math.pi) % (2.0 * math.pi);
        final h = (cc.slider1 * 360.0 + i * 40.0 + n.normalizedPitch * 120.0) % 360.0;
        canvas.drawCircle(
          Offset(cx + math.cos(angle) * r * 0.55, cy + math.sin(angle) * r * 0.55),
          6.0 * n.velocity * cc.slider3,
          Paint()..color = HSLColor.fromAHSL((0.9).clamp(0.0, 1.0), h % 360.0, (0.85).clamp(0.0, 1.0), (0.75).clamp(0.0, 1.0)).toColor(),
        );
      }
    }
  }

  void _drumImpacts(Canvas canvas, Size size) {
    final cx = size.width / 2, cy = size.height / 2;

    for (final t in drumTriggers) {
      if (t.age > 1.2) continue;
      final decay = (1.0 - t.age / 1.2).clamp(0.0, 1.0);
      final r = size.shortestSide * (0.04 + t.age * 1.5);
      final a = decay * (0.8 + 0.2 * t.velocity);
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 180.0) % 360.0;

      canvas.drawCircle(
        Offset(cx, cy), r,
        Paint()
          ..color = HSLColor.fromAHSL(a, h % 360.0, 0.9, 0.6).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 8.0 * decay * t.velocity,
      );

      canvas.drawCircle(
        Offset(cx, cy), r * 0.5,
        Paint()
          ..color = HSLColor.fromAHSL((a * 0.4).clamp(0.0, 1.0), h % 360.0, 0.5, 0.8).toColor()
          ..maskFilter = const MaskFilter.blur(BlurStyle.normal, 16),
      );

      for (int s = 0; s < 12; s++) {
        final angle = t.normalizedPitch * math.pi * 2 + s * math.pi / 6;
        final len = r * (1.2 + 0.5 * t.velocity) * decay;
        canvas.drawLine(
          Offset(cx, cy),
          Offset(cx + math.cos(angle) * len, cy + math.sin(angle) * len),
          Paint()
            ..color = HSLColor.fromAHSL((a * 0.8).clamp(0.0, 1.0), (h + s * 25) % 360.0, 0.85, 0.7).toColor()
            ..strokeWidth = 4.0 * decay * t.velocity,
        );
      }

      canvas.drawCircle(
        Offset(cx, cy), size.shortestSide * 0.02 * decay,
        Paint()..color = const Color.fromARGB(255, 255, 240, 200).withAlpha((decay * 220).round().clamp(0, 255)),
      );
    }
  }

  @override
  bool shouldRepaint(covariant RingsPainter old) => true;
}


