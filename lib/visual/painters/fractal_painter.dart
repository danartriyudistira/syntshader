import 'dart:math' as math;
import 'package:flutter/material.dart';
import 'package:syntshader/models/visual_params.dart';

class FractalPainter extends CustomPainter {
  final double time;
  final VisualParams cc;
  final List<ActiveNote> activeNotes;
  final List<NoteTrigger> recentTriggers;
  final List<NoteTrigger> drumTriggers;
  final double bpm;

  FractalPainter({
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
    final maxDepth = (4 + cc.slider4 * 6).round();
    final baseLen = size.shortestSide * (0.2 + cc.slider3 * 0.3);
    final branchAngle = 0.3 + cc.slider3 * 1.2;
    final deform = cc.slider4 * 0.3;

    for (int root = 0; root < 6; root++) {
      final angle = time * (0.3 + cc.slider3 * 0.8) + root * math.pi / 3;
      final len = baseLen * (0.7 + 0.3 * math.sin(time * 1.3 + root));

      _branch(
        canvas, cx, cy, len, angle, maxDepth, branchAngle, deform,
        hue + root * 30.0, 0.9,
      );
    }

    _noteInfluence(canvas, size, cx, cy);
    _triggerRipples(canvas, size, cx, cy);
    _drumShocks(canvas, size, cx, cy);
  }

  void _branch(
    Canvas canvas, double x, double y, double len, double angle,
    int depth, double branchAng, double deform, double baseHue, double alpha,
  ) {
    if (depth <= 0 || len < 3) return;

    final dx = x + math.cos(angle) * len;
    final dy = y + math.sin(angle) * len;

    final h = (baseHue + depth * 15.0) % 360;
    canvas.drawLine(
      Offset(x, y), Offset(dx, dy),
      Paint()
        ..color = HSLColor.fromAHSL((alpha).clamp(0.0, 1.0), h % 360.0, (0.7).clamp(0.0, 1.0), (0.6).clamp(0.0, 1.0)).toColor()
        ..strokeWidth = depth * 1.2,
    );

    final notePull = _notePullAt(dx, dy);
    final defAngle = deform * math.sin(len * 0.1 + time * 1.5) * depth;

    _branch(canvas, dx, dy, len * 0.7, angle - branchAng + defAngle + notePull, depth - 1, branchAng, deform, baseHue, alpha * 0.8);
    _branch(canvas, dx, dy, len * 0.7, angle + branchAng + defAngle - notePull, depth - 1, branchAng, deform, baseHue, alpha * 0.8);
    _branch(canvas, dx, dy, len * 0.5, angle - branchAng * 0.6 + defAngle * 1.5, depth - 1, branchAng, deform, baseHue, alpha * 0.6);
  }

  double _notePullAt(double x, double y) {
    double pull = 0;
    for (final n in activeNotes) {
      final angle = n.normalizedPitch * 2.0 * math.pi;
      final nx = math.cos(angle) * 0.3;
      final ny = math.sin(angle) * 0.3;
      pull += n.velocity * math.exp(-n.age * 2.0) * (nx * x + ny * y) * 0.01 * cc.slider3;
    }
    return pull.clamp(-0.3, 0.3);
  }

  void _noteInfluence(Canvas canvas, Size size, double cx, double cy) {
    for (final n in activeNotes) {
      final angle = n.normalizedPitch * 2.0 * math.pi;
      final r = size.shortestSide * (0.1 + n.normalizedPitch * 0.35);
      final dx = cx + math.cos(angle) * r * 0.6;
      final dy = cy + math.sin(angle) * r * 0.6;
      final a = (n.velocity * 0.3 * cc.slider4).clamp(0.0, 1.0);
      final h = (cc.slider1 * 360.0 + n.normalizedPitch * 180.0) % 360.0;

      canvas.drawCircle(
        Offset(dx, dy), n.velocity * 8.0 * cc.slider3,
        Paint()
          ..color = HSLColor.fromAHSL((a).clamp(0.0, 1.0), h % 360.0, (0.8).clamp(0.0, 1.0), (0.6).clamp(0.0, 1.0)).toColor()
          ..maskFilter = const MaskFilter.blur(BlurStyle.normal, 8),
      );
    }
  }

  void _triggerRipples(Canvas canvas, Size size, double cx, double cy) {
    for (final t in recentTriggers) {
      if (t.age > 1.5) continue;
      final decay = (1.0 - t.age / 1.5).clamp(0.0, 1.0);
      final angle = t.normalizedPitch * 2.0 * math.pi;
      final dx = cx + math.cos(angle) * size.shortestSide * decay * 0.3;
      final dy = cy + math.sin(angle) * size.shortestSide * decay * 0.3;
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 120.0) % 360.0;

      canvas.drawCircle(
        Offset(dx, dy), decay * 30.0 * cc.slider4,
        Paint()
          ..color = HSLColor.fromAHSL((decay * 0.6 * cc.slider4).clamp(0.0, 1.0), h % 360.0, (0.9).clamp(0.0, 1.0), (0.7).clamp(0.0, 1.0)).toColor()
          ..maskFilter = const MaskFilter.blur(BlurStyle.normal, 6),
      );
    }
  }

  void _drumShocks(Canvas canvas, Size size, double cx, double cy) {
    for (final t in drumTriggers) {
      if (t.age > 1.0) continue;
      final decay = (1.0 - t.age / 1.0).clamp(0.0, 1.0);
      final angle = t.normalizedPitch * 2.0 * math.pi;
      final dx = cx + math.cos(angle) * size.shortestSide * 0.25;
      final dy = cy + math.sin(angle) * size.shortestSide * 0.25;
      final h = (cc.slider1 * 360.0 + t.normalizedPitch * 120.0) % 360.0;
      final a = decay * (0.8 + 0.2 * t.velocity);

      canvas.drawRect(
        Offset.zero & size,
        Paint()..color = const Color.fromARGB(255, 255, 255, 255).withAlpha((decay * 40 * t.velocity).round().clamp(0, 40)),
      );

      canvas.drawCircle(
        Offset(dx, dy), decay * size.shortestSide * 0.5,
        Paint()
          ..color = HSLColor.fromAHSL((a * 0.3).clamp(0.0, 1.0), h % 360.0, 0.6, 0.8).toColor()
          ..maskFilter = const MaskFilter.blur(BlurStyle.normal, 24),
      );

      canvas.drawCircle(
        Offset(dx, dy), decay * size.shortestSide * 0.6,
        Paint()
          ..color = HSLColor.fromAHSL(a, h % 360.0, 0.9, 0.55).toColor()
          ..style = PaintingStyle.stroke
          ..strokeWidth = 6.0 * decay,
      );

      for (int i = 0; i < 8; i++) {
        final da = angle + i * math.pi / 4;
        final len = decay * size.shortestSide * (0.3 + 0.2 * t.velocity);
        canvas.drawLine(
          Offset(dx, dy),
          Offset(dx + math.cos(da) * len, dy + math.sin(da) * len),
          Paint()
            ..color = HSLColor.fromAHSL((a * 0.8).clamp(0.0, 1.0), (h + i * 30) % 360.0, 0.85, 0.7).toColor()
            ..strokeWidth = 3.0 * decay * t.velocity,
        );
      }

      canvas.drawCircle(
        Offset(dx, dy), size.shortestSide * 0.015 * decay,
        Paint()..color = const Color.fromARGB(255, 255, 255, 220).withAlpha((decay * 230).round().clamp(0, 255)),
      );
    }
  }

  @override
  bool shouldRepaint(covariant FractalPainter old) => true;
}

