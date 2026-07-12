import 'dart:typed_data';
import 'package:flutter/services.dart';

class ExternalRenderer {
  static const MethodChannel _channel =
      MethodChannel('com.syntetika.syntshader/external_renderer');

  Future<int> createTexture(int width, int height) async {
    final result = await _channel.invokeMethod('createTexture', {
      'width': width,
      'height': height,
    });
    return result as int;
  }

  Future<void> loadShader(int textureId, String shaderSource) async {
    await _channel.invokeMethod('loadShader', {
      'textureId': textureId,
      'shaderSource': shaderSource,
    });
  }

  Future<void> updateUniforms(int textureId, Float32List uniforms) async {
    await _channel.invokeMethod('updateUniforms', {
      'textureId': textureId,
      'uniforms': uniforms,
    });
  }

  Future<void> renderFrame(int textureId) async {
    await _channel.invokeMethod('renderFrame', {
      'textureId': textureId,
    });
  }

  Future<void> disposeTexture(int textureId) async {
    await _channel.invokeMethod('disposeTexture', {
      'textureId': textureId,
    });
  }
}
