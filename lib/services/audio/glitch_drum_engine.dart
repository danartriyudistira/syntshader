import 'dart:math';
import 'dart:convert';
import 'dart:typed_data';

class GlitchDrumEngine {
  final Random _rng = Random();
  static const int sampleRate = 44100;
  static const pi2 = 6.283185307;

  final Map<int, Uint8List> _cache = {};

  Uint8List generateSample(int midiNote, double velocity) {
    final cacheKey = (midiNote * 100 + (velocity * 10).round());
    if (_cache.containsKey(cacheKey)) return _cache[cacheKey]!;

    final sample = _generate(midiNote, velocity.clamp(0.0, 1.0));
    if (sample.length < sampleRate ~/ 200) return sample;
    _cache[cacheKey] = sample;
    return sample;
  }

  Uint8List _generate(int note, double vel) {
    final dur = _dur(note);
    final len = (sampleRate * dur).ceil();
    final buf = Float64List(len);

    if (note >= 35 && note <= 81) {
      switch (note) {
        case 35: case 36: _kick(buf, vel, note == 35 ? 0.85 : 1.0); break;
        case 37: _rimshot(buf, vel); break;
        case 38: case 40: _snare(buf, vel); break;
        case 39: _clap(buf, vel); break;
        case 41: case 43: case 45: case 47: case 48: _tom(buf, vel, note); break;
        case 42: _hhClosed(buf, vel); break;
        case 44: _hhPedal(buf, vel); break;
        case 46: _hhOpen(buf, vel); break;
        case 49: case 57: _crash(buf, vel); break;
        case 50: _tomHi(buf, vel); break;
        case 51: case 59: _ride(buf, vel, note == 59 ? 0.65 : 1.0); break;
        case 52: _chinaCrash(buf, vel); break;
        case 53: _rideBell(buf, vel); break;
        case 54: _tambourine(buf, vel); break;
        case 55: _splash(buf, vel); break;
        case 56: _cowbell(buf, vel); break;
        case 58: _vibraslap(buf, vel); break;
        case 60: case 61: _bongo(buf, vel, note == 61 ? 1.3 : 1.0); break;
        case 62: case 63: case 64: _conga(buf, vel, note); break;
        case 65: case 66: _timbale(buf, vel, note == 66 ? 1.4 : 1.0); break;
        case 67: _agogo(buf, vel); break;
        case 68: _cabasa(buf, vel); break;
        case 69: case 70: _maraca(buf, vel); break;
        case 71: case 72: _whistle(buf, vel, note == 72 ? 1.6 : 1.0); break;
        case 73: case 74: _guiro(buf, vel, note == 74 ? 1.3 : 1.0); break;
        case 75: _claves(buf, vel); break;
        case 76: _woodHi(buf, vel); break;
        case 77: _woodLo(buf, vel); break;
        case 78: _cuicaHi(buf, vel); break;
        case 79: _cuicaLo(buf, vel); break;
        case 80: case 81: _triangle(buf, vel, note == 81 ? 0.65 : 1.0); break;
        default: _fmPerc(buf, vel, note);
      }
    } else {
      _fmPerc(buf, vel, note);
    }

    _glitch(buf, vel, note);
    _normalize(buf);
    return _float64ToInt16(buf);
  }

  double _dur(int note) {
    if (note == 36 || note == 35) return 0.35;
    if (note == 42 || note == 44) return 0.07;
    if (note == 46) return 0.30;
    if (note == 39) return 0.22;
    if (note == 49 || note == 57) return 0.90;
    if (note == 51 || note == 59) return 0.70;
    if (note == 52 || note == 55) return 0.50;
    if (note >= 62 && note <= 64) return 0.28;
    if (note >= 78 && note <= 79) return 0.20;
    return 0.16;
  }

  void _kick(Float64List b, double v, double scale) {
    final fs = 150.0 + v * 80.0;
    final fe = 35.0 + v * 15.0;
    final dec = 12.0 + v * 8.0;
    final nm = 0.3 + v * 0.3;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final env = exp(-t * dec);
      final f = fs + (fe - fs) * (1.0 - exp(-t * 25.0));
      final tone = sin((f * t) % 1.0 * pi2) * max(0.0, 1.0 - t * 2.0);
      final noise = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 30.0);
      final click = sin(t * 1000.0 * pi2) * exp(-t * 200.0) * 0.3;
      b[i] = (tone * (1.0 - nm) + noise * nm + click) * env * v * scale;
    }
  }

  void _snare(Float64List b, double v) {
    final tf = 180.0 + v * 60.0;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final tone = sin(tf * t * pi2) * exp(-t * 18.0) * 0.55;
      final noise = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 14.0) * 0.75;
      b[i] = (tone + noise) * v;
    }
  }

  void _clap(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      double s = 0.0;
      for (int tap = 0; tap < 5; tap++) {
        final d = tap * 0.028;
        if (t < d) continue;
        s += (_rng.nextDouble() * 2.0 - 1.0) * exp(-(t - d) * 18.0) * (1.0 - tap * 0.14);
      }
      b[i] = s * 0.45 * v;
    }
  }

  void _rimshot(Float64List b, double v) {
    final f = 800.0 + v * 400.0;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (sin(f * t * pi2) * exp(-t * 35.0) * 0.5 +
               (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 55.0) * 0.25 +
               sin(t * 3000.0 * pi2) * exp(-t * 400.0) * 0.2) * v;
    }
  }

  void _hhClosed(Float64List b, double v) {
    double li = 0, lo = 0;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final n = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 40.0);
      lo = 0.995 * (lo + n - li);
      li = n;
      b[i] = lo * v * 0.35;
    }
  }

  void _hhPedal(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 55.0) * v * 0.2;
    }
  }

  void _hhOpen(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final noise = _rng.nextDouble() * 2.0 - 1.0;
      final env = exp(-t * 4.5) * (0.5 + sin(t * 7.0 * pi2) * 0.2);
      b[i] = noise * env * v * 0.3;
    }
  }

  void _crash(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final n = (_rng.nextDouble() * 2.0 - 1.0);
      final env = exp(-t * 2.5);
      final ring = sin(800.0 * t * pi2) * exp(-t * 1.5) * 0.3;
      b[i] = (n * 0.6 + ring) * env * v * 0.35;
    }
  }

  void _ride(Float64List b, double v, double scale) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final tone = sin(1200.0 * t * pi2) * exp(-t * 3.0) * 0.4;
      final noise = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 4.0) * 0.3;
      b[i] = (tone + noise) * v * scale;
    }
  }

  void _chinaCrash(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final n = _rng.nextDouble() * 2.0 - 1.0;
      final env = exp(-t * 3.0);
      b[i] = n * env * v * 0.4;
    }
  }

  void _rideBell(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(2200.0 * t * pi2) * exp(-t * 7.0) * v * 0.45;
    }
  }

  void _tambourine(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final n = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 25.0);
      final jingle = sin(4000.0 * t * pi2) * exp(-t * 15.0) * 0.3;
      b[i] = (n * 0.6 + jingle) * v * 0.35;
    }
  }

  void _splash(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 6.0) * v * 0.3;
    }
  }

  void _cowbell(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (sin(900.0 * t * pi2) * 0.5 + sin(1500.0 * t * pi2) * 0.3 + sin(2300.0 * t * pi2) * 0.2) * exp(-t * 10.0) * v * 0.5;
    }
  }

  void _vibraslap(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      double s = 0.0;
      for (int j = 0; j < 8; j++) {
        s += (_rng.nextDouble() * 2.0 - 1.0) * exp(-max(0.0, t - j * 0.015) * 35.0) * (1.0 - j * 0.1);
      }
      b[i] = s * 0.25 * v;
    }
  }

  void _bongo(Float64List b, double v, double scale) {
    final f = 350.0 * scale;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(f * t * pi2) * exp(-t * 15.0) * v * 0.6;
    }
  }

  void _conga(Float64List b, double v, int note) {
    final f = 150.0 + (note - 62) * 60.0;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(f * t * pi2 * (1.0 - t * 2.0).clamp(0.0, 1.0)) * exp(-t * 12.0) * v * 0.5;
    }
  }

  void _timbale(Float64List b, double v, double scale) {
    final f = 220.0 * scale;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(f * t * pi2) * exp(-t * 14.0) * v * 0.5;
    }
  }

  void _agogo(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (sin(1800.0 * t * pi2) * 0.5 + sin(1200.0 * t * pi2) * 0.5) * exp(-t * 25.0) * v * 0.5;
    }
  }

  void _cabasa(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final hush = (_rng.nextDouble() * 2.0 - 1.0);
      final env = exp(-t * 15.0) * (0.6 + sin(t * 40.0 * pi2) * 0.3);
      b[i] = hush * env * v * 0.3;
    }
  }

  void _maraca(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (_rng.nextDouble() * 2.0 - 1.0) * exp(-t * 18.0) * (0.5 + sin(t * 30.0 * pi2) * 0.3) * v * 0.3;
    }
  }

  void _whistle(Float64List b, double v, double scale) {
    final f = 1200.0 * scale;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (sin(f * t * pi2) + sin(f * 1.5 * t * pi2) * 0.4) * exp(-t * 12.0) * v * 0.35;
    }
  }

  void _guiro(Float64List b, double v, double scale) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = (_rng.nextDouble() * 2.0 - 1.0) * sin(t * 80.0 * pi2 * scale).abs() * exp(-t * 10.0) * v * 0.35;
    }
  }

  void _claves(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(2500.0 * t * pi2) * exp(-t * 40.0) * v * 0.6;
    }
  }

  void _woodHi(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(2800.0 * t * pi2) * exp(-t * 50.0) * v * 0.5;
    }
  }

  void _woodLo(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(1500.0 * t * pi2) * exp(-t * 35.0) * v * 0.5;
    }
  }

  void _cuicaHi(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final env = exp(-t * 8.0);
      b[i] = (_rng.nextDouble() * 2.0 - 1.0) * env * v * 0.3;
    }
  }

  void _cuicaLo(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final env = exp(-t * 6.0);
      b[i] = (_rng.nextDouble() * 2.0 - 1.0) * env * v * 0.25;
    }
  }

  void _triangle(Float64List b, double v, double scale) {
    final f = 3200.0 * scale;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(f * t * pi2) * exp(-t * 8.0) * v * 0.5;
    }
  }

  void _fmPerc(Float64List b, double v, int note) {
    final f = 440.0 * pow(2.0, (note - 69) / 12.0);
    final mr = 3.0 + _rng.nextDouble() * 5.0;
    final mi = v * 8.0;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      final env = exp(-t * (6.0 + v * 8.0));
      final mod = sin(f * mr * t * pi2) * mi * env;
      b[i] = sin((f * t + mod) * pi2) * env * v * 0.4;
    }
  }

  void _tom(Float64List b, double v, int note) {
    final base = [120, 140, 160, 180, 200, 250];
    final idx = (note - 41).clamp(0, base.length - 1);
    final f = base[idx] + v * 40.0;
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(f * t * pi2 * (1.0 - t * 2.5).clamp(0.0, 1.0)) * exp(-t * 9.0) * v * 0.6;
    }
  }

  void _tomHi(Float64List b, double v) {
    for (int i = 0; i < b.length; i++) {
      final t = i / sampleRate;
      b[i] = sin(300.0 * t * pi2 * (1.0 - t * 3.0).clamp(0.0, 1.0)) * exp(-t * 10.0) * v * 0.55;
    }
  }

  void _glitch(Float64List b, double v, int note) {
    if (v < 0.4) return;
    final bits = max(2.0, (1.0 - v) * 14.0 + 2.0);
    final steps = pow(2.0, bits);
    for (int i = 0; i < b.length; i++) {
      b[i] = (b[i] * steps).round() / steps;
    }
    if (v > 0.7 && note % 3 == 0) {
      final stretch = (v * 0.3).clamp(0.0, 0.4);
      final outLen = (b.length * (1.0 + stretch)).round();
      final stretched = Float64List(outLen);
      for (int i = 0; i < outLen; i++) {
        final si = (i / (1.0 + stretch)).round();
        stretched[i] = si < b.length ? b[si] : 0.0;
      }
      final minL = min(b.length, stretched.length);
      for (int i = 0; i < minL; i++) {
        b[i] = b[i] * 0.4 + stretched[i] * 0.6;
      }
    }
  }

  void _normalize(Float64List b) {
    double p = 0.01;
    for (int i = 0; i < b.length; i++) {
      final a = b[i].abs();
      if (a > p) p = a;
    }
    final g = 0.85 / p;
    for (int i = 0; i < b.length; i++) {
      b[i] = (b[i] * g).clamp(-1.0, 1.0);
    }
  }

  Uint8List _float64ToInt16(Float64List s) {
    final o = Int16List(s.length);
    for (int i = 0; i < s.length; i++) {
      o[i] = (s[i] * 32767.0).round().clamp(-32768, 32767);
    }
    return o.buffer.asUint8List();
  }

  Uint8List toWav(Uint8List pcm) {
    final ds = pcm.length;
    final fs = 44 + ds;
    final w = BytesBuilder();
    w.add(utf8.encode('RIFF'));
    w.add(_i32(fs));
    w.add(utf8.encode('WAVE'));
    w.add(utf8.encode('fmt '));
    w.add(_i32(16));
    w.add(_i16(1));
    w.add(_i16(1));
    w.add(_i32(sampleRate));
    w.add(_i32(sampleRate * 2));
    w.add(_i16(2));
    w.add(_i16(16));
    w.add(utf8.encode('data'));
    w.add(_i32(ds));
    w.add(pcm);
    return w.toBytes();
  }

  Uint8List _i32(int v) => Uint8List(4)..buffer.asByteData().setInt32(0, v, Endian.little);
  Uint8List _i16(int v) => Uint8List(2)..buffer.asByteData().setInt16(0, v, Endian.little);
}
