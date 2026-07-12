import 'dart:math';
import 'dart:ui' as ui;
import 'package:flutter/material.dart';

class RollEffect {
  static void paint(Canvas canvas, Size size, double intensity, double time, ui.Picture? shaderOutput) {
    if (shaderOutput == null) return;
    if (intensity <= 0) return;

    final speed = intensity < 0.10
        ? (intensity / 0.10) * 100.0
        : 100.0 * pow(2.0, (intensity - 0.10) / 0.10);
    final offset = (time * speed).floor() % max(size.width.toInt(), 1);
    final dir = intensity <= 0.5 ? -1 : 1;

    canvas.save();
    canvas.translate((offset * dir).toDouble(), 0);
    canvas.drawPicture(shaderOutput);
    canvas.restore();

    canvas.save();
    canvas.translate((offset * dir - size.width * dir.sign).toDouble(), 0);
    canvas.drawPicture(shaderOutput);
    canvas.restore();
  }
}
