import 'dart:async';
import 'dart:typed_data';
import 'package:audioplayers/audioplayers.dart';

class PcmAudioPlayer {
  final AudioPlayer _player = AudioPlayer();
  bool _ready = false;
  bool _flushing = false;

  final List<_PendingHit> _pending = [];
  static const int _rate = 44100;
  Timer? _flushTimer;

  Future<void> init({int poolSize = 8}) async {
    if (_ready) return;
    _player.setReleaseMode(ReleaseMode.stop);
    _ready = true;
  }

  void playWav(Uint8List wavBytes) {
    if (!_ready) return;
    try {
      final pcm = _wavToFloat64(wavBytes);
      if (pcm.isEmpty) return;
    _pending.add(_PendingHit(pcm));
    _flushTimer?.cancel();
    _flushTimer = Timer(const Duration(milliseconds: 8), () {
      if (_flushing) return;
      _flushing = true;
      _flushPending().whenComplete(() => _flushing = false);
    });
    } catch (_) {}
  }

  Float64List _wavToFloat64(Uint8List wav) {
    try {
      if (wav.length < 46) return Float64List(0);
      final byteData = ByteData.sublistView(wav);
      final dataSize = byteData.getUint32(40, Endian.little);
      if (dataSize < 2 || dataSize > wav.length - 44) return Float64List(0);
      final frames = dataSize ~/ 2;
      if (frames == 0) return Float64List(0);
      final out = Float64List(frames);
      for (int i = 0; i < frames; i++) {
        final sample = byteData.getInt16(44 + i * 2, Endian.little);
        out[i] = sample / 32768.0;
      }
      return out;
    } catch (_) {
      return Float64List(0);
    }
  }

  Future<void> _flushPending() async {
    if (_pending.isEmpty) return;

    final hits = List<_PendingHit>.from(_pending);
    _pending.clear();

    try {
      int maxLen = 0;
      for (final hit in hits) {
        if (hit.samples.length > maxLen) maxLen = hit.samples.length;
      }
      if (maxLen == 0) return;

      final mix = Float64List(maxLen);
      for (final hit in hits) {
        for (int i = 0; i < hit.samples.length && i < maxLen; i++) {
          mix[i] += hit.samples[i] * 0.8;
        }
      }

      double peak = 0.01;
      for (int i = 0; i < maxLen; i++) {
        final a = mix[i].abs();
        if (a > peak) peak = a;
      }
      final gain = 0.9 / peak;
      for (int i = 0; i < maxLen; i++) {
        mix[i] = (mix[i] * gain).clamp(-1.0, 1.0);
      }

      final int16 = Int16List(maxLen);
      for (int i = 0; i < maxLen; i++) {
        int16[i] = (mix[i] * 32767.0).round().clamp(-32768, 32767);
      }

      final wav = _int16ToWav(int16);
      if (wav.isEmpty) return;

      await _player.stop();
      await _player.play(BytesSource(wav));
    } catch (_) {}
  }

  Uint8List _int16ToWav(Int16List pcm) {
    try {
      final ds = pcm.length * 2;
      if (ds < 2) return Uint8List(0);
      final fs = 44 + ds;
      final wav = Uint8List(fs);
      final bd = ByteData.sublistView(wav);
      bd.setUint32(0, 0x46464952, Endian.big);
      bd.setUint32(4, fs - 8, Endian.little);
      bd.setUint32(8, 0x45564157, Endian.big);
      bd.setUint32(12, 0x20746D66, Endian.big);
      bd.setUint32(16, 16, Endian.little);
      bd.setUint16(20, 1, Endian.little);
      bd.setUint16(22, 1, Endian.little);
      bd.setUint32(24, _rate, Endian.little);
      bd.setUint32(28, _rate * 2, Endian.little);
      bd.setUint16(32, 2, Endian.little);
      bd.setUint16(34, 16, Endian.little);
      bd.setUint32(36, 0x61746164, Endian.big);
      bd.setUint32(40, ds, Endian.little);
      for (int i = 0; i < pcm.length; i++) {
        bd.setInt16(44 + i * 2, pcm[i], Endian.little);
      }
      return wav;
    } catch (_) {
      return Uint8List(0);
    }
  }

  Future<void> dispose() async {
    _flushTimer?.cancel();
    try {
      await _player.stop();
      await _player.dispose();
    } catch (_) {}
    _ready = false;
  }
}

class _PendingHit {
  final Float64List samples;
  _PendingHit(this.samples);
}
