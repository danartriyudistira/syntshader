import 'dart:async';
import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/models/midi_event.dart';
import 'package:syntshader/state/midi_state.dart';
import 'package:syntshader/state/app_settings_state.dart';
import 'package:syntshader/state/audio_state.dart';
import 'package:syntshader/services/midi/midi_device_manager.dart';
import 'package:syntshader/services/midi/cross_platform_midi.dart';
import 'package:syntshader/ui/widgets/tv_focus_wrapper.dart';
import 'package:syntshader/state/providers.dart';

class SettingsScreen extends ConsumerStatefulWidget {
  const SettingsScreen({super.key});

  @override
  ConsumerState<SettingsScreen> createState() => _SettingsScreenState();
}

class _SettingsScreenState extends ConsumerState<SettingsScreen> {
  int? _learningSlider;
  StreamSubscription? _learnSub;

  @override
  void dispose() {
    _learnSub?.cancel();
    super.dispose();
  }

  void _startLearn(int sliderIndex) {
    _learnSub?.cancel();
    setState(() => _learningSlider = sliderIndex);

    final midiService = ref.read(midiServiceProvider);
    _learnSub = midiService.midiEvents.listen((event) {
      if (event.type != MidiEventType.controlChange) return;
      if (_learningSlider == null) return;

      final mapping = ref.read(midiStateProvider).ccMapping;
      final updated = mapping.copyWith(
        slider1: _learningSlider == 1 ? event.controller : mapping.slider1,
        slider2: _learningSlider == 2 ? event.controller : mapping.slider2,
        slider3: _learningSlider == 3 ? event.controller : mapping.slider3,
        slider4: _learningSlider == 4 ? event.controller : mapping.slider4,
      );
      ref.read(midiStateProvider.notifier).updateCCMapping(updated);
      setState(() => _learningSlider = null);
      _learnSub?.cancel();
    });
  }

  void _cancelLearn() {
    _learnSub?.cancel();
    setState(() => _learningSlider = null);
  }

  void _toggleDrumMode() {
    final notifier = ref.read(appSettingsProvider.notifier);
    notifier.toggleDrumMode();
    final val = ref.read(appSettingsProvider).drumMode;
    ref.read(midiStateProvider.notifier).setDrumMode(val);
    ref.read(audioStateProvider.notifier).setDrumMode(val);
  }

  void _setSceneChannel(int ch) {
    ref.read(appSettingsProvider.notifier).setSceneChannel(ch - 1);
    ref.read(midiStateProvider.notifier).setSceneChannel(ch - 1);
    ref.read(audioStateProvider.notifier).setSceneChannel(ch - 1);
  }

  void _setCcChannel(int ch) {
    ref.read(appSettingsProvider.notifier).setCcChannel(ch - 1);
    ref.read(midiStateProvider.notifier).setCcChannel(ch - 1);
  }

  @override
  Widget build(BuildContext context) {
    final midiState = ref.watch(midiStateProvider);
    final settings = ref.watch(appSettingsProvider);
    final audioState = ref.watch(audioStateProvider);
    final audio = ref.read(audioStateProvider.notifier);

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
                    onSelect: () {
                      _cancelLearn();
                      Navigator.pop(context);
                    },
                    child: const Padding(
                      padding: EdgeInsets.all(12),
                      child: Icon(Icons.arrow_back, color: Colors.white, size: 28),
                    ),
                  ),
                  const SizedBox(width: 16),
                  const Text(
                    'Settings',
                    style: TextStyle(
                      color: Colors.white,
                      fontSize: 36,
                      fontWeight: FontWeight.bold,
                    ),
                  ),
                ],
              ),
              const SizedBox(height: 32),
              Expanded(
                child: ListView(
                  children: [
                    _SectionHeader(title: 'Audio Engine'),
                    const SizedBox(height: 12),
                    _StatusRow(
                      label: 'Status',
                      status: audioState.status.name,
                      color: switch (audioState.status) {
                        AudioStatus.loaded => Colors.green,
                        AudioStatus.drumReady => Colors.cyan,
                        AudioStatus.ready => Colors.cyan,
                        AudioStatus.error => Colors.red,
                        AudioStatus.loadingSoundfont => Colors.orange,
                        AudioStatus.initializing => Colors.yellow,
                        _ => Colors.grey,
                      },
                    ),
                    _ActionRow(
                      label: 'Panic (Stop All Notes)',
                      onSelect: () => audio.panic(),
                    ),
                    const SizedBox(height: 12),
                    _SectionHeader(title: 'MIDI Input'),
                    const SizedBox(height: 12),
                    _DevicePicker(
                      label: 'Device',
                      value: audioState.selectedDeviceId,
                      devices: ref.watch(crossPlatformMidiProvider).connectedDevices,
                      onChanged: (id) => audio.selectDevice(id),
                    ),
                    _ChannelPicker(
                      label: 'Drum Channel',
                      value: audioState.drumChannel + 1,
                      onChanged: (ch) => audio.setDrumChannel(ch - 1),
                    ),
                    _ChannelPicker(
                      label: 'Scene Channel',
                      value: settings.sceneChannel + 1,
                      onChanged: _setSceneChannel,
                    ),
                    _ChannelPicker(
                      label: 'CC Channel',
                      value: settings.ccChannel + 1,
                      onChanged: _setCcChannel,
                    ),
                    _ToggleRow(
                      label: 'Drum Mode (notes change scene)',
                      value: settings.drumMode,
                      onToggle: _toggleDrumMode,
                    ),
                    const SizedBox(height: 24),
                    _SectionHeader(title: 'Slider Mapping (Learn)'),
                    const SizedBox(height: 12),
                    _SliderLearnRow(
                      sliderIndex: 1,
                      label: 'Slider 1',
                      effects: 'Glitch / Displace',
                      ccNumber: midiState.ccMapping.slider1,
                      isLearning: _learningSlider == 1,
                      onLearn: () => _startLearn(1),
                      onCancel: _cancelLearn,
                    ),
                    _SliderLearnRow(
                      sliderIndex: 2,
                      label: 'Slider 2',
                      effects: 'Strobo / Invert',
                      ccNumber: midiState.ccMapping.slider2,
                      isLearning: _learningSlider == 2,
                      onLearn: () => _startLearn(2),
                      onCancel: _cancelLearn,
                    ),
                    _SliderLearnRow(
                      sliderIndex: 3,
                      label: 'Slider 3',
                      effects: 'Fluid / Particle',
                      ccNumber: midiState.ccMapping.slider3,
                      isLearning: _learningSlider == 3,
                      onLearn: () => _startLearn(3),
                      onCancel: _cancelLearn,
                    ),
                    _SliderLearnRow(
                      sliderIndex: 4,
                      label: 'Slider 4',
                      effects: 'Kaleido / Spin',
                      ccNumber: midiState.ccMapping.slider4,
                      isLearning: _learningSlider == 4,
                      onLearn: () => _startLearn(4),
                      onCancel: _cancelLearn,
                    ),
                    const SizedBox(height: 24),
                    _SectionHeader(title: 'Network MIDI (RTP)'),
                    const SizedBox(height: 12),
                    _ToggleRow(
                      label: 'RTP-MIDI on port ${ref.watch(midiDeviceProvider).rtpPort}',
                      value: ref.watch(midiDeviceProvider).isRtpActive,
                      onToggle: () => ref.read(midiDeviceProvider.notifier).toggleRtp(),
                    ),
                    _StatusRow(
                      label: 'Status',
                      status: ref.watch(midiDeviceProvider).isRtpActive ? 'Listening' : 'Off',
                      color: ref.watch(midiDeviceProvider).isRtpActive
                          ? Colors.green
                          : Colors.grey,
                    ),
                    const SizedBox(height: 24),
                    _SectionHeader(title: 'Display'),
                    const SizedBox(height: 12),
                    _ToggleRow(
                      label: 'Show HUD Overlay',
                      value: settings.showHud,
                      onToggle: () => ref.read(appSettingsProvider.notifier).toggleHud(),
                    ),
                    _ToggleRow(
                      label: 'Show MIDI Monitor',
                      value: settings.showMidiMonitor,
                      onToggle: () => ref.read(appSettingsProvider.notifier).toggleMidiMonitor(),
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

class _SliderLearnRow extends StatefulWidget {
  final int sliderIndex;
  final String label;
  final String effects;
  final int ccNumber;
  final bool isLearning;
  final VoidCallback onLearn;
  final VoidCallback onCancel;

  const _SliderLearnRow({
    required this.sliderIndex,
    required this.label,
    required this.effects,
    required this.ccNumber,
    required this.isLearning,
    required this.onLearn,
    required this.onCancel,
  });

  @override
  State<_SliderLearnRow> createState() => _SliderLearnRowState();
}

class _SliderLearnRowState extends State<_SliderLearnRow> {
  bool _focused = false;

  @override
  Widget build(BuildContext context) {
    return TvFocusWrapper(
      onSelect: widget.isLearning ? widget.onCancel : widget.onLearn,
      onFocusChange: (f) => setState(() => _focused = f),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 10),
        margin: const EdgeInsets.only(bottom: 4),
        decoration: BoxDecoration(
          color: widget.isLearning
              ? Colors.amber.withValues(alpha: 0.15)
              : (_focused ? Colors.white.withValues(alpha: 0.1) : Colors.transparent),
          borderRadius: BorderRadius.circular(8),
          border: widget.isLearning
              ? Border.all(color: Colors.amber, width: 1.5)
              : (_focused ? Border.all(color: Colors.cyan.withValues(alpha: 0.5)) : null),
        ),
        child: Row(
          children: [
            SizedBox(
              width: 80,
              child: Text(
                widget.label,
                style: TextStyle(
                  color: widget.isLearning ? Colors.amber : Colors.white,
                  fontSize: 16,
                  fontWeight: widget.isLearning ? FontWeight.bold : FontWeight.normal,
                ),
              ),
            ),
            SizedBox(
              width: 140,
              child: Text(
                widget.effects,
                style: TextStyle(color: Colors.grey[500], fontSize: 11),
              ),
            ),
            Container(
              padding: const EdgeInsets.symmetric(horizontal: 8, vertical: 2),
              decoration: BoxDecoration(
                color: Colors.grey.withValues(alpha: 0.2),
                borderRadius: BorderRadius.circular(4),
              ),
              child: Text(
                widget.isLearning ? 'Waiting...' : 'CC ${widget.ccNumber}',
                style: TextStyle(
                  color: widget.isLearning ? Colors.amber : Colors.grey[300],
                  fontSize: 13,
                  fontWeight: FontWeight.w600,
                ),
              ),
            ),
            const Spacer(),
            Icon(
              widget.isLearning ? Icons.close : Icons.touch_app,
              size: 18,
              color: widget.isLearning ? Colors.amber : (_focused ? Colors.cyan : Colors.grey),
            ),
          ],
        ),
      ),
    );
  }
}

class _SectionHeader extends StatelessWidget {
  final String title;
  const _SectionHeader({required this.title});

  @override
  Widget build(BuildContext context) {
    return Text(
      title,
      style: TextStyle(
        color: Colors.grey[500],
        fontSize: 14,
        fontWeight: FontWeight.w600,
        letterSpacing: 1.2,
      ),
    );
  }
}

class _ToggleRow extends StatefulWidget {
  final String label;
  final bool value;
  final VoidCallback onToggle;
  const _ToggleRow({required this.label, required this.value, required this.onToggle});

  @override
  State<_ToggleRow> createState() => _ToggleRowState();
}

class _ToggleRowState extends State<_ToggleRow> {
  bool _focused = false;

  @override
  Widget build(BuildContext context) {
    return TvFocusWrapper(
      onSelect: widget.onToggle,
      onFocusChange: (focused) => setState(() => _focused = focused),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
        margin: const EdgeInsets.only(bottom: 4),
        decoration: BoxDecoration(
          color: _focused ? Colors.white.withValues(alpha: 0.1) : Colors.transparent,
          borderRadius: BorderRadius.circular(8),
        ),
        child: Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(widget.label, style: const TextStyle(color: Colors.white, fontSize: 16)),
            Icon(
              widget.value ? Icons.toggle_on : Icons.toggle_off,
              color: widget.value ? Colors.green : Colors.grey,
              size: 32,
            ),
          ],
        ),
      ),
    );
  }
}

class _StatusRow extends StatelessWidget {
  final String label;
  final String status;
  final Color color;
  const _StatusRow({required this.label, required this.status, required this.color});

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
      margin: const EdgeInsets.only(bottom: 4),
      child: Row(
        mainAxisAlignment: MainAxisAlignment.spaceBetween,
        children: [
          Text(label, style: const TextStyle(color: Colors.white, fontSize: 16)),
          Container(
            padding: const EdgeInsets.symmetric(horizontal: 10, vertical: 4),
            decoration: BoxDecoration(
              color: color.withValues(alpha: 0.15),
              borderRadius: BorderRadius.circular(6),
            ),
            child: Text(
              status.toUpperCase(),
              style: TextStyle(color: color, fontSize: 12, fontWeight: FontWeight.w600),
            ),
          ),
        ],
      ),
    );
  }
}

class _ActionRow extends StatefulWidget {
  final String label;
  final VoidCallback onSelect;
  const _ActionRow({required this.label, required this.onSelect});

  @override
  State<_ActionRow> createState() => _ActionRowState();
}

class _ActionRowState extends State<_ActionRow> {
  bool _focused = false;

  @override
  Widget build(BuildContext context) {
    return TvFocusWrapper(
      onSelect: widget.onSelect,
      onFocusChange: (focused) => setState(() => _focused = focused),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
        margin: const EdgeInsets.only(bottom: 4),
        decoration: BoxDecoration(
          color: _focused ? Colors.white.withValues(alpha: 0.1) : Colors.transparent,
          borderRadius: BorderRadius.circular(8),
          border: _focused
              ? Border.all(color: Colors.blue.withValues(alpha: 0.5))
              : null,
        ),
        child: Row(
          children: [
            Icon(Icons.arrow_forward, size: 16, color: _focused ? Colors.blue : Colors.grey),
            const SizedBox(width: 12),
            Text(widget.label, style: TextStyle(color: _focused ? Colors.blue : Colors.white, fontSize: 16)),
          ],
        ),
      ),
    );
  }
}

class _DevicePicker extends StatefulWidget {
  final String label;
  final int? value;
  final List<ConnectedDevice> devices;
  final ValueChanged<int> onChanged;
  const _DevicePicker({required this.label, required this.value, required this.devices, required this.onChanged});

  @override
  State<_DevicePicker> createState() => _DevicePickerState();
}

class _DevicePickerState extends State<_DevicePicker> {
  bool _focused = false;

  void _openPicker() {
    final connected = widget.devices.where((d) => d.connected).toList();

    showModalBottomSheet<int>(
      context: context,
      backgroundColor: const Color(0xFF1A1A1A),
      builder: (ctx) => Container(
        padding: const EdgeInsets.symmetric(vertical: 8),
        constraints: BoxConstraints(maxHeight: connected.length * 60.0 + 40),
        child: ListView.builder(
          shrinkWrap: true,
          itemCount: connected.length,
          itemBuilder: (_, i) {
            final d = connected[i];
            final isSelected = d.id == widget.value;
            return TvFocusWrapper(
              onSelect: () => Navigator.pop(ctx, d.id),
              child: Container(
                padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 16),
                decoration: BoxDecoration(
                  color: isSelected ? Colors.cyan.withValues(alpha: 0.15) : Colors.transparent,
                ),
                child: Row(
                  children: [
                    if (isSelected)
                      const Padding(
                        padding: EdgeInsets.only(right: 12),
                        child: Icon(Icons.check, color: Colors.cyan, size: 18),
                      )
                    else
                      const SizedBox(width: 30),
                    Text(d.name, style: const TextStyle(color: Colors.white, fontSize: 16)),
                  ],
                ),
              ),
            );
          },
        ),
      ),
    ).then((result) {
      if (result != null) {
        widget.onChanged(result);
        setState(() {});
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    final connected = widget.devices.where((d) => d.connected).toList();
    final displayName = widget.value != null
        ? (connected.firstWhere((d) => d.id == widget.value, orElse: () => const ConnectedDevice(name: 'Unknown', id: -1, connected: false)).name)
        : (connected.isNotEmpty ? 'Select...' : 'No Device');

    return TvFocusWrapper(
      onSelect: _openPicker,
      onFocusChange: (f) => setState(() => _focused = f),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
        margin: const EdgeInsets.only(bottom: 4),
        decoration: BoxDecoration(
          color: _focused ? Colors.white.withValues(alpha: 0.1) : Colors.transparent,
          borderRadius: BorderRadius.circular(8),
          border: _focused ? Border.all(color: Colors.cyan.withValues(alpha: 0.5)) : null,
        ),
        child: Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(widget.label, style: const TextStyle(color: Colors.white, fontSize: 16)),
            Row(
              children: [
                Text(displayName, style: TextStyle(color: _focused ? Colors.cyan : Colors.grey[400], fontSize: 14)),
                const SizedBox(width: 8),
                Icon(Icons.arrow_drop_down, color: _focused ? Colors.cyan : Colors.grey, size: 22),
              ],
            ),
          ],
        ),
      ),
    );
  }
}

class _ChannelPicker extends StatefulWidget {
  final String label;
  final int value;
  final ValueChanged<int> onChanged;
  const _ChannelPicker({required this.label, required this.value, required this.onChanged});

  @override
  State<_ChannelPicker> createState() => _ChannelPickerState();
}

class _ChannelPickerState extends State<_ChannelPicker> {
  bool _focused = false;

  void _openPicker() {
    showModalBottomSheet<int>(
      context: context,
      backgroundColor: const Color(0xFF1A1A1A),
      builder: (ctx) => Container(
        padding: const EdgeInsets.symmetric(vertical: 8),
        constraints: const BoxConstraints(maxHeight: 400),
        child: ListView.builder(
          shrinkWrap: true,
          itemCount: 16,
          itemBuilder: (_, i) {
            final ch = i + 1;
            final isSelected = ch == widget.value;
            return TvFocusWrapper(
              onSelect: () => Navigator.pop(ctx, ch),
              child: Container(
                padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 16),
                decoration: BoxDecoration(
                  color: isSelected ? Colors.cyan.withValues(alpha: 0.15) : Colors.transparent,
                ),
                child: Row(
                  children: [
                    if (isSelected)
                      const Padding(
                        padding: EdgeInsets.only(right: 12),
                        child: Icon(Icons.check, color: Colors.cyan, size: 18),
                      )
                    else
                      const SizedBox(width: 30),
                    Text('Channel $ch', style: const TextStyle(color: Colors.white, fontSize: 16)),
                  ],
                ),
              ),
            );
          },
        ),
      ),
    ).then((result) {
      if (result != null) {
        widget.onChanged(result);
        setState(() {});
      }
    });
  }

  @override
  Widget build(BuildContext context) {
    return TvFocusWrapper(
      onSelect: _openPicker,
      onFocusChange: (f) => setState(() => _focused = f),
      child: Container(
        padding: const EdgeInsets.symmetric(horizontal: 16, vertical: 12),
        margin: const EdgeInsets.only(bottom: 4),
        decoration: BoxDecoration(
          color: _focused ? Colors.white.withValues(alpha: 0.1) : Colors.transparent,
          borderRadius: BorderRadius.circular(8),
          border: _focused ? Border.all(color: Colors.cyan.withValues(alpha: 0.5)) : null,
        ),
        child: Row(
          mainAxisAlignment: MainAxisAlignment.spaceBetween,
          children: [
            Text(widget.label, style: const TextStyle(color: Colors.white, fontSize: 16)),
            Row(
              children: [
                Text('${widget.value}',
                    style: TextStyle(
                        color: _focused ? Colors.cyan : Colors.white,
                        fontSize: 18,
                        fontWeight: FontWeight.bold)),
                const SizedBox(width: 8),
                Icon(Icons.arrow_drop_down,
                    color: _focused ? Colors.cyan : Colors.grey, size: 22),
              ],
            ),
          ],
        ),
      ),
    );
  }
}
