import 'dart:ui' as ui;
import 'package:flutter/material.dart';
import 'package:syntshader/visual/effects/invert_effect.dart';
import 'package:syntshader/visual/effects/glitch_effect.dart';
import 'package:syntshader/visual/effects/roll_effect.dart';
import 'package:syntshader/visual/effects/mirror_effect.dart' as mirror_effect;
import 'package:syntshader/visual/effects/wave_effect.dart';
import 'package:syntshader/visual/effects/chromatic_effect.dart';
import 'package:syntshader/visual/effects/color_shift_effect.dart';
import 'package:syntshader/visual/effects/kaleido_effect.dart';

class EffectEngine {
  static void applyEffects(
    Canvas canvas,
    Size size,
    Map<String, double> activeEffects,
    double time,
    ui.Picture? shaderOutput,
  ) {
    for (final entry in activeEffects.entries) {
      final intensity = entry.value;
      if (intensity <= 0) continue;

      switch (entry.key) {
        case 'invert':
          InvertSpeedEffect.paint(canvas, size, intensity, time);
        case 'glitch':
          GlitchEffect.paint(canvas, size, intensity, time, shaderOutput);
        case 'roll':
          RollEffect.paint(canvas, size, intensity, time, shaderOutput);
        case 'vhs':
          mirror_effect.MirrorEffect.paint(canvas, size, intensity, time, shaderOutput);
        case 'wave':
          WaveDistortEffect.paint(canvas, size, intensity, time, shaderOutput);
        case 'chromatic':
          ChromaticAberrationEffect.paint(canvas, size, intensity, time, shaderOutput);
        case 'color_shift':
          ColorShiftEffect.paint(canvas, size, intensity, time);
        case 'kaleido':
          KaleidoEffect.paint(canvas, size, intensity, time, shaderOutput);
      }
    }
  }
}
