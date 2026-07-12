import 'package:syntshader/models/visual_params.dart';

const kEffectNames = <int, String>{
  0: 'invert',
  1: 'glitch',
  2: 'roll',
  3: 'vhs',
  4: 'wave',
  5: 'chromatic',
  6: 'color_shift',
  7: 'kaleido',
};

(double intensity, String name) resolveEffect(int sliderIndex, double value) {
  final name = kEffectNames[sliderIndex]!;
  if (value <= 0.0) return (0.0, 'none');
  return (value, name);
}

Map<String, double> computeActiveEffects(VisualParams params) {
  final map = <String, double>{};
  for (int i = 0; i < 8; i++) {
    final v = params.getSlider(i + 1);
    final (intensity, name) = resolveEffect(i, v);
    if (name != 'none') map[name] = intensity;
  }
  return map;
}
