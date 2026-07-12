import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/models/visual_preset.dart';
import 'package:syntshader/services/visual/persistence_service.dart';

class VisualStateNotifier extends StateNotifier<VisualState> {
  VisualStateNotifier() : super(VisualState()) {
    _loadOrder();
  }

  Future<void> _loadOrder() async {
    final saved = await PersistenceService().loadOrder();
    if (saved != null) {
      final ordered = _applyOrder(saved);
      state = VisualState(
        orderedPresets: ordered,
        activePreset: ordered.isNotEmpty ? ordered.first : null,
      );
    } else {
      state = VisualState(
        orderedPresets: VisualPreset.builtInPresets,
        activePreset: VisualPreset.builtInPresets.firstOrNull,
      );
    }
  }

  List<VisualPreset> _applyOrder(List<String> order) {
    final map = {for (final p in VisualPreset.builtInPresets) p.id: p};
    final result = <VisualPreset>[];
    for (final id in order) {
      if (map.containsKey(id)) {
        result.add(map.remove(id)!);
      }
    }
    result.addAll(map.values);
    return result;
  }

  void selectPreset(VisualPreset preset) {
    state = state.copyWith(activePreset: preset);
  }

  void moveUp(int index) {
    if (index <= 0 || index >= state.orderedPresets.length) return;
    final list = [...state.orderedPresets];
    final tmp = list[index];
    list[index] = list[index - 1];
    list[index - 1] = tmp;
    state = state.copyWith(orderedPresets: list);
    PersistenceService().saveOrder(list.map((p) => p.id).toList());
  }

  void moveDown(int index) {
    if (index < 0 || index >= state.orderedPresets.length - 1) return;
    final list = [...state.orderedPresets];
    final tmp = list[index];
    list[index] = list[index + 1];
    list[index + 1] = tmp;
    state = state.copyWith(orderedPresets: list);
    PersistenceService().saveOrder(list.map((p) => p.id).toList());
  }
}

class VisualState {
  final List<VisualPreset> orderedPresets;
  final VisualPreset? activePreset;

  VisualState({
    this.orderedPresets = const [],
    this.activePreset,
  });

  String get activeShaderPath =>
      activePreset?.shaderAssetPath ?? 'assets/shaders/default.frag';

  VisualState copyWith({
    List<VisualPreset>? orderedPresets,
    VisualPreset? activePreset,
  }) {
    return VisualState(
      orderedPresets: orderedPresets ?? this.orderedPresets,
      activePreset: activePreset ?? this.activePreset,
    );
  }
}

final visualStateProvider =
    StateNotifierProvider<VisualStateNotifier, VisualState>((ref) {
  return VisualStateNotifier();
});
