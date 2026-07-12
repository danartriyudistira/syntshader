import 'dart:math';
import 'dart:ui' as ui;
import 'package:flutter/material.dart';

class GlitchEffect {
  static void paint(
    Canvas canvas,
    Size size,
    double intensity,
    double time,
    ui.Picture? shaderOutput,
  ) {
    if (shaderOutput == null) return;

    final rng = Random((time * (1.0 + intensity * 4.0)).floor());
    final numBlocks = (1 + intensity * 4).round();
    final maxBlockW = size.width * 0.4 * intensity;
    final maxBlockH = size.height * 0.3 * intensity;

    for (int i = 0; i < numBlocks; i++) {
      final x = rng.nextDouble() * (size.width - maxBlockW * 0.5);
      final y = rng.nextDouble() * (size.height - maxBlockH * 0.5);
      final w = (4.0 + rng.nextDouble() * maxBlockW).clamp(4.0, size.width);
      final h = (2.0 + rng.nextDouble() * maxBlockH).clamp(2.0, size.height);
      final shiftX = (rng.nextDouble() - 0.5) * size.width * 0.15 * intensity;
      final show = sin(time * (2.0 + intensity * 8.0) + i.toDouble()).abs() > 0.3;

      if (!show) continue;

      canvas.save();
      canvas.clipRect(Rect.fromLTWH(x, y, w, h));
      canvas.translate(shiftX, 0);
      canvas.drawPicture(shaderOutput);
      canvas.restore();
    }
  }
}