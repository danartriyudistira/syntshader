import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/state/midi_state.dart';

class ParamOverlay extends ConsumerWidget {
  const ParamOverlay({super.key});

  @override
  Widget build(BuildContext context, WidgetRef ref) {
    final midiState = ref.watch(midiStateProvider);
    final p = midiState.visualParams;
    const effectLabels = [
      'Invert Speed',
      'Glitch',
      'Roll',
      'Mirror',
      'Wave Distort',
      'Chromatic Aberration',
      'Color Shift',
      'Kaleido',
    ];

    return IgnorePointer(
      child: Padding(
        padding: const EdgeInsets.only(left: 16, bottom: 16),
        child: Column(
          mainAxisAlignment: MainAxisAlignment.end,
          crossAxisAlignment: CrossAxisAlignment.start,
          children: [
            _bar('1 ${effectLabels[0]}', p.slider1, Colors.red),
            _bar('2 ${effectLabels[1]}', p.slider2, Colors.orange),
            _bar('3 ${effectLabels[2]}', p.slider3, Colors.amber),
            _bar('4 ${effectLabels[3]}', p.slider4, Colors.yellow),
            _bar('5 ${effectLabels[4]}', p.slider5, Colors.green),
            _bar('6 ${effectLabels[5]}', p.slider6, Colors.cyan),
            _bar('7 ${effectLabels[6]}', p.slider7, Colors.blue),
            _bar('8 ${effectLabels[7]}', p.slider8, Colors.purple),
          ],
        ),
      ),
    );
  }

  Widget _bar(String label, double value, Color color) {
    return Padding(
      padding: const EdgeInsets.only(bottom: 4),
      child: Row(
        children: [
          SizedBox(
            width: 150,
            child: Text(
              label,
              style: TextStyle(
                color: Colors.white.withValues(alpha: 0.7),
                fontSize: 12,
                fontFamily: 'monospace',
              ),
            ),
          ),
          Expanded(
            child: Container(
              height: 8,
              decoration: BoxDecoration(
                color: Colors.white.withValues(alpha: 0.1),
                borderRadius: BorderRadius.circular(4),
              ),
              child: FractionallySizedBox(
                alignment: Alignment.centerLeft,
                widthFactor: value.clamp(0.0, 1.0),
                child: Container(
                  decoration: BoxDecoration(
                    color: color.withValues(alpha: 0.8),
                    borderRadius: BorderRadius.circular(4),
                  ),
                ),
              ),
            ),
          ),
          const SizedBox(width: 8),
          SizedBox(
            width: 40,
            child: Text(
              (value * 127).round().toString(),
              style: TextStyle(
                color: Colors.white.withValues(alpha: 0.5),
                fontSize: 10,
                fontFamily: 'monospace',
              ),
              textAlign: TextAlign.right,
            ),
          ),
        ],
      ),
    );
  }
}
