import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/state/midi_state.dart';
import 'package:syntshader/services/midi/midi_device_manager.dart';

class MidiMonitor extends ConsumerWidget {
  const MidiMonitor({super.key});

  @override
  Widget build(BuildContext context, WidgetRef ref) {
    final midiState = ref.watch(midiStateProvider);
    final deviceState = ref.watch(midiDeviceProvider);

    return Container(
      padding: const EdgeInsets.all(12),
      decoration: BoxDecoration(
        color: Colors.black.withValues(alpha: 0.75),
        borderRadius: BorderRadius.circular(8),
        border: Border.all(color: Colors.white.withValues(alpha: 0.1)),
      ),
      child: Column(
        crossAxisAlignment: CrossAxisAlignment.start,
        mainAxisSize: MainAxisSize.min,
        children: [
          Row(
            children: [
              Container(
                width: 8, height: 8,
                decoration: BoxDecoration(
                  shape: BoxShape.circle,
                  color: deviceState.connectedNames.any((c) => c.connected)
                      ? Colors.green
                      : deviceState.hasDevices
                          ? Colors.yellow
                          : Colors.grey,
                ),
              ),
              const SizedBox(width: 8),
              Text(
                'MIDI: ${deviceState.activeCount}',
                style: const TextStyle(color: Colors.white, fontSize: 12, fontWeight: FontWeight.bold),
              ),
            ],
          ),
          const SizedBox(height: 6),
          if (midiState.bpm > 0)
            Text('BPM: ${midiState.bpm.round()}', style: TextStyle(color: Colors.green[300], fontSize: 11)),
          Text('Notes: ${midiState.activeNotes.length}', style: TextStyle(color: Colors.green[400], fontSize: 11)),
          if (deviceState.connectedNames.isNotEmpty) ...[
            const SizedBox(height: 4),
            ...deviceState.connectedNames.map((c) => Row(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    Icon(c.connected ? Icons.check_circle : Icons.error,
                        size: 10,
                        color: c.connected ? Colors.green : Colors.red),
                    const SizedBox(width: 4),
                    Flexible(
                      child: Text(c.name,
                          style: TextStyle(
                              color: c.connected ? Colors.green[300] : Colors.red[300],
                              fontSize: 9),
                          maxLines: 1,
                          overflow: TextOverflow.ellipsis),
                    ),
                  ],
                )),
          ],
        ],
      ),
    );
  }
}
