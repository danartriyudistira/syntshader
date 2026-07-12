import 'package:flutter/material.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/models/visual_preset.dart';
import 'package:syntshader/ui/widgets/tv_focus_wrapper.dart';
import 'package:syntshader/state/visual_state.dart';

class LibraryScreen extends ConsumerWidget {
  const LibraryScreen({super.key});

  @override
  Widget build(BuildContext context, WidgetRef ref) {
    final visualState = ref.watch(visualStateProvider);
    final presets = visualState.orderedPresets;
    final activeId = visualState.activePreset?.id;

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
                    'Visual Library',
                    style: TextStyle(color: Colors.white, fontSize: 36, fontWeight: FontWeight.bold),
                  ),
                ],
              ),
              const SizedBox(height: 8),
              Text(
                '${presets.length} shaders. Press BACK to return.',
                style: TextStyle(color: Colors.grey[600], fontSize: 16),
              ),
              const SizedBox(height: 32),
              Expanded(
                child: ListView.builder(
                  itemCount: presets.length,
                  itemBuilder: (context, index) {
                    final preset = presets[index];
                    final isActive = activeId == preset.id;
                    final isFirst = index == 0;
                    final isLast = index == presets.length - 1;
                    return _PresetCard(
                      preset: preset,
                      isActive: isActive,
                      isFirst: isFirst,
                      isLast: isLast,
                      onSelect: () {
                        ref.read(visualStateProvider.notifier).selectPreset(preset);
                        Navigator.pop(context);
                      },
                      onMoveUp: isFirst
                          ? null
                          : () => ref.read(visualStateProvider.notifier).moveUp(index),
                      onMoveDown: isLast
                          ? null
                          : () => ref.read(visualStateProvider.notifier).moveDown(index),
                    );
                  },
                ),
              ),
            ],
          ),
        ),
      ),
    );
  }
}

class _PresetCard extends StatelessWidget {
  final VisualPreset preset;
  final bool isActive;
  final bool isFirst;
  final bool isLast;
  final VoidCallback onSelect;
  final VoidCallback? onMoveUp;
  final VoidCallback? onMoveDown;

  const _PresetCard({
    required this.preset,
    required this.isActive,
    required this.isFirst,
    required this.isLast,
    required this.onSelect,
    this.onMoveUp,
    this.onMoveDown,
  });

  @override
  Widget build(BuildContext context) {
    return Padding(
      padding: const EdgeInsets.only(bottom: 12),
      child: Container(
        decoration: BoxDecoration(
          color: Colors.grey[900],
          borderRadius: BorderRadius.circular(12),
          border: Border.all(
            color: isActive
                ? Colors.cyan.withValues(alpha: 0.7)
                : Colors.grey[800]!,
            width: isActive ? 2 : 1,
          ),
        ),
        child: Row(
          children: [
            Expanded(
              child: TvFocusWrapper(
                onSelect: onSelect,
                child: Padding(
                  padding: const EdgeInsets.symmetric(horizontal: 20, vertical: 16),
                  child: Row(
                    children: [
                      if (isActive)
                        Container(
                          width: 8,
                          height: 8,
                          margin: const EdgeInsets.only(right: 12),
                          decoration: BoxDecoration(
                            shape: BoxShape.circle,
                            color: Colors.cyan,
                            boxShadow: [
                              BoxShadow(
                                color: Colors.cyan.withValues(alpha: 0.5),
                                blurRadius: 6,
                              ),
                            ],
                          ),
                        )
                      else
                        const SizedBox(width: 20),
                      Expanded(
                        child: Column(
                          crossAxisAlignment: CrossAxisAlignment.start,
                          children: [
                            Text(
                              preset.name,
                              style: const TextStyle(
                                color: Colors.white,
                                fontSize: 22,
                                fontWeight: FontWeight.w700,
                              ),
                            ),
                            const SizedBox(height: 4),
                            Text(
                              preset.description,
                              style: TextStyle(color: Colors.grey[500], fontSize: 13),
                              maxLines: 2,
                              overflow: TextOverflow.ellipsis,
                            ),
                          ],
                        ),
                      ),
                    ],
                  ),
                ),
              ),
            ),
            if (onMoveUp != null || onMoveDown != null)
              Padding(
                padding: const EdgeInsets.only(right: 12),
                child: Column(
                  mainAxisSize: MainAxisSize.min,
                  children: [
                    if (onMoveUp != null)
                      TvFocusWrapper(
                        onSelect: onMoveUp,
                        child: Container(
                          width: 36,
                          height: 36,
                          margin: const EdgeInsets.symmetric(vertical: 4),
                          decoration: BoxDecoration(
                            color: Colors.white.withValues(alpha: 0.08),
                            borderRadius: BorderRadius.circular(8),
                          ),
                          child: const Icon(Icons.keyboard_arrow_up, color: Colors.grey, size: 22),
                        ),
                      ),
                    if (onMoveDown != null)
                      TvFocusWrapper(
                        onSelect: onMoveDown,
                        child: Container(
                          width: 36,
                          height: 36,
                          margin: const EdgeInsets.symmetric(vertical: 4),
                          decoration: BoxDecoration(
                            color: Colors.white.withValues(alpha: 0.08),
                            borderRadius: BorderRadius.circular(8),
                          ),
                          child: const Icon(Icons.keyboard_arrow_down, color: Colors.grey, size: 22),
                        ),
                      ),
                  ],
                ),
              ),
          ],
        ),
      ),
    );
  }
}
