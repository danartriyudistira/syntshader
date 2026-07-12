import 'dart:math';
import 'dart:ui' as ui;
import 'package:flutter/material.dart';

class KaleidoEffect {
  static void paint(Canvas canvas, Size size, double intensity, double time, ui.Picture? shaderOutput) {
    if (shaderOutput == null) return;
    final segments = (intensity * 6).round().clamp(2, 8);
    final cx = size.width / 2;
    final cy = size.height / 2;
    final angleStep = pi * 2 / segments;

    canvas.save();
    canvas.translate(cx, cy);

    for (int i = 0; i < segments; i++) {
      canvas.save();
      canvas.rotate(angleStep * i);
      canvas.scale(1, -1);
      canvas.translate(-cx, -cy);
      canvas.clipRect(Rect.fromLTWH(0, 0, size.width, size.height));
      canvas.drawPicture(shaderOutput);
      canvas.restore();
    }

    canvas.restore();
  }
}
