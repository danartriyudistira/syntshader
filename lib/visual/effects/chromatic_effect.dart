import 'dart:ui' as ui;
import 'package:flutter/material.dart';

class ChromaticAberrationEffect {
  static void paint(Canvas canvas, Size size, double intensity, double time, ui.Picture? shaderOutput) {
    if (shaderOutput == null) return;
    final offset = 4.0 * intensity;

    canvas.saveLayer(null, Paint()..colorFilter = const ColorFilter.matrix([
      1, 0, 0, 0, 0,
      0, 0, 0, 0, 0,
      0, 0, 0, 0, 0,
      0, 0, 0, 1, 0,
    ]));
    canvas.translate(offset, 0);
    canvas.drawPicture(shaderOutput);
    canvas.restore();

    canvas.saveLayer(null, Paint()..colorFilter = const ColorFilter.matrix([
      0, 0, 0, 0, 0,
      0, 1, 0, 0, 0,
      0, 0, 0, 0, 0,
      0, 0, 0, 1, 0,
    ]));
    canvas.translate(-offset * 0.5, 0);
    canvas.drawPicture(shaderOutput);
    canvas.restore();

    canvas.saveLayer(null, Paint()..colorFilter = const ColorFilter.matrix([
      0, 0, 0, 0, 0,
      0, 0, 0, 0, 0,
      0, 0, 1, 0, 0,
      0, 0, 0, 1, 0,
    ]));
    canvas.translate(-offset, 0);
    canvas.drawPicture(shaderOutput);
    canvas.restore();
  }
}
