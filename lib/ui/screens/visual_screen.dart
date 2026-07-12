import 'dart:io' show Platform, Process, Directory;
import 'package:flutter/material.dart';
import 'package:flutter/services.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/visual/visual_engine.dart';
import 'package:syntshader/ui/widgets/param_overlay.dart';
import 'package:syntshader/ui/widgets/midi_monitor.dart';
import 'package:syntshader/models/visual_preset.dart';
import 'package:syntshader/state/app_settings_state.dart';
import 'package:syntshader/state/audio_state.dart';
import 'package:syntshader/state/midi_state.dart';
import 'package:syntshader/state/providers.dart';
import 'package:syntshader/state/visual_state.dart';
import 'package:syntshader/ui/screens/library_screen.dart';
import 'package:syntshader/ui/screens/settings_screen.dart';

class VisualScreen extends ConsumerStatefulWidget {
  const VisualScreen({super.key});

  @override
  ConsumerState<VisualScreen> createState() => _VisualScreenState();
}

class _VisualScreenState extends ConsumerState<VisualScreen> {
  bool _audioInitAttempted = false;
  bool _menuOpen = false;
  int _menuFocus = 0;
  final FocusNode _focusNode = FocusNode();

  List<List<int>> get _gridRows {
    if (Platform.isWindows) return const [[0, 1, 2, 4], [3]];
    return const [[0, 1, 2], [3]];
  }

  @override
  void initState() {
    super.initState();
    ref.read(midiStateProvider.notifier).onNoteSceneSwitch = (index) {
      final presets = ref.read(visualStateProvider).orderedPresets;
      if (presets.isEmpty) return;
      final idx = index % presets.length;
      ref.read(visualStateProvider.notifier).selectPreset(presets[idx]);
    };
    WidgetsBinding.instance.addPostFrameCallback((_) {
      _focusNode.requestFocus();
      _tryInitAudio();
    });
  }

  @override
  void dispose() {
    _focusNode.dispose();
    super.dispose();
  }

  void _tryInitAudio() {
    if (_audioInitAttempted) return;
    _audioInitAttempted = true;
    final audio = ref.read(audioStateProvider.notifier);
    audio.initAudio();
    audio.startMidiBridge();
    Future.microtask(() {
      final xpMidi = ref.read(crossPlatformMidiProvider);
      final state = ref.read(audioStateProvider);
      if (state.selectedDeviceId == null && xpMidi.connectedDevices.isNotEmpty) {
        audio.selectDevice(xpMidi.connectedDevices.first.id);
      }
    });
  }

  void _switchPreset(bool next) {
    final state = ref.read(visualStateProvider);
    final presets = state.orderedPresets;
    if (presets.isEmpty) return;
    final currentId = state.activePreset?.id;
    if (currentId == null) return;
    final i = presets.indexWhere((p) => p.id == currentId);
    if (i < 0) return;
    final j = next
        ? (i + 1) % presets.length
        : (i - 1 + presets.length) % presets.length;
    ref.read(visualStateProvider.notifier).selectPreset(presets[j]);
  }

  Future<void> _buildApk() async {
    final confirmed = await showDialog<bool>(
      context: context,
      builder: (ctx) => AlertDialog(
        backgroundColor: const Color(0xFF1A1A1A),
        title: const Text('Build APK', style: TextStyle(color: Colors.white)),
        content: const Text('Build release APK for Android TV?', style: TextStyle(color: Colors.white70)),
        actions: [
          TextButton(onPressed: () => Navigator.pop(ctx, false), child: const Text('Cancel')),
          TextButton(onPressed: () => Navigator.pop(ctx, true), child: const Text('Build', style: TextStyle(color: Colors.cyan))),
        ],
      ),
    );
    if (confirmed != true) return;

    if (!mounted) return;
    showDialog(
      barrierDismissible: false,
      context: context,
      builder: (_) => const AlertDialog(
        backgroundColor: Color(0xFF1A1A1A),
        content: Row(
          children: [
            SizedBox(width: 24, height: 24, child: CircularProgressIndicator(strokeWidth: 2.5, color: Colors.cyan)),
            SizedBox(width: 20),
            Text('Building APK...', style: TextStyle(color: Colors.white)),
          ],
        ),
      ),
    );

    try {
      final result = await Process.run('flutter', ['build', 'apk', '--release']);
      if (!mounted) return;
      Navigator.of(context, rootNavigator: true).pop();
      if (result.exitCode == 0) {
        final apkPath = '${Directory.current.path}\\build\\app\\outputs\\flutter-apk\\app-release.apk';
        Process.run('explorer', ['/select,$apkPath']);
        if (mounted) {
          ScaffoldMessenger.of(context).showSnackBar(
            const SnackBar(content: Text('APK build complete'), backgroundColor: Color(0xFF1A1A1A)),
          );
        }
      } else {
        _showBuildError(result.stderr as String);
      }
    } catch (e) {
      if (!mounted) return;
      Navigator.of(context, rootNavigator: true).pop();
      _showBuildError(e.toString());
    }
  }

  void _showBuildError(String message) {
    showDialog(
      context: context,
      builder: (ctx) => AlertDialog(
        backgroundColor: const Color(0xFF1A1A1A),
        title: const Text('Build Failed', style: TextStyle(color: Colors.red)),
        content: Text(message, style: const TextStyle(color: Colors.white70, fontSize: 13)),
        actions: [
          TextButton(onPressed: () => Navigator.pop(ctx), child: const Text('OK', style: TextStyle(color: Colors.cyan))),
        ],
      ),
    );
  }

  void _toggleMenu() {
    setState(() {
      _menuOpen = !_menuOpen;
      if (_menuOpen) _menuFocus = 0;
    });
  }

  void _navigateTo(Widget screen) {
    _menuOpen = false;
    Navigator.of(context).push(
      PageRouteBuilder(
        pageBuilder: (context, animation, secondaryAnimation) => screen,
        transitionsBuilder: (context, anim, secondaryAnimation, child) =>
          FadeTransition(opacity: anim, child: child),
        transitionDuration: const Duration(milliseconds: 200),
      ),
    );
  }

  int _rowOf(int idx) {
    for (int r = 0; r < _gridRows.length; r++) {
      if (_gridRows[r].contains(idx)) return r;
    }
    return 0;
  }

  int _colInRow(int idx) {
    for (final row in _gridRows) {
      final c = row.indexOf(idx);
      if (c >= 0) return c;
    }
    return 0;
  }

  void _menuMoveLeft() {
    setState(() {
      final row = _gridRows[_rowOf(_menuFocus)];
      final col = row.indexOf(_menuFocus);
      if (col > 0) _menuFocus = row[col - 1];
    });
  }

  void _menuMoveRight() {
    setState(() {
      final row = _gridRows[_rowOf(_menuFocus)];
      final col = row.indexOf(_menuFocus);
      if (col < row.length - 1) _menuFocus = row[col + 1];
    });
  }

  void _menuMoveUp() {
    setState(() {
      final r = _rowOf(_menuFocus);
      if (r == 0) return;
      final col = _colInRow(_menuFocus);
      final prevRow = _gridRows[r - 1];
      _menuFocus = prevRow[col < prevRow.length ? col : prevRow.length - 1];
    });
  }

  void _menuMoveDown() {
    setState(() {
      final r = _rowOf(_menuFocus);
      if (r == _gridRows.length - 1) return;
      final col = _colInRow(_menuFocus);
      final nextRow = _gridRows[r + 1];
      _menuFocus = nextRow[col < nextRow.length ? col : nextRow.length - 1];
    });
  }

  void _menuActivate() {
    switch (_menuFocus) {
      case 0: _navigateTo(const LibraryScreen()); break;
      case 1: _navigateTo(const SettingsScreen()); break;
      case 2: ref.read(appSettingsProvider.notifier).toggleHud(); setState(() {}); break;
      case 3: setState(() => _menuOpen = false); break;
      case 4: _buildApk(); break;
    }
  }

  KeyEventResult _handleKeyEvent(FocusNode node, KeyEvent event) {
    if (event is! KeyDownEvent && event is! KeyRepeatEvent) {
      return KeyEventResult.ignored;
    }
    final key = event.logicalKey;

    if (key == LogicalKeyboardKey.escape || key == LogicalKeyboardKey.goBack) {
      if (_menuOpen) {
        setState(() => _menuOpen = false);
        return KeyEventResult.handled;
      }
      return KeyEventResult.ignored;
    }

    if (_menuOpen) {
      if (key == LogicalKeyboardKey.arrowLeft) { _menuMoveLeft(); return KeyEventResult.handled; }
      if (key == LogicalKeyboardKey.arrowRight) { _menuMoveRight(); return KeyEventResult.handled; }
      if (key == LogicalKeyboardKey.arrowUp) { _menuMoveUp(); return KeyEventResult.handled; }
      if (key == LogicalKeyboardKey.arrowDown) { _menuMoveDown(); return KeyEventResult.handled; }
      if (key == LogicalKeyboardKey.enter || key == LogicalKeyboardKey.select ||
          key == LogicalKeyboardKey.numpadEnter || key == LogicalKeyboardKey.space) {
        _menuActivate();
        return KeyEventResult.handled;
      }
      return KeyEventResult.ignored;
    }

    if (key == LogicalKeyboardKey.arrowLeft || key == LogicalKeyboardKey.arrowRight) {
      _switchPreset(key == LogicalKeyboardKey.arrowRight);
      return KeyEventResult.handled;
    }
    if (key == LogicalKeyboardKey.arrowUp || key == LogicalKeyboardKey.arrowDown) {
      return KeyEventResult.handled;
    }
    if (key == LogicalKeyboardKey.enter || key == LogicalKeyboardKey.select ||
        key == LogicalKeyboardKey.numpadEnter || key == LogicalKeyboardKey.space) {
      _toggleMenu();
      return KeyEventResult.handled;
    }

    return KeyEventResult.ignored;
  }

  @override
  Widget build(BuildContext context) {
    final settings = ref.watch(appSettingsProvider);
    final visualState = ref.watch(visualStateProvider);

    return Focus(
      focusNode: _focusNode,
      onKeyEvent: _handleKeyEvent,
      child: PopScope(
      canPop: false,
      onPopInvokedWithResult: (didPop, _) {
        if (_menuOpen) {
          setState(() => _menuOpen = false);
          return;
        }
        showDialog(
          context: context,
          builder: (_) => AlertDialog(
            backgroundColor: const Color(0xFF1A1A1A),
            title: const Text('Exit SyntShader?', style: TextStyle(color: Colors.white)),
            actions: [
              TextButton(
                onPressed: () => Navigator.pop(context),
                child: const Text('Cancel'),
              ),
              TextButton(
                onPressed: () => Navigator.of(context).pop(),
                child: const Text('Exit', style: TextStyle(color: Colors.red)),
              ),
            ],
          ),
        );
      },
      child: Scaffold(
        backgroundColor: Colors.black,
        body: Stack(
            children: [
              const VisualViewport(),

              if (settings.showHud) ParamOverlay(),
              if (settings.showMidiMonitor)
                const Positioned(bottom: 16, left: 16, child: MidiMonitor()),

              if (_menuOpen)
                Positioned(
                  bottom: 0,
                  left: 0,
                  right: 0,
                  child: _MenuOverlay(
                    focusIndex: _menuFocus,
                    currentPreset: visualState.activePreset,
                    showHud: settings.showHud,
                    showBuildButton: Platform.isWindows,
                  ),
                ),
            ],
          ),
        ),
      ),
    );
  }
}

class _MenuOverlay extends StatelessWidget {
  final int focusIndex;
  final VisualPreset? currentPreset;
  final bool showHud;
  final bool showBuildButton;

  const _MenuOverlay({
    required this.focusIndex,
    required this.currentPreset,
    required this.showHud,
    required this.showBuildButton,
  });

  @override
  Widget build(BuildContext context) {
    return Container(
      padding: const EdgeInsets.fromLTRB(24, 16, 24, 24),
      decoration: BoxDecoration(
        color: const Color(0xF01A1A1A),
        borderRadius: const BorderRadius.vertical(top: Radius.circular(16)),
        border: Border(top: BorderSide(color: Colors.white.withValues(alpha: 0.1))),
      ),
      child: Column(
        mainAxisSize: MainAxisSize.min,
        children: [
          Row(
            children: [
              Text((currentPreset?.name ?? '').toUpperCase(),
                  style: TextStyle(color: Colors.grey[600], fontSize: 10, letterSpacing: 1.2)),
              const Spacer(),
              _MenuItem(
                focused: focusIndex == 3,
                child: Icon(Icons.close, size: 20, color: focusIndex == 3 ? Colors.cyan : Colors.white70),
              ),
            ],
          ),
          const SizedBox(height: 16),
          Container(
            width: double.infinity,
            padding: const EdgeInsets.symmetric(vertical: 10),
            decoration: BoxDecoration(
              color: Colors.white.withValues(alpha: 0.06),
              borderRadius: BorderRadius.circular(8),
            ),
            child: Text(
              currentPreset?.name ?? '',
              textAlign: TextAlign.center,
              style: const TextStyle(color: Colors.white, fontSize: 18, fontWeight: FontWeight.w600),
            ),
          ),
          const SizedBox(height: 16),
          Row(
            mainAxisAlignment: MainAxisAlignment.spaceEvenly,
            children: [
              _MenuIconItem(
                focused: focusIndex == 0,
                icon: Icons.auto_awesome,
                label: 'Library',
              ),
              _MenuIconItem(
                focused: focusIndex == 1,
                icon: Icons.settings,
                label: 'Settings',
              ),
              _MenuIconItem(
                focused: focusIndex == 2,
                icon: showHud ? Icons.visibility : Icons.visibility_off,
                label: 'HUD',
              ),
              if (showBuildButton)
                _MenuIconItem(
                  focused: focusIndex == 4,
                  icon: Icons.build,
                  label: 'Build',
                ),
            ],
          ),
        ],
      ),
    );
  }
}

class _MenuItem extends StatelessWidget {
  final bool focused;
  final Widget child;
  const _MenuItem({required this.focused, required this.child});

  @override
  Widget build(BuildContext context) {
    return Container(
      width: 48,
      height: 48,
      decoration: BoxDecoration(
        color: focused ? Colors.cyan.withValues(alpha: 0.25) : Colors.white.withValues(alpha: 0.05),
        borderRadius: BorderRadius.circular(10),
        border: Border.all(
          color: focused ? Colors.cyan : Colors.white.withValues(alpha: 0.1),
          width: focused ? 2.5 : 1.0,
        ),
        boxShadow: focused
            ? [BoxShadow(color: Colors.cyan.withValues(alpha: 0.4), blurRadius: 12, spreadRadius: 1)]
            : null,
      ),
      alignment: Alignment.center,
      child: child,
    );
  }
}

class _MenuIconItem extends StatelessWidget {
  final bool focused;
  final IconData icon;
  final String label;
  const _MenuIconItem({required this.focused, required this.icon, required this.label});

  @override
  Widget build(BuildContext context) {
    return Container(
      width: 88,
      height: 74,
      decoration: BoxDecoration(
        color: focused ? Colors.cyan.withValues(alpha: 0.2) : Colors.white.withValues(alpha: 0.03),
        borderRadius: BorderRadius.circular(12),
        border: Border.all(
          color: focused ? Colors.cyan : Colors.white.withValues(alpha: 0.08),
          width: focused ? 2.5 : 1.0,
        ),
        boxShadow: focused
            ? [BoxShadow(color: Colors.cyan.withValues(alpha: 0.35), blurRadius: 12, spreadRadius: 1)]
            : null,
      ),
      child: Column(
        mainAxisAlignment: MainAxisAlignment.center,
        children: [
          Icon(icon, color: focused ? Colors.cyan : Colors.grey, size: 24),
          const SizedBox(height: 4),
          Text(label,
              style: TextStyle(color: focused ? Colors.cyan : Colors.grey[500], fontSize: 11, fontWeight: focused ? FontWeight.bold : FontWeight.normal)),
        ],
      ),
    );
  }
}
