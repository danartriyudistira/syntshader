import 'dart:math';
import 'dart:ui' as ui;
import 'package:flutter/material.dart';

class WaveDistortEffect {
  static void paint(Canvas canvas, Size size, double intensity, double time, ui.Picture? shaderOutput) {
    if (shaderOutput == null) return;
    final strips = 4;
    final stripW = size.width / strips;
    final amp = 20.0 * intensity;

    for (int i = 0; i < strips; i++) {
      final x = i * stripW;
      final phase = time * 2.0 + i * 1.5;
      final yOff = sin(phase) * amp;

      canvas.save();
      canvas.clipRect(Rect.fromLTWH(x, 0, stripW + 1, size.height));
      canvas.translate(0, yOff);
      canvas.drawPicture(shaderOutput);
      canvas.restore();
    }
  }
}
