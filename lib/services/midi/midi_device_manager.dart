import 'dart:async';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/services/midi/cross_platform_midi.dart';
import 'package:syntshader/services/midi/midi_service.dart';
import 'package:syntshader/state/providers.dart';

class MidiDeviceManagerNotifier extends StateNotifier<MidiDeviceState> {
  final MidiService _service;
  final CrossPlatformMidiAdapter _xpMidi;
  StreamSubscription<DeviceEvent>? _deviceSub;

  MidiDeviceManagerNotifier(this._service, this._xpMidi)
      : super(const MidiDeviceState()) {
    _deviceSub = _service.deviceEvents.listen(_onDeviceEvent);
    _service.start();
    _tryOpenDevices();
    _scanDesktop();
  }

  void _tryOpenDevices() {
    _service.openAllDevices().catchError((_) {});
  }

  Future<void> _scanDesktop() async {
    if (!_xpMidi.isAvailable) return;
    final devices = await _xpMidi.scanDevices();
    if (devices.isNotEmpty) {
      state = state.copyWith(devices: devices, connectedNames: _xpMidi.connectedDevices);
    }
  }

  @override
  void dispose() {
    _deviceSub?.cancel();
    super.dispose();
  }

  void _onDeviceEvent(DeviceEvent event) {
    switch (event) {
      case DeviceListEvent(:final devices):
        state = state.copyWith(devices: devices);
      case DeviceAddedEvent(:final device):
        final newDevices = List<MidiDeviceInfo>.from(state.devices)..add(device);
        state = state.copyWith(devices: newDevices);
      case DeviceRemovedEvent(:final deviceId):
        final newDevices = state.devices.where((d) => d.id != deviceId).toList();
        state = state.copyWith(devices: newDevices);
    }
  }

  Future<void> scanDevices() async {
    final devices = await _service.getDevices();
    state = state.copyWith(devices: devices);
    await _scanDesktop();
  }

  Future<bool> connect(int deviceId) async {
    return _service.openDevice(deviceId);
  }

  Future<bool> toggleRtp({int port = 5004}) async {
    if (state.isRtpActive) {
      await _service.stopRtpMidi();
      state = state.copyWith(isRtpActive: false);
      return false;
    } else {
      final ok = await _service.startRtpMidi(port: port);
      if (ok) {
        state = state.copyWith(isRtpActive: true, rtpPort: port);
      }
      return ok;
    }
  }
}

class MidiDeviceState {
  final List<MidiDeviceInfo> devices;
  final List<ConnectedDevice> connectedNames;
  final bool isRtpActive;
  final int rtpPort;

  const MidiDeviceState({
    this.devices = const [],
    this.connectedNames = const [],
    this.isRtpActive = false,
    this.rtpPort = 5004,
  });

  bool get hasDevices => devices.isNotEmpty;
  int get activeCount => devices.length + (isRtpActive ? 1 : 0);

  MidiDeviceState copyWith({
    List<MidiDeviceInfo>? devices,
    List<ConnectedDevice>? connectedNames,
    bool? isRtpActive,
    int? rtpPort,
  }) {
    return MidiDeviceState(
      devices: devices ?? this.devices,
      connectedNames: connectedNames ?? this.connectedNames,
      isRtpActive: isRtpActive ?? this.isRtpActive,
      rtpPort: rtpPort ?? this.rtpPort,
    );
  }
}

final midiDeviceProvider =
    StateNotifierProvider<MidiDeviceManagerNotifier, MidiDeviceState>((ref) {
  final service = ref.watch(midiServiceProvider);
  final xpMidi = ref.watch(crossPlatformMidiProvider);
  return MidiDeviceManagerNotifier(service, xpMidi);
});
