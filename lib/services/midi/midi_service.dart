import 'dart:async';
import 'package:flutter/foundation.dart';
import 'package:flutter/services.dart';
import 'package:syntshader/models/midi_event.dart';

class MidiService {
  static const EventChannel _eventChannel =
      EventChannel('com.syntetika.syntshader/midi_events');
  static const MethodChannel _methodChannel =
      MethodChannel('com.syntetika.syntshader/midi_control');

  Stream<dynamic>? _rawStream;
  StreamSubscription<dynamic>? _subscription;

  final _midiEventController = StreamController<MidiEvent>.broadcast();
  final _deviceEventController = StreamController<DeviceEvent>.broadcast();
  final _bpmController = StreamController<double>.broadcast();

  Stream<MidiEvent> get midiEvents => _midiEventController.stream;
  Stream<DeviceEvent> get deviceEvents => _deviceEventController.stream;
  Stream<double> get bpmStream => _bpmController.stream;

  void start() {
    if (_subscription != null) return;
    if (defaultTargetPlatform != TargetPlatform.android) return;
    try {
      _rawStream = _eventChannel.receiveBroadcastStream();
      _subscription = _rawStream!.listen(_onRawData);
    } catch (_) {}
  }

  void stop() {
    _subscription?.cancel();
    _subscription = null;
    _rawStream = null;
  }

  void _onRawData(dynamic data) {
    if (data is! Map) return;
    final map = Map<dynamic, dynamic>.from(data);

    if (map['type'] == 'deviceList') {
      final devices = (map['devices'] as List)
          .map((d) => MidiDeviceInfo.fromMap(Map<String, dynamic>.from(d as Map)))
          .toList();
      _deviceEventController.add(DeviceListEvent(devices));
      return;
    }

    if (map['type'] == 'deviceAdded' || map['type'] == 'deviceRemoved') {
      final dev = map['device'] as Map;
      final info = MidiDeviceInfo.fromMap(Map<String, dynamic>.from(dev));
      _deviceEventController.add(
        map['type'] == 'deviceAdded'
            ? DeviceAddedEvent(info)
            : DeviceRemovedEvent(info.id),
      );
      return;
    }

    if (map['type'] == 'clockBpm') {
      final bpm = (map['value'] as int).toDouble();
      _bpmController.add(bpm);
      return;
    }

    _midiEventController.add(MidiEvent.fromMap(map));
  }

  bool get _isAndroid => defaultTargetPlatform == TargetPlatform.android;

  Future<dynamic>? _invoke(String method, [Map<String, dynamic>? args]) {
    if (!_isAndroid) return null;
    try {
      return _methodChannel.invokeMethod(method, args);
    } catch (_) {
      return null;
    }
  }

  Future<List<MidiDeviceInfo>> getDevices() async {
    if (!_isAndroid) return [];
    try {
      final result = await _methodChannel.invokeMethod('getDevices');
      final list = result as List<dynamic>;
      return list
          .map((d) => MidiDeviceInfo.fromMap(Map<String, dynamic>.from(d as Map)))
          .toList();
    } catch (_) {
      return [];
    }
  }

  Future<bool> openDevice(int deviceId) async {
    final r = await _invoke('openDevice', {'deviceId': deviceId});
    return r == true;
  }

  Future<void> openAllDevices() async {
    await _invoke('openAllDevices');
  }

  Future<void> closeDevice(int deviceId) async {
    await _invoke('closeDevice', {'deviceId': deviceId});
  }

  Future<void> sendNoteOn(int deviceId, int channel, int note, int velocity) async {
    await _invoke('sendNoteOn', {
      'deviceId': deviceId, 'channel': channel, 'note': note, 'velocity': velocity,
    });
  }

  Future<void> sendNoteOff(int deviceId, int channel, int note) async {
    await _invoke('sendNoteOff', {'deviceId': deviceId, 'channel': channel, 'note': note});
  }

  Future<void> sendCC(int deviceId, int channel, int controller, int value) async {
    await _invoke('sendCC', {
      'deviceId': deviceId, 'channel': channel, 'controller': controller, 'value': value,
    });
  }

  Future<bool> startRtpMidi({int port = 5004}) async {
    final r = await _invoke('startRtpMidi', {'port': port});
    return r == true;
  }

  Future<bool> stopRtpMidi() async {
    final r = await _invoke('stopRtpMidi');
    return r == true;
  }

  Future<bool> isRtpActive() async {
    final r = await _invoke('isRtpActive');
    return r == true;
  }
}

class MidiDeviceInfo {
  final int id;
  final String name;
  final String manufacturer;
  final int type;
  final int inputPorts;
  final int outputPorts;

  const MidiDeviceInfo({
    required this.id,
    required this.name,
    required this.manufacturer,
    required this.type,
    required this.inputPorts,
    required this.outputPorts,
  });

  factory MidiDeviceInfo.fromMap(Map<String, dynamic> map) {
    return MidiDeviceInfo(
      id: map['id'] as int,
      name: map['name'] as String? ?? 'Unknown',
      manufacturer: map['manufacturer'] as String? ?? '',
      type: map['type'] as int? ?? 0,
      inputPorts: map['inputPorts'] as int? ?? 0,
      outputPorts: map['outputPorts'] as int? ?? 0,
    );
  }

  String get typeLabel {
    switch (type) {
      case 1:
        return 'USB';
      case 2:
        return 'BLE';
      case 3:
        return 'Virtual';
      default:
        return 'Unknown';
    }
  }

  @override
  bool operator ==(Object other) =>
      other is MidiDeviceInfo && other.id == id;

  @override
  int get hashCode => id.hashCode;
}

sealed class DeviceEvent {}
class DeviceListEvent extends DeviceEvent {
  final List<MidiDeviceInfo> devices;
  DeviceListEvent(this.devices);
}
class DeviceAddedEvent extends DeviceEvent {
  final MidiDeviceInfo device;
  DeviceAddedEvent(this.device);
}
class DeviceRemovedEvent extends DeviceEvent {
  final int deviceId;
  DeviceRemovedEvent(this.deviceId);
}
