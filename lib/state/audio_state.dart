import 'dart:async';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/models/midi_event.dart';
import 'package:syntshader/services/audio/glitch_drum_engine.dart';
import 'package:syntshader/services/audio/pcm_audio_player.dart';
import 'package:syntshader/services/audio/synth_engine.dart';
import 'package:syntshader/services/midi/cross_platform_midi.dart';
import 'package:syntshader/services/midi/midi_service.dart';
import 'package:syntshader/state/providers.dart';

class AudioStateNotifier extends StateNotifier<AudioState> {
  final MidiService _midiService;
  final CrossPlatformMidiAdapter _xpMidi;
  final SynthEngine _synth = SynthEngine();
  final GlitchDrumEngine _drum = GlitchDrumEngine();
  final PcmAudioPlayer _player = PcmAudioPlayer();

  StreamSubscription<MidiEvent>? _midiSub;
  StreamSubscription<MidiEvent>? _xpMidiSub;

  AudioStateNotifier(this._midiService, this._xpMidi)
      : super(const AudioState());

  Future<void> initAudio() async {
    if (state.status != AudioStatus.uninitialized) return;
    state = state.copyWith(status: AudioStatus.initializing);
    try {
      await _player.init(poolSize: 8);
      state = state.copyWith(status: AudioStatus.drumReady);
    } catch (e) {
      state = state.copyWith(status: AudioStatus.error, error: e.toString());
    }
  }

  Future<void> startMidiBridge() async {
    _midiSub?.cancel();
    _midiSub = _midiService.midiEvents.listen(_onMidiEvent);

    if (_xpMidi.isAvailable) {
      _xpMidiSub?.cancel();
      try {
        await _xpMidi.start();
        _xpMidiSub = _xpMidi.midiEvents.listen(_onMidiEvent);
      } catch (_) {}
    }

    if (state.selectedDeviceId == null && _xpMidi.connectedDevices.isNotEmpty) {
      selectDevice(_xpMidi.connectedDevices.first.id);
    }
  }

  void stopMidiBridge() {
    _midiSub?.cancel();
    _xpMidiSub?.cancel();
    _xpMidi.stop();
  }

  void _onMidiEvent(MidiEvent event) {
    switch (event.type) {
      case MidiEventType.noteOn:
        _handleNote(event);
        break;
      case MidiEventType.noteOff:
        if (_synth.isInitialized) {
          _synth.noteOff(channel: event.channel, key: event.note);
        }
        break;
      case MidiEventType.controlChange:
        if (_synth.isInitialized) {
          _synth.controlChange(
            channel: event.channel,
            controller: event.controller,
            value: event.value,
          );
        }
        break;
      default:
        break;
    }
  }

  void _handleNote(MidiEvent event) {
    if (state.selectedDeviceId != null &&
        event.deviceId != state.selectedDeviceId) {
      return;
    }

    if (event.channel == state.drumChannel) {
      _triggerDrum(event.note, event.velocity);
    }

    if (_synth.isInitialized && event.channel != state.drumChannel) {
      _synth.noteOn(
        channel: event.channel,
        key: event.note,
        velocity: event.velocity,
      );
    }
  }

  void _triggerDrum(int note, int velocity) {
    try {
      final pcm = _drum.generateSample(note, velocity / 127.0);
      if (pcm.isEmpty) return;
      final wav = _drum.toWav(pcm);
      _player.playWav(wav);
    } catch (_) {}
  }

  Future<void> selectInstrument(int channel, int program, {int bank = 0}) async {
    await _synth.selectInstrument(
      sfId: 1, program: program, channel: channel, bank: bank,
    );
    final newInstruments =
        Map<int, AudioInstrument>.from(state.channelInstruments);
    newInstruments[channel] = AudioInstrument(program: program, bank: bank);
    state = state.copyWith(channelInstruments: newInstruments);
  }

  Future<void> setMasterGain(double gain) async {
    await _synth.setMasterGain(gain);
    state = state.copyWith(masterGain: gain);
  }

  Future<void> panic() async {
    await _synth.panic();
  }

  void selectDevice(int deviceId) {
    state = state.copyWith(selectedDeviceId: deviceId);
  }

  void setDrumChannel(int channel) {
    state = state.copyWith(drumChannel: channel.clamp(0, 15));
  }

  void setDrumMode(bool on) {
    state = state.copyWith(drumMode: on);
  }

  void setSceneChannel(int ch) {
    state = state.copyWith(sceneChannel: ch.clamp(0, 15));
  }

  @override
  void dispose() {
    _midiSub?.cancel();
    _xpMidiSub?.cancel();
    _xpMidi.stop();
    _synth.dispose();
    _player.dispose();
    super.dispose();
  }
}

enum AudioStatus {
  uninitialized,
  initializing,
  ready,
  drumReady,
  loadingSoundfont,
  loaded,
  error,
}

class AudioInstrument {
  final int program;
  final int bank;
  const AudioInstrument({required this.program, this.bank = 0});
}

class AudioState {
  final AudioStatus status;
  final String? soundfontPath;
  final String? error;
  final double masterGain;
  final Map<int, AudioInstrument> channelInstruments;
  final int? selectedDeviceId;
  final int drumChannel;
  final bool drumMode;
  final int sceneChannel;

  const AudioState({
    this.status = AudioStatus.uninitialized,
    this.soundfontPath,
    this.error,
    this.masterGain = 1.0,
    this.channelInstruments = const {},
    this.selectedDeviceId,
    this.drumChannel = 9,
    this.drumMode = false,
    this.sceneChannel = 0,
  });

  bool get isLoaded =>
      status == AudioStatus.loaded ||
      status == AudioStatus.ready ||
      status == AudioStatus.drumReady;

  AudioState copyWith({
    AudioStatus? status,
    String? soundfontPath,
    String? error,
    double? masterGain,
    Map<int, AudioInstrument>? channelInstruments,
    int? selectedDeviceId,
    int? drumChannel,
    bool? drumMode,
    int? sceneChannel,
  }) {
    return AudioState(
      status: status ?? this.status,
      soundfontPath: soundfontPath ?? this.soundfontPath,
      error: error ?? this.error,
      masterGain: masterGain ?? this.masterGain,
      channelInstruments:
          channelInstruments ?? this.channelInstruments,
      selectedDeviceId: selectedDeviceId ?? this.selectedDeviceId,
      drumChannel: drumChannel ?? this.drumChannel,
      drumMode: drumMode ?? this.drumMode,
      sceneChannel: sceneChannel ?? this.sceneChannel,
    );
  }
}

final audioStateProvider =
    StateNotifierProvider<AudioStateNotifier, AudioState>((ref) {
  final service = ref.watch(midiServiceProvider);
  final xpMidi = ref.watch(crossPlatformMidiProvider);
  return AudioStateNotifier(service, xpMidi);
});
