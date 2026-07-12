import 'dart:typed_data';
import 'dart:ui' as ui;
import 'package:flutter/material.dart';
import 'package:flutter/scheduler.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/state/midi_state.dart';
import 'package:syntshader/state/visual_state.dart';
import 'package:syntshader/services/visual/uniform_bridge.dart';
import 'package:syntshader/visual/renderers/builtin_renderer.dart';
import 'package:syntshader/visual/effects/effect_state.dart';
import 'package:syntshader/visual/effects/effect_engine.dart';
import 'package:syntshader/visual/effects/invert_effect.dart';
import 'package:syntshader/visual/effects/glitch_effect.dart';
import 'package:syntshader/visual/effects/roll_effect.dart';
import 'package:syntshader/visual/effects/mirror_effect.dart' as mirror_effect;
import 'package:syntshader/visual/effects/wave_effect.dart';
import 'package:syntshader/visual/effects/chromatic_effect.dart';
import 'package:syntshader/visual/effects/color_shift_effect.dart';
import 'package:syntshader/visual/effects/kaleido_effect.dart';

class VisualViewport extends ConsumerStatefulWidget {
  const VisualViewport({super.key});

  @override
  ConsumerState<VisualViewport> createState() => _VisualViewportState();
}

class _VisualViewportState extends ConsumerState<VisualViewport>
    with SingleTickerProviderStateMixin {
  late final Ticker _ticker;
  Duration _elapsed = Duration.zero;
  final BuiltinRenderer _renderer = BuiltinRenderer();
  ui.FragmentProgram? _program;
  String _currentShaderPath = '';

  @override
  void initState() {
    super.initState();
    _ticker = createTicker((elapsed) {
      setState(() => _elapsed = elapsed);
    })..start();
  }

  @override
  void dispose() {
    _ticker.dispose();
    super.dispose();
  }

  Future<void> _loadShader(String assetPath) async {
    _program = await _renderer.loadShader(assetPath);
    if (mounted) setState(() {});
  }

  @override
  Widget build(BuildContext context) {
    final activePreset = ref.watch(visualStateProvider.select((s) => s.activePreset));
    final activePath = activePreset?.shaderAssetPath ?? 'assets/shaders/default.frag';
    if (activePath != _currentShaderPath) {
      _currentShaderPath = activePath;
      _loadShader(activePath);
    }

    final midiState = ref.watch(midiStateProvider);
    final t = _elapsed.inMilliseconds / 1000.0;
    final c = midiState.visualParams;
    final n = midiState.activeNotes;
    final r = midiState.recentTriggers;
    final d = midiState.recentDrumTriggers;
    final b = midiState.bpm;
    final effects = computeActiveEffects(c);

    return LayoutBuilder(
      builder: (context, constraints) {
        final w = constraints.maxWidth > 0 ? constraints.maxWidth : 1.0;
        final h = constraints.maxHeight > 0 ? constraints.maxHeight : 1.0;

        final uniforms = UniformBridge().buildUniformArray(
          time: t,
          width: w,
          height: h,
          params: c,
          activeNotes: n,
          recentTriggers: r,
          recentDrumTriggers: d,
          bpm: b,
        );

        return CustomPaint(
          painter: _ShaderPainter(
            program: _program,
            uniforms: uniforms,
            activeEffects: effects,
            time: t,
          ),
          size: Size.infinite,
        );
      },
    );
  }
}

class _ShaderPainter extends CustomPainter {
  final ui.FragmentProgram? program;
  final Float32List uniforms;
  final Map<String, double> activeEffects;
  final double time;

  _ShaderPainter({
    required this.program,
    required this.uniforms,
    required this.activeEffects,
    required this.time,
  });

  void _drawShader(Canvas canvas, Size size) {
    final shader = program!.fragmentShader();
    for (int i = 0; i < uniforms.length; i++) {
      shader.setFloat(i, uniforms[i]);
    }
    canvas.drawRect(Offset.zero & size, Paint()..shader = shader);
  }

  bool get _needsPicture =>
      activeEffects.containsKey('roll') ||
      activeEffects.containsKey('wave') ||
      activeEffects.containsKey('chromatic') ||
      activeEffects.containsKey('kaleido') ||
      activeEffects.containsKey('glitch') ||
      activeEffects.containsKey('vhs');

  @override
  void paint(Canvas canvas, Size size) {
    if (program == null) return;

    if (_needsPicture) {
      final recorder = ui.PictureRecorder();
      final recordingCanvas = Canvas(recorder);
      _drawShader(recordingCanvas, size);
      final picture = recorder.endRecording();

      final hasRoll = activeEffects.containsKey('roll') && (activeEffects['roll'] ?? 0) > 0;

      if (hasRoll) {
        final compRecorder = ui.PictureRecorder();
        final compCanvas = Canvas(compRecorder);
        compCanvas.drawPicture(picture);

        for (final entry in activeEffects.entries) {
          if (entry.key == 'roll' || entry.value <= 0) continue;
          switch (entry.key) {
            case 'invert':
              InvertSpeedEffect.paint(compCanvas, size, entry.value, time);
            case 'glitch':
              GlitchEffect.paint(compCanvas, size, entry.value, time, picture);
            case 'vhs':
              mirror_effect.MirrorEffect.paint(compCanvas, size, entry.value, time, picture);
            case 'color_shift':
              ColorShiftEffect.paint(compCanvas, size, entry.value, time);
          }
        }
        final composite = compRecorder.endRecording();

        canvas.drawPicture(composite);
        RollEffect.paint(canvas, size, activeEffects['roll']!, time, composite);

        for (final entry in activeEffects.entries) {
          if (entry.value <= 0) continue;
          switch (entry.key) {
            case 'wave':
              WaveDistortEffect.paint(canvas, size, entry.value, time, composite);
            case 'chromatic':
              ChromaticAberrationEffect.paint(canvas, size, entry.value, time, composite);
            case 'kaleido':
              KaleidoEffect.paint(canvas, size, entry.value, time, composite);
          }
        }
      } else {
        canvas.drawPicture(picture);
        if (activeEffects.isNotEmpty) {
          EffectEngine.applyEffects(canvas, size, activeEffects, time, picture);
        }
      }
    } else {
      _drawShader(canvas, size);
      if (activeEffects.isNotEmpty) {
        EffectEngine.applyEffects(canvas, size, activeEffects, time, null);
      }
    }
  }

  @override
  bool shouldRepaint(covariant _ShaderPainter old) => true;
}
