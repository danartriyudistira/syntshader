enum MidiEventType { noteOn, noteOff, controlChange, programChange, pitchBend }

class MidiEvent {
  final int deviceId;
  final int port;
  final MidiEventType type;
  final int channel;
  final int note;
  final int velocity;
  final int controller;
  final int value;
  final int timestamp;

  const MidiEvent({
    required this.deviceId,
    required this.port,
    required this.type,
    required this.channel,
    this.note = 0,
    this.velocity = 0,
    this.controller = 0,
    this.value = 0,
    required this.timestamp,
  });

  factory MidiEvent.fromMap(Map<dynamic, dynamic> map) {
    String typeStr = map['type'] as String;
    MidiEventType type;
    switch (typeStr) {
      case 'noteOn':
        type = MidiEventType.noteOn;
        break;
      case 'noteOff':
        type = MidiEventType.noteOff;
        break;
      case 'controlChange':
        type = MidiEventType.controlChange;
        break;
      case 'programChange':
        type = MidiEventType.programChange;
        break;
      case 'pitchBend':
        type = MidiEventType.pitchBend;
        break;
      default:
        type = MidiEventType.controlChange;
    }

    return MidiEvent(
      deviceId: map['deviceId'] as int,
      port: map['port'] as int,
      type: type,
      channel: map['channel'] as int,
      note: map['note'] as int,
      velocity: map['velocity'] as int,
      controller: map['controller'] as int,
      value: map['value'] as int,
      timestamp: map['timestamp'] as int,
    );
  }
}
