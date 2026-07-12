class SynthEngine {
  bool get isInitialized => false;
  bool get isAvailable => false;

  Future<void> init() async {}
  Future<int> loadSoundfont({required String filePath, int bank = 0, int program = 0}) async => 1;
  Future<int> loadSoundfontAsset({required String assetPath, int bank = 0, int program = 0}) async => 1;
  Future<void> noteOn({required int channel, required int key, int velocity = 100, int sfId = 1}) async {}
  Future<void> noteOff({required int channel, required int key, int sfId = 1}) async {}
  Future<void> controlChange({required int controller, required int value, int channel = 0, int sfId = 1}) async {}
  Future<void> setMasterGain(double gain) async {}
  Future<void> selectInstrument({required int sfId, required int program, int channel = 0, int bank = 0}) async {}
  Future<void> panic() async {}
  Future<void> dispose() async {}
}
