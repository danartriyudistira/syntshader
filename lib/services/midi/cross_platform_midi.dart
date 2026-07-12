import 'dart:async';
import 'package:flutter/foundation.dart';
import 'package:flutter_midi_command/flutter_midi_command.dart';
import 'package:syntshader/models/midi_event.dart';
import 'package:syntshader/services/midi/midi_service.dart' as svc;

class CrossPlatformMidiAdapter {
  final MidiCommand _midiCommand = MidiCommand();
  StreamSubscription<MidiDataReceivedEvent>? _sub;
  bool _isActive = false;
  List<ConnectedDevice> _connected = [];

  final _eventController = StreamController<MidiEvent>.broadcast();
  final _deviceController = StreamController<svc.DeviceEvent>.broadcast();

  Stream<MidiEvent> get midiEvents => _eventController.stream;
  Stream<svc.DeviceEvent> get deviceEvents => _deviceController.stream;
  bool get isActive => _isActive;
  List<ConnectedDevice> get connectedDevices => List.unmodifiable(_connected);

  bool get isAvailable =>
      !kIsWeb &&
      (defaultTargetPlatform == TargetPlatform.windows ||
          defaultTargetPlatform == TargetPlatform.macOS ||
          defaultTargetPlatform == TargetPlatform.linux);

  Future<List<svc.MidiDeviceInfo>> scanDevices() async {
    final result = <svc.MidiDeviceInfo>[];
    if (!isAvailable) return result;
    try {
      final devices = await _midiCommand.devices ?? [];
      for (final d in devices) {
        result.add(svc.MidiDeviceInfo(
          id: d.id.hashCode,
          name: d.name,
          manufacturer: '',
          type: _deviceType(d.type),
          inputPorts: d.inputPorts.length,
          outputPorts: d.outputPorts.length,
        ));
      }
    } catch (_) {}
    return result;
  }

  Future<List<ConnectedDevice>> connectAll() async {
    _connected = [];
    if (!isAvailable) return _connected;

    try {
      final devices = await _midiCommand.devices ?? [];
      for (final device in devices) {
        try {
          await _midiCommand.connectToDevice(device);
          _connected.add(ConnectedDevice(
            name: device.name, id: device.id.hashCode, connected: true,
          ));
        } catch (_) {
          _connected.add(ConnectedDevice(
            name: device.name, id: device.id.hashCode, connected: false,
          ));
        }
      }
    } catch (_) {}

    return List.unmodifiable(_connected);
  }

  Future<void> start() async {
    if (_isActive) return;
    if (!isAvailable) return;

    _sub?.cancel();
    _sub = _midiCommand.onMidiDataReceived?.listen(_onMidiPacket);

    await connectAll();
    _isActive = true;
  }

  void stop() {
    _sub?.cancel();
    _sub = null;
    _isActive = false;
    _connected = [];
  }

  void _onMidiPacket(MidiDataReceivedEvent event) {
    final data = event.message.data;
    if (data.isEmpty) return;
    final deviceId = event.device.id.hashCode;
    final ts = DateTime.now().millisecondsSinceEpoch;

    var i = 0;
    while (i + 2 < data.length) {
      final status = data[i];
      if (status & 0x80 == 0) { i++; continue; }
      final command = status & 0xF0;
      final channel = status & 0x0F;

      if (command == 0x90 && i + 2 < data.length) {
        final vel = data[i + 2] & 0x7F;
        _eventController.add(MidiEvent(
          deviceId: deviceId, port: 0,
          type: vel == 0 ? MidiEventType.noteOff : MidiEventType.noteOn,
          channel: channel, note: data[i + 1] & 0x7F, velocity: vel, timestamp: ts,
        ));
        i += 3;
      } else if (command == 0x80 && i + 2 < data.length) {
        _eventController.add(MidiEvent(
          deviceId: deviceId, port: 0,
          type: MidiEventType.noteOff, channel: channel,
          note: data[i + 1] & 0x7F, velocity: data[i + 2] & 0x7F, timestamp: ts,
        ));
        i += 3;
      } else if (command == 0xB0 && i + 2 < data.length) {
        _eventController.add(MidiEvent(
          deviceId: deviceId, port: 0,
          type: MidiEventType.controlChange, channel: channel,
          controller: data[i + 1] & 0x7F, value: data[i + 2] & 0x7F, timestamp: ts,
        ));
        i += 3;
      } else {
        i += 1;
      }
    }
  }

  int _deviceType(MidiDeviceType t) {
    switch (t) {
      case MidiDeviceType.serial: return 1;
      case MidiDeviceType.ble: return 2;
      case MidiDeviceType.virtual: return 3;
      case MidiDeviceType.ownVirtual: return 3;
      case MidiDeviceType.network: return 4;
      default: return 0;
    }
  }
}

class ConnectedDevice {
  final String name;
  final int id;
  final bool connected;
  const ConnectedDevice({required this.name, required this.id, required this.connected});
}
