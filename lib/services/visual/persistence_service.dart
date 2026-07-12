import 'dart:convert';
import 'dart:io';
import 'package:path_provider/path_provider.dart';

class PersistenceService {
  static const _fileName = 'preset_order.json';

  Future<String> get _filePath async {
    final dir = await getApplicationDocumentsDirectory();
    return '${dir.path}/$_fileName';
  }

  Future<void> saveOrder(List<String> orderedIds) async {
    final path = await _filePath;
    final data = jsonEncode({'order': orderedIds});
    await File(path).writeAsString(data);
  }

  Future<List<String>?> loadOrder() async {
    try {
      final path = await _filePath;
      final file = File(path);
      if (!file.existsSync()) return null;
      final data = jsonDecode(await file.readAsString()) as Map<String, dynamic>;
      final order = data['order'] as List;
      return order.cast<String>();
    } catch (_) {
      return null;
    }
  }
}
