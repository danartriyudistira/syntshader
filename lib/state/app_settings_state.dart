import 'package:flutter_riverpod/flutter_riverpod.dart';

class AppSettingsNotifier extends StateNotifier<AppSettingsState> {
  AppSettingsNotifier() : super(const AppSettingsState());

  void toggleHud() {
    state = state.copyWith(showHud: !state.showHud);
  }

  void toggleMidiMonitor() {
    state = state.copyWith(showMidiMonitor: !state.showMidiMonitor);
  }

  void toggleDrumMode() {
    state = state.copyWith(drumMode: !state.drumMode);
  }

  void setSceneChannel(int channel) {
    state = state.copyWith(sceneChannel: channel.clamp(0, 15));
  }

  void setCcChannel(int channel) {
    state = state.copyWith(ccChannel: channel.clamp(0, 15));
  }

  void setOverscanMargin(double margin) {
    state = state.copyWith(overscanMargin: margin);
  }
}

class AppSettingsState {
  final bool showHud;
  final bool showMidiMonitor;
  final bool drumMode;
  final int sceneChannel;
  final int ccChannel;
  final double overscanMargin;

  const AppSettingsState({
    this.showHud = false,
    this.showMidiMonitor = false,
    this.drumMode = false,
    this.sceneChannel = 0,
    this.ccChannel = 0,
    this.overscanMargin = 0.05,
  });

  AppSettingsState copyWith({
    bool? showHud,
    bool? showMidiMonitor,
    bool? drumMode,
    int? sceneChannel,
    int? ccChannel,
    double? overscanMargin,
  }) {
    return AppSettingsState(
      showHud: showHud ?? this.showHud,
      showMidiMonitor: showMidiMonitor ?? this.showMidiMonitor,
      drumMode: drumMode ?? this.drumMode,
      sceneChannel: sceneChannel ?? this.sceneChannel,
      ccChannel: ccChannel ?? this.ccChannel,
      overscanMargin: overscanMargin ?? this.overscanMargin,
    );
  }
}

final appSettingsProvider =
    StateNotifierProvider<AppSettingsNotifier, AppSettingsState>((ref) {
  return AppSettingsNotifier();
});
