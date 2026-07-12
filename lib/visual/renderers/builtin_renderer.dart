import 'dart:typed_data';
import 'dart:ui' as ui;

class BuiltinRenderer {
  final Map<String, ui.FragmentProgram> _cache = {};

  Future<ui.FragmentProgram> loadShader(String assetPath) async {
    if (_cache.containsKey(assetPath)) return _cache[assetPath]!;
    final program = await ui.FragmentProgram.fromAsset(assetPath);
    _cache[assetPath] = program;
    return program;
  }

  Future<ui.FragmentShader> createShader(
    String assetPath,
    Float32List uniforms,
  ) async {
    final program = await loadShader(assetPath);
    final shader = program.fragmentShader();
    for (int i = 0; i < uniforms.length; i++) {
      shader.setFloat(i, uniforms[i]);
    }
    return shader;
  }

  void clearCache() {
    _cache.clear();
  }

  bool hasShader(String assetPath) => _cache.containsKey(assetPath);
}
