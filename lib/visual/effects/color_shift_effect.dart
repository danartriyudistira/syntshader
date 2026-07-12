import 'dart:math';
import 'package:flutter/material.dart';

class ColorShiftEffect {
  static void paint(Canvas canvas, Size size, double intensity, double time) {
    final angle = time * 0.5 * intensity * 6.2832;
    final c = cos(angle);
    final s = sin(angle);

    canvas.drawRect(
      Offset.zero & size,
      Paint()..colorFilter = ColorFilter.matrix(<double>[
        0.213 + 0.787 * c - 0.213 * s, 0.715 - 0.715 * c - 0.715 * s, 0.072 - 0.072 * c + 0.928 * s, 0, 0,
        0.213 - 0.213 * c + 0.143 * s, 0.715 + 0.285 * c + 0.140 * s, 0.072 - 0.072 * c - 0.283 * s, 0, 0,
        0.213 - 0.213 * c - 0.787 * s, 0.715 - 0.715 * c + 0.715 * s, 0.072 + 0.928 * c + 0.072 * s, 0, 0,
        0, 0, 0, 1, 0,
      ]),
    );
  }
}
