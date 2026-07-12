import 'dart:async';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/models/midi_event.dart';
import 'package:syntshader/models/visual_params.dart';
import 'package:syntshader/models/cc_mapping.dart';
import 'package:syntshader/services/midi/midi_service.dart';
import 'package:syntshader/services/midi/cross_platform_midi.dart';
import 'package:syntshader/state/providers.dart';

class MidiStateNotifier extends StateNotifier<MidiState> {
  final MidiService _midiService;
  final CrossPlatformMidiAdapter _xpMidi;
  StreamSubscription<MidiEvent>? _midiSub;
  StreamSubscription<MidiEvent>? _xpMidiSub;
  StreamSubscription<double>? _bpmSub;

  void Function(int presetIndex)? onNoteSceneSwitch;

  MidiStateNotifier(this._midiService, this._xpMidi)
      : super(const MidiState()) {
    _midiSub = _midiService.midiEvents.listen(_onMidiEvent);
    _xpMidiSub = _xpMidi.midiEvents.listen(_onMidiEvent);
    _bpmSub = _midiService.bpmStream.listen(_onBpm);
  }

  @override
  void dispose() {
    _midiSub?.cancel();
    _xpMidiSub?.cancel();
    _bpmSub?.cancel();
    super.dispose();
  }

  void _onBpm(double bpm) {
    state = state.copyWith(bpm: bpm);
  }

  void _onMidiEvent(MidiEvent event) {
    switch (event.type) {
      case MidiEventType.noteOn:
        _handleNoteOn(event);
        break;
      case MidiEventType.noteOff:
        _handleNoteOff(event);
        break;
      case MidiEventType.controlChange:
        _handleCC(event);
        break;
      default:
        break;
    }
  }

  static const int drumChannel = 9;

  void _handleNoteOn(MidiEvent event) {
    final normalizedPitch = event.note / 127.0;
    final now = DateTime.now();
    final isDrum = event.channel == drumChannel;

    if (state.drumMode && !isDrum) {
      _switchScene(event.note);
    }

    if (isDrum) {
      state = state.copyWith(
        recentDrumTriggers: [
          NoteTrigger(
            note: event.note,
            normalizedPitch: normalizedPitch,
            velocity: event.velocity / 127.0,
            channel: event.channel,
            triggeredAt: now,
            type: TriggerType.drum,
          ),
          ...state.recentDrumTriggers.take(7),
        ],
        lastNoteOn: event,
      );
      return;
    }

    final note = ActiveNote(
      note: event.note,
      normalizedPitch: normalizedPitch,
      velocity: event.velocity / 127.0,
      channel: event.channel,
      triggeredAt: now,
    );

    final exists = state.activeNotes
        .any((n) => n.note == event.note && n.channel == event.channel);

    final newNotes = exists
        ? state.activeNotes
        : List<ActiveNote>.from(state.activeNotes)..add(note);

    state = state.copyWith(
      activeNotes: newNotes,
      recentTriggers: [
        NoteTrigger(
          note: event.note,
          normalizedPitch: normalizedPitch,
          velocity: event.velocity / 127.0,
          channel: event.channel,
          triggeredAt: now,
          type: TriggerType.instrument,
        ),
        ...state.recentTriggers.take(7),
      ],
      lastNoteOn: event,
    );
  }

  void _switchScene(int note) {
    const sceneMap = {48: 0, 50: 1, 52: 2, 53: 3, 55: 4};
    final idx = sceneMap[note];
    if (idx != null) {
      onNoteSceneSwitch?.call(idx);
    } else {
      onNoteSceneSwitch?.call(-1);
    }
  }

  void _handleNoteOff(MidiEvent event) {
    final newNotes = state.activeNotes
        .where((n) => n.note != event.note || n.channel != event.channel)
        .toList();
    state = state.copyWith(activeNotes: newNotes);
  }

  void _handleCC(MidiEvent event) {
    if (event.channel != state.ccChannel) return;

    final mapping = state.ccMapping;
    final slider = mapping.whichSlider(event.controller);
    if (slider != null) {
      final normalizedValue = event.value / 127.0;
      final newParams = state.visualParams.updateSlider(slider, normalizedValue);
      state = state.copyWith(visualParams: newParams);
    }
  }

  void updateCCMapping(CCMapping mapping) {
    state = state.copyWith(ccMapping: mapping);
  }

  void setDrumMode(bool on) {
    state = state.copyWith(drumMode: on);
  }

  void setSceneChannel(int ch) {
    state = state.copyWith(sceneChannel: ch.clamp(0, 15));
  }

  void setCcChannel(int ch) {
    state = state.copyWith(ccChannel: ch.clamp(0, 15));
  }

  void reset() {
    state = const MidiState();
  }
}

class MidiState {
  final VisualParams visualParams;
  final CCMapping ccMapping;
  final List<ActiveNote> activeNotes;
  final List<NoteTrigger> recentTriggers;
  final List<NoteTrigger> recentDrumTriggers;
  final MidiEvent? lastNoteOn;
  final double bpm;
  final bool drumMode;
  final int sceneChannel;
  final int ccChannel;

  const MidiState({
    this.visualParams = const VisualParams(),
    this.ccMapping = const CCMapping(),
    this.activeNotes = const [],
    this.recentTriggers = const [],
    this.recentDrumTriggers = const [],
    this.lastNoteOn,
    this.bpm = 0.0,
    this.drumMode = false,
    this.sceneChannel = 0,
    this.ccChannel = 0,
  });

  MidiState copyWith({
    VisualParams? visualParams,
    CCMapping? ccMapping,
    List<ActiveNote>? activeNotes,
    List<NoteTrigger>? recentTriggers,
    List<NoteTrigger>? recentDrumTriggers,
    MidiEvent? lastNoteOn,
    double? bpm,
    bool? drumMode,
    int? sceneChannel,
    int? ccChannel,
  }) {
    return MidiState(
      visualParams: visualParams ?? this.visualParams,
      ccMapping: ccMapping ?? this.ccMapping,
      activeNotes: activeNotes ?? this.activeNotes,
      recentTriggers: recentTriggers ?? this.recentTriggers,
      recentDrumTriggers: recentDrumTriggers ?? this.recentDrumTriggers,
      lastNoteOn: lastNoteOn ?? this.lastNoteOn,
      bpm: bpm ?? this.bpm,
      drumMode: drumMode ?? this.drumMode,
      sceneChannel: sceneChannel ?? this.sceneChannel,
      ccChannel: ccChannel ?? this.ccChannel,
    );
  }
}

final midiStateProvider =
    StateNotifierProvider<MidiStateNotifier, MidiState>((ref) {
  final service = ref.watch(midiServiceProvider);
  final xpMidi = ref.watch(crossPlatformMidiProvider);
  return MidiStateNotifier(service, xpMidi);
});
