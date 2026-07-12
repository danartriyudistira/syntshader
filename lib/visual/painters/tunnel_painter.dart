import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:syntshader/models/visual_params.dart';

class TunnelPainter extends CustomPainter {
  final double time;
  final VisualParams cc;
  final List<ActiveNote> activeNotes;
  final List<NoteTrigger> recentTriggers;
  final List<NoteTrigger> drumTriggers;
  final double bpm;

  TunnelPainter({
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
      Paint()..color = HSLColor.fromAHSL((1.0).clamp(0.0, 1.0), hue % 360.0, (cc.slider2).clamp(0.0, 1.0), (cc.slider4 * 0.06).clamp(0.0, 1.0)).toColor(),
    );

    final cx = size.width / 2, cy = size.height / 2;
    final maxRings = (8 + cc.slider4 * 32).round();
    final zoom = 1.5 + cc.slider3 * 4.0;
    final twist = 1.0 + cc.slider3 * 6.0;
    final speed = 0.5 + cc.slider3 * 3.0;

    for (int i = 0; i < maxRings; i++) {
      final depth = (i / maxRings) * zoom;
      final r = size.shortestSide / (0.15 + depth * 0.5);
      final a = 0.3 + depth * 1.5;
      final colorHue = (hue + i * 5.0 + time * 10.0) % 360.0;
      final alpha = (0.3 + depth * 0.4).clamp(0.1, 0.9);

      canvas.drawCircle(
        Offset(cx, cy), r,
        Paint()
          ..color = HSLColor.fromAHSL((alpha).clamp(0.0, 1.0), colorHue % 360.0, (0.7).clamp(0.0, 1.0), (0.5).clamp(0.0, 1.0)).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 1.5 + (i % 3 == 0 ? 3.0 : 0.5) * cc.slider4,
      );

      final spiralOffset = math.sin(a + time * speed) * twist * 0.02 * r;
      for (int j = 0; j < 4; j++) {
        final ang = a + j * math.pi / 2;
        final dx = cx + math.cos(ang) * r * 0.7 + spiralOffset * math.cos(ang * 3);
        final dy = cy + math.sin(ang) * r * 0.7 + spiralOffset * math.sin(ang * 3);

        canvas.drawCircle(
          Offset(dx, dy), 2.5 * cc.slider3,
          Paint()..color = HSLColor.fromAHSL((alpha * 0.8).clamp(0.0, 1.0), (colorHue + 30) % 360.0, (0.8).clamp(0.0, 1.0), (0.6).clamp(0.0, 1.0)).toColor(),
        );
      }
    }

    _noteTunnel(canvas, size, cx, cy);
    _triggerRays(canvas, size, cx, cy);
    _drumPulses(canvas, size, cx, cy);
  }

  void _noteTunnel(Canvas canvas, Size size, double cx, double cy) {
    for (final n in activeNotes) {
      final r = size.shortestSide * (0.08 + n.normalizedPitch * 0.5);
      final a = (n.velocity * 0.4 * cc.slider4).clamp(0.0, 1.0);
      final h = (cc.slider1 * 360.0 + n.normalizedPitch * 180.0) % 360.0;

      for (int i = 0; i < 5; i++) {
        final depth = (i + 1) * 0.15 * cc.slider3;
        final nr = r * (1.0 + depth * 1.2);
        canvas.drawCircle(
          Offset(cx, cy), nr,
          Paint()
            ..color = HSLColor.fromAHSL((a * (1.0 - i * 0.18)).clamp(0.0, 1.0), h % 360.0, (0.7).clamp(0.0, 1.0), (0.5).clamp(0.0, 1.0)).toColor()
            ..style = PaintingStyle.stroke
            ..strokeWidth = 2.0 + i * 0.5,
        );
      }
    }
  }

  void _triggerRays(Canvas canvas, Size size, double cx, double cy) {
    for (final t in recentTriggers) {
      if (t.age > 1.5) continue;
      final decay = (1.0 - t.age / 1.5).clamp(0.0, 1.0);
      final angle = t.normalizedPitch * 2.0 * math.pi;
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 120.0) % 360.0;

      for (int i = 0; i < 3; i++) {
        final a = angle + i * 0.15;
        final dx = cx + math.cos(a) * decay * size.shortestSide * 0.5;
        final dy = cy + math.sin(a) * decay * size.shortestSide * 0.5;
        canvas.drawLine(
          Offset(cx, cy), Offset(dx, dy),
          Paint()
            ..color = HSLColor.fromAHSL((decay * 0.4 * cc.slider4).clamp(0.0, 1.0), h % 360.0, (0.9).clamp(0.0, 1.0), (0.7).clamp(0.0, 1.0)).toColor()
            ..strokeWidth = 2.0 * decay * cc.slider4,
        );
      }
    }
  }

  void _drumPulses(Canvas canvas, Size size, double cx, double cy) {
    for (final t in drumTriggers) {
      if (t.age > 1.0) continue;
      final decay = (1.0 - t.age / 1.0).clamp(0.0, 1.0);
      final r = decay * size.shortestSide * 0.8;
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 180.0) % 360.0;
      final a = decay * (0.8 + 0.2 * t.velocity);

      canvas.drawRect(
        Offset.zero & size,
        Paint()..color = const Color.fromARGB(255, 255, 255, 255).withAlpha((decay * 50 * t.velocity).round().clamp(0, 50)),
      );

      for (int i = 0; i < 6; i++) {
        final ringR = r * (1.0 - i * 0.12);
        canvas.drawCircle(
          Offset(cx, cy), ringR,
          Paint()
            ..color = HSLColor.fromAHSL((a * (1.0 - i * 0.15)).clamp(0.0, 1.0), (h + i * 20) % 360.0, 0.85, 0.6).toColor()
            ..style = PaintingStyle.stroke
            ..strokeWidth = 6.0 * decay * (1.0 - i * 0.12) * t.velocity,
        );
      }

      for (int i = 0; i < 12; i++) {
        final ang = i * math.pi / 6;
        final len = r * (0.5 + 0.3 * t.velocity);
        canvas.drawLine(
          Offset(cx, cy),
          Offset(cx + math.cos(ang) * len, cy + math.sin(ang) * len),
          Paint()
            ..color = HSLColor.fromAHSL((a * 0.6 * (1.0 - i * 0.05)).clamp(0.0, 1.0), (h + i * 15) % 360.0, 0.8, 0.6).toColor()
            ..strokeWidth = 3.0 * decay * t.velocity,
        );
      }

      canvas.drawCircle(
        Offset(cx, cy), size.shortestSide * 0.025 * decay,
        Paint()..color = const Color.fromARGB(255, 255, 245, 200).withAlpha((decay * 230).round().clamp(0, 255)),
      );
    }
  }

  @override
  bool shouldRepaint(covariant TunnelPainter old) => true;
}


