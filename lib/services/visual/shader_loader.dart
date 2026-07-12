import 'dart:convert';
import 'dart:io';
import 'package:archive/archive.dart';
import 'package:syntshader/models/visual_preset.dart';

class ShaderLoader {
  Future<VisualPreset> loadSyntshaderFile(String filePath) async {
    final file = File(filePath);
    final bytes = await file.readAsBytes();
    final archive = ZipDecoder().decodeBytes(bytes);

    ManifestData? manifest;
    String? shaderCode;


    for (final entry in archive) {
      if (entry.name == 'manifest.json') {
        final content = utf8.decode(entry.content as List<int>);
        manifest = ManifestData.fromJson(jsonDecode(content));
      } else if (entry.name.endsWith('.frag')) {
        shaderCode = utf8.decode(entry.content as List<int>);
      } else if (entry.name == 'preview.png') {
        // preview image extracted (stored for later use)
      }
    }

    if (manifest == null || shaderCode == null) {
      throw Exception('Invalid .syntshader file: missing manifest or shader');
    }

    return VisualPreset(
      id: filePath.split('/').last.replaceAll('.syntshader', ''),
      name: manifest.name,
      author: manifest.author,
      version: manifest.version,
      description: manifest.description,
      shaderAssetPath: filePath,
      visualType: manifest.visualType,
      params: {
        for (final p in manifest.parameters)
          p.uniform: VisualParam(
            uniform: p.uniform,
            name: p.name,
            defaultValue: p.defaultValue,
            min: p.min,
            max: p.max,
          ),
      },
    );
  }
}

class ManifestData {
  final String formatVersion;
  final String name;
  final String author;
  final String version;
  final String description;
  final String shader;
  final String? preview;
  final VisualType visualType;
  final List<ManifestParameter> parameters;

  const ManifestData({
    required this.formatVersion,
    required this.name,
    required this.author,
    required this.version,
    required this.description,
    required this.shader,
    this.preview,
    this.visualType = VisualType.universal,
    required this.parameters,
  });

  factory ManifestData.fromJson(Map<String, dynamic> json) {
    return ManifestData(
      formatVersion: json['format_version'] as String,
      name: json['name'] as String,
      author: json['author'] as String,
      version: json['version'] as String,
      description: json['description'] as String? ?? '',
      shader: json['shader'] as String,
      preview: json['preview'] as String?,
      visualType: switch (json['visual_type'] as String?) {
        'drum' => VisualType.drum,
        'instrument' => VisualType.instrument,
        _ => VisualType.universal,
      },
      parameters: (json['parameters'] as List)
          .map((p) => ManifestParameter.fromJson(p as Map<String, dynamic>))
          .toList(),
    );
  }
}

class ManifestParameter {
  final String uniform;
  final String name;
  final double defaultValue;
  final double min;
  final double max;

  const ManifestParameter({
    required this.uniform,
    required this.name,
    required this.defaultValue,
    required this.min,
    required this.max,
  });

  factory ManifestParameter.fromJson(Map<String, dynamic> json) {
    return ManifestParameter(
      uniform: json['uniform'] as String,
      name: json['name'] as String,
      defaultValue: (json['default'] as num).toDouble(),
      min: (json['min'] as num).toDouble(),
      max: (json['max'] as num).toDouble(),
    );
  }
}
