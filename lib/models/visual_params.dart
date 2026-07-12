class VisualParams {
  final double slider1;
  final double slider2;
  final double slider3;
  final double slider4;
  final double slider5;
  final double slider6;
  final double slider7;
  final double slider8;

  const VisualParams({
    this.slider1 = 0.0,
    this.slider2 = 0.0,
    this.slider3 = 0.0,
    this.slider4 = 0.0,
    this.slider5 = 0.0,
    this.slider6 = 0.0,
    this.slider7 = 0.0,
    this.slider8 = 0.0,
  });

  VisualParams updateSlider(int sliderIndex, double normalizedValue) {
    switch (sliderIndex) {
      case 1: return VisualParams(slider1: normalizedValue, slider2: slider2, slider3: slider3, slider4: slider4, slider5: slider5, slider6: slider6, slider7: slider7, slider8: slider8);
      case 2: return VisualParams(slider1: slider1, slider2: normalizedValue, slider3: slider3, slider4: slider4, slider5: slider5, slider6: slider6, slider7: slider7, slider8: slider8);
      case 3: return VisualParams(slider1: slider1, slider2: slider2, slider3: normalizedValue, slider4: slider4, slider5: slider5, slider6: slider6, slider7: slider7, slider8: slider8);
      case 4: return VisualParams(slider1: slider1, slider2: slider2, slider3: slider3, slider4: normalizedValue, slider5: slider5, slider6: slider6, slider7: slider7, slider8: slider8);
      case 5: return VisualParams(slider1: slider1, slider2: slider2, slider3: slider3, slider4: slider4, slider5: normalizedValue, slider6: slider6, slider7: slider7, slider8: slider8);
      case 6: return VisualParams(slider1: slider1, slider2: slider2, slider3: slider3, slider4: slider4, slider5: slider5, slider6: normalizedValue, slider7: slider7, slider8: slider8);
      case 7: return VisualParams(slider1: slider1, slider2: slider2, slider3: slider3, slider4: slider4, slider5: slider5, slider6: slider6, slider7: normalizedValue, slider8: slider8);
      case 8: return VisualParams(slider1: slider1, slider2: slider2, slider3: slider3, slider4: slider4, slider5: slider5, slider6: slider6, slider7: slider7, slider8: normalizedValue);
      default: return this;
    }
  }

  double getSlider(int sliderIndex) {
    return switch (sliderIndex) {
      1 => slider1,
      2 => slider2,
      3 => slider3,
      4 => slider4,
      5 => slider5,
      6 => slider6,
      7 => slider7,
      8 => slider8,
      _ => 0.0,
    };
  }
}

class ActiveNote {
  final int note;
  final double normalizedPitch;
  final double velocity;
  final int channel;
  final DateTime triggeredAt;

  const ActiveNote({
    required this.note,
    required this.normalizedPitch,
    required this.velocity,
    required this.channel,
    required this.triggeredAt,
  });

  double get age => DateTime.now().difference(triggeredAt).inMilliseconds / 1000.0;
}

enum TriggerType { instrument, drum }

class NoteTrigger {
  final int note;
  final double normalizedPitch;
  final double velocity;
  final int channel;
  final DateTime triggeredAt;
  final TriggerType type;

  const NoteTrigger({
    required this.note,
    required this.normalizedPitch,
    required this.velocity,
    this.channel = 0,
    required this.triggeredAt,
    this.type = TriggerType.instrument,
  });

  double get age => DateTime.now().difference(triggeredAt).inMilliseconds / 1000.0;
}
