import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:syntshader/models/visual_params.dart';

class ParticlesPainter extends CustomPainter {
  final double time;
  final VisualParams cc;
  final List<ActiveNote> activeNotes;
  final List<NoteTrigger> recentTriggers;
  final List<NoteTrigger> drumTriggers;
  final double bpm;

  ParticlesPainter({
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
      Paint()..color = HSLColor.fromAHSL((1.0).clamp(0.0, 1.0), hue % 360.0, (cc.slider2).clamp(0.0, 1.0), (cc.slider4 * 0.08).clamp(0.0, 1.0)).toColor(),
    );

    final particleCount = (20 + cc.slider4 * 180).round();
    final speed = 0.3 + cc.slider3 * 2.5;
    final fieldStr = 0.1 + cc.slider4 * 2.0;
    final rng = math.Random(42);

    for (int i = 0; i < particleCount; i++) {
      final seed = rng.nextDouble();
      var px = math.sin(seed * 73.1 + time * speed * 0.4) * fieldStr;
      var py = math.cos(seed * 47.3 + time * speed * 0.35) * fieldStr;

      for (final n in activeNotes) {
        final angle = n.normalizedPitch * 2.0 * math.pi;
        final nx = math.cos(angle) * 0.5;
        final ny = math.sin(angle) * 0.5;
        final pull = n.velocity * math.exp(-n.age * 3.0) * (0.2 + cc.slider3 * 1.5);
        px += (nx - px) * pull * 0.015;
        py += (ny - py) * pull * 0.015;
      }

      final dx = (px + 0.5) * size.width;
      final dy = (py + 0.5) * size.height;
      final size2 = (2.0 + seed * 6.0 * cc.slider3).clamp(1.5, 20.0);
      final alpha = (0.15 + seed * 0.35 * cc.slider4).clamp(0.05, 0.7);
      final partiHue = (hue + seed * 120.0 + time * 5.0) % 360.0;

      canvas.drawCircle(
        Offset(dx, dy), size2,
        Paint()..color = HSLColor.fromAHSL((alpha).clamp(0.0, 1.0), partiHue % 360.0, (0.7).clamp(0.0, 1.0), (0.7).clamp(0.0, 1.0)).toColor(),
      );
    }

    _drumBlasts(canvas, size);
    _triggerGlows(canvas, size);
  }

  void _triggerGlows(Canvas canvas, Size size) {
    for (final t in recentTriggers) {
      if (t.age > 2.0) continue;
      final decay = (1.0 - t.age / 2.0).clamp(0.0, 1.0);
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 120.0) % 360.0;
      final r = decay * size.shortestSide * 0.4 * cc.slider4;

      canvas.drawCircle(
        Offset(size.width / 2, size.height / 2),
        r,
        Paint()
          ..color = HSLColor.fromAHSL((decay * 0.25 * cc.slider4).clamp(0.0, 1.0), h % 360.0, (0.8).clamp(0.0, 1.0), (0.6).clamp(0.0, 1.0)).toColor()
          ..maskFilter = const MaskFilter.blur(BlurStyle.normal, 40),
      );
    }
  }

  void _drumBlasts(Canvas canvas, Size size) {
    final cx = size.width / 2, cy = size.height / 2;

    for (final t in drumTriggers) {
      if (t.age > 1.0) continue;
      final decay = (1.0 - t.age / 1.0).clamp(0.0, 1.0);
      final r = decay * size.shortestSide * 0.7;
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 180.0) % 360.0;
      final a = decay * (0.6 + 0.4 * t.velocity);

      canvas.drawRect(
        Offset.zero & size,
        Paint()..color = const Color.fromARGB(255, 255, 255, 255).withAlpha((decay * 60 * t.velocity).round().clamp(0, 60)),
      );

      canvas.drawCircle(
        Offset(cx, cy), r,
        Paint()
          ..color = HSLColor.fromAHSL(a, h % 360.0, 0.9, 0.7).toColor()
          ..maskFilter = const MaskFilter.blur(BlurStyle.normal, 30),
      );

      for (int i = 0; i < 24; i++) {
        final angle = i * math.pi / 12;
        final len = r * (0.6 + t.velocity * 0.4);
        canvas.drawLine(
          Offset(cx, cy),
          Offset(cx + math.cos(angle) * len, cy + math.sin(angle) * len),
          Paint()
            ..color = HSLColor.fromAHSL((a * 0.7).clamp(0.0, 1.0), (h + i * 15) % 360.0, 0.85, 0.65).toColor()
            ..strokeWidth = 3.0 * decay * t.velocity,
        );
      }

      final prng = math.Random((t.normalizedPitch * 10000).round());
      for (int i = 0; i < 24; i++) {
        final pa = prng.nextDouble() * math.pi * 2;
        final pd = prng.nextDouble() * r;
        final ps = 2.0 + prng.nextDouble() * 4.0;
        canvas.drawCircle(
          Offset(cx + math.cos(pa) * pd, cy + math.sin(pa) * pd), ps * decay,
          Paint()..color = HSLColor.fromAHSL((a * 0.5 * (1.0 - pd / r)).clamp(0.0, 1.0), (h + prng.nextDouble() * 60) % 360.0, 0.8, 0.7).toColor(),
        );
      }

      canvas.drawCircle(
        Offset(cx, cy), size.shortestSide * 0.025 * decay,
        Paint()..color = const Color.fromARGB(255, 255, 255, 255).withAlpha((decay * 240).round().clamp(0, 255)),
      );
    }
  }

  @override
  bool shouldRepaint(covariant ParticlesPainter old) => true;
}

