enum VisualType { universal, drum, instrument }

class VisualPreset {
  final String id;
  final String name;
  final String author;
  final String version;
  final String description;
  final String shaderAssetPath;
  final String? previewPath;
  final Map<String, VisualParam> params;
  final bool isBuiltIn;
  final VisualType visualType;

  const VisualPreset({
    required this.id,
    required this.name,
    required this.author,
    required this.version,
    required this.description,
    required this.shaderAssetPath,
    this.previewPath,
    required this.params,
    this.isBuiltIn = false,
    this.visualType = VisualType.universal,
  });

  static final List<VisualPreset> builtInPresets = [
    const VisualPreset(
      id: 'default',
      name: 'Grid Typography',
      author: 'SyntShader',
      version: '1.0',
      description: 'Monochrome grid typography. Procedural character blocks with recursive subdivision, scroll, and MIDI-reactive bursts.',
      shaderAssetPath: 'assets/shaders/default.frag',
      params: {},
      isBuiltIn: true,
    ),
    const VisualPreset(
      id: 'waves',
      name: 'Waveforms',
      author: 'SyntShader',
      version: '1.0',
      description: 'Reactive waveform patterns driven by MIDI note pitch and velocity.',
      shaderAssetPath: 'assets/shaders/waves.frag',
      params: {},
      isBuiltIn: true,
    ),
  ];

  static VisualPreset? byId(String id) {
    try {
      return builtInPresets.firstWhere((p) => p.id == id);
    } catch (_) {
      return null;
    }
  }
}

class VisualParam {
  final String uniform;
  final String name;
  final double defaultValue;
  final double min;
  final double max;

  const VisualParam({
    required this.uniform,
    required this.name,
    required this.defaultValue,
    required this.min,
    required this.max,
  });
}
