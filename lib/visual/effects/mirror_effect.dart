import 'dart:ui' as ui;
import 'package:flutter/material.dart';

class MirrorEffect {
  static void paint(
    Canvas canvas,
    Size size,
    double intensity,
    double time,
    ui.Picture? shaderOutput,
  ) {
    if (shaderOutput == null) return;
    if (intensity <= 0) return;

    final mode = (intensity * 4).ceil().clamp(1, 4);
    final w = size.width;
    final h = size.height;
    final hw = w / 2;
    final hh = h / 2;

    switch (mode) {
      case 1:
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(0, 0, hw, h));
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(hw, 0, hw, h));
        canvas.translate(w, 0);
        canvas.scale(-1, 1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
      case 2:
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(0, 0, w, hh));
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(0, hh, w, hh));
        canvas.translate(0, h);
        canvas.scale(1, -1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
      case 3:
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(0, 0, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.scale(-1, -1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(hw, 0, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.scale(1, -1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(0, hh, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.scale(-1, 1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(hw, hh, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
      case 4:
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(0, 0, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.scale(-1, -1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(hw, 0, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.scale(-1, 1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(0, hh, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.scale(1, -1);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
        canvas.save();
        canvas.clipRect(Rect.fromLTWH(hw, hh, hw, hh));
        canvas.save();
        canvas.translate(hw, hh);
        canvas.drawPicture(shaderOutput);
        canvas.restore();
        canvas.restore();
    }
  }
}
