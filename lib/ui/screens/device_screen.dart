import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/services/midi/midi_device_manager.dart';
import 'package:syntshader/ui/widgets/tv_focus_wrapper.dart';

class DeviceScreen extends ConsumerWidget {
  const DeviceScreen({super.key});

  @override
  Widget build(BuildContext context, WidgetRef ref) {
    final deviceState = ref.watch(midiDeviceProvider);

    return Scaffold(
      backgroundColor: Colors.black,
      body: SafeArea(
        child: Padding(
          padding: const EdgeInsets.all(32),
          child: Column(
            crossAxisAlignment: CrossAxisAlignment.start,
            children: [
              Row(
                children: [
                  TvFocusWrapper(
                    onSelect: () => Navigator.pop(context),
                    child: const Padding(
                      padding: EdgeInsets.all(12),
                      child: Icon(Icons.arrow_back, color: Colors.white, size: 28),
                    ),
                  ),
                  const SizedBox(width: 16),
                  const Text(
                    'MIDI Devices',
                    style: TextStyle(
                      color: Colors.white,
                      fontSize: 36,
                      fontWeight: FontWeight.bold,
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 8),
              Text(
                '${deviceState.activeCount} device(s). Auto-detected via USB/BLE + RTP.',
                style: TextStyle(color: Colors.grey[600], fontSize: 16),
              ),
              const SizedBox(height: 32),
              Expanded(
                child: CustomScrollView(
                  slivers: [
                    SliverList(
                      delegate: SliverChildListDelegate([
                        if (deviceState.isRtpActive)
                          Container(
                            margin: const EdgeInsets.only(bottom: 8),
                            padding: const EdgeInsets.all(16),
                            decoration: BoxDecoration(
                              color: Colors.grey[900],
                              borderRadius: BorderRadius.circular(12),
                              border: Border.all(
                                color: Colors.cyan.withValues(alpha: 0.5),
                              ),
                            ),
                            child: Row(
                              children: [
                                Container(
                                  width: 48,
                                  height: 48,
                                  decoration: BoxDecoration(
                                    color: Colors.cyan.withValues(alpha: 0.15),
                                    borderRadius: BorderRadius.circular(12),
                                  ),
                                  child: const Icon(Icons.wifi, color: Colors.cyan),
                                ),
                                const SizedBox(width: 16),
                                const Expanded(
                                  child: Column(
                                    crossAxisAlignment: CrossAxisAlignment.start,
                                    children: [
                                      Text('Network MIDI (RTP)',
                                          style: TextStyle(color: Colors.white, fontSize: 18, fontWeight: FontWeight.w600)),
                                      SizedBox(height: 4),
                                      Text('Port 5004  ·  AppleMIDI Protocol  ·  IN:1  OUT:1',
                                          style: TextStyle(color: Colors.grey, fontSize: 13)),
                                    ],
                                  ),
                                ),
                                Container(
                                  width: 12, height: 12,
                                  decoration: BoxDecoration(
                                    shape: BoxShape.circle,
                                    color: Colors.cyan,
                                    boxShadow: [BoxShadow(color: Colors.cyan.withValues(alpha: 0.5), blurRadius: 4)],
                                  ),
                                ),
                              ],
                            ),
                          ),
                        if (deviceState.devices.isEmpty && !deviceState.isRtpActive)
                          Center(
                            child: Column(
                              mainAxisSize: MainAxisSize.min,
                              children: [
                                Icon(Icons.usb_off, size: 64, color: Colors.grey[700]),
                                const SizedBox(height: 16),
                                Text('No MIDI devices detected',
                                    style: TextStyle(color: Colors.grey[500], fontSize: 20)),
                                const SizedBox(height: 8),
                                Text('Connect USB MIDI or enable RTP in Settings',
                                    style: TextStyle(color: Colors.grey[700], fontSize: 14)),
                              ],
                            ),
                          ),
                      ]),
                    ),
                    SliverList(
                      delegate: SliverChildBuilderDelegate(
                        childCount: deviceState.devices.length,
                        (context, index) {
                          final d = deviceState.devices[index];
                          return Container(
                            margin: const EdgeInsets.only(bottom: 8),
                            padding: const EdgeInsets.all(16),
                            decoration: BoxDecoration(
                              color: Colors.grey[900],
                              borderRadius: BorderRadius.circular(12),
                              border: Border.all(
                                color: d.type == 1
                                    ? Colors.green.withValues(alpha: 0.5)
                                    : Colors.blue.withValues(alpha: 0.5),
                              ),
                            ),
                            child: Row(
                              children: [
                                Container(
                                  width: 48,
                                  height: 48,
                                  decoration: BoxDecoration(
                                    color: (d.type == 1 ? Colors.green : Colors.blue)
                                        .withValues(alpha: 0.15),
                                    borderRadius: BorderRadius.circular(12),
                                  ),
                                  child: Icon(
                                    d.type == 1 ? Icons.usb : Icons.bluetooth,
                                    color: d.type == 1 ? Colors.green : Colors.blue,
                                  ),
                                ),
                                const SizedBox(width: 16),
                                Expanded(
                                  child: Column(
                                    crossAxisAlignment: CrossAxisAlignment.start,
                                    children: [
                                      Text(
                                        d.name,
                                        style: const TextStyle(
                                          color: Colors.white,
                                          fontSize: 18,
                                          fontWeight: FontWeight.w600,
                                        ),
                                      ),
                                      const SizedBox(height: 4),
                                      Text(
                                        '${d.manufacturer}  ·  ${d.typeLabel}  ·  IN:${d.inputPorts}  OUT:${d.outputPorts}',
                                        style: TextStyle(
                                          color: Colors.grey[500],
                                          fontSize: 13,
                                        ),
                                      ),
                                    ],
                                  ),
                                ),
                                Container(
                                  width: 12,
                                  height: 12,
                                  decoration: const BoxDecoration(
                                    shape: BoxShape.circle,
                                    color: Colors.green,
                                  ),
                                ),
                              ],
                            ),
                          );
                        },
                      ),
                    ),
                  ],
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }
}
