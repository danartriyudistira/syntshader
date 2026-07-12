import 'dart:typed_data';
import 'package:syntshader/models/visual_params.dart';

class UniformBridge {
  const UniformBridge();

  static const int totalFloats = 111;

  Float32List buildUniformArray({
    required double time,
    required double width,
    required double height,
    required VisualParams params,
    required List<ActiveNote> activeNotes,
    required List<NoteTrigger> recentTriggers,
    required List<NoteTrigger> recentDrumTriggers,
    required double bpm,
  }) {
    final uniforms = Float32List(totalFloats);

    uniforms[0] = time;
    uniforms[1] = width;
    uniforms[2] = height;
    uniforms[3] = bpm;

    uniforms[4] = 0.0;
    uniforms[5] = 0.0;
    uniforms[6] = 0.0;
    uniforms[7] = 0.0;
    uniforms[8] = 0.0;
    uniforms[9] = 0.0;
    uniforms[10] = 0.0;
    uniforms[11] = 0.0;

    uniforms[12] = activeNotes.length.toDouble();
    int base = 13;

    for (int i = 0; i < 16; i++) {
      uniforms[base + i] = i < activeNotes.length ? activeNotes[i].normalizedPitch : 0.0;
    }
    base += 16;

    for (int i = 0; i < 16; i++) {
      uniforms[base + i] = i < activeNotes.length ? activeNotes[i].velocity : 0.0;
    }
    base += 16;

    for (int i = 0; i < 16; i++) {
      uniforms[base + i] = i < activeNotes.length ? activeNotes[i].age : 0.0;
    }
    base += 16;

    uniforms[base] = recentTriggers.length.toDouble();
    base += 1;

    for (int i = 0; i < 8; i++) {
      uniforms[base + i] = i < recentTriggers.length ? recentTriggers[i].normalizedPitch : 0.0;
    }
    base += 8;

    for (int i = 0; i < 8; i++) {
      uniforms[base + i] = i < recentTriggers.length ? recentTriggers[i].velocity : 0.0;
    }
    base += 8;

    for (int i = 0; i < 8; i++) {
      uniforms[base + i] = i < recentTriggers.length ? recentTriggers[i].age : 0.0;
    }
    base += 8;

    uniforms[base] = recentDrumTriggers.length.toDouble();
    base += 1;

    for (int i = 0; i < 8; i++) {
      uniforms[base + i] = i < recentDrumTriggers.length ? recentDrumTriggers[i].normalizedPitch : 0.0;
    }
    base += 8;

    for (int i = 0; i < 8; i++) {
      uniforms[base + i] = i < recentDrumTriggers.length ? recentDrumTriggers[i].velocity : 0.0;
    }
    base += 8;

    for (int i = 0; i < 8; i++) {
      uniforms[base + i] = i < recentDrumTriggers.length ? recentDrumTriggers[i].age : 0.0;
    }

    return uniforms;
  }
}
