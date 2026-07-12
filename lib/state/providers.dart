import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/services/midi/midi_service.dart';
import 'package:syntshader/services/midi/cross_platform_midi.dart';

final midiServiceProvider = Provider<MidiService>((ref) {
  final service = MidiService();
  ref.onDispose(() => service.stop());
  return service;
});

final crossPlatformMidiProvider = Provider<CrossPlatformMidiAdapter>((ref) {
  final adapter = CrossPlatformMidiAdapter();
  ref.onDispose(() => adapter.stop());
  return adapter;
});
