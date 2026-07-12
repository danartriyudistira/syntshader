import 'package:flutter/material.dart';

class InvertSpeedEffect {
  static void paint(Canvas canvas, Size size, double intensity, double time) {
    if (intensity <= 0.30) {
      canvas.drawRect(
        Offset.zero & size,
        Paint()..blendMode = BlendMode.difference..color = Colors.white,
      );
    } else {
      final freq = 1.0 + ((intensity - 0.30) / 0.70) * 19.0;
      final on = (time * freq * 2).floor() % 2 == 0;
      if (on) {
        canvas.drawRect(
          Offset.zero & size,
          Paint()..blendMode = BlendMode.difference..color = Colors.white,
        );
      }
    }
  }
}
