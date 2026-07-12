class CCMapping {
  final int slider1;
  final int slider2;
  final int slider3;
  final int slider4;
  final int slider5;
  final int slider6;
  final int slider7;
  final int slider8;

  const CCMapping({
    this.slider1 = 1,
    this.slider2 = 2,
    this.slider3 = 3,
    this.slider4 = 4,
    this.slider5 = 5,
    this.slider6 = 6,
    this.slider7 = 7,
    this.slider8 = 8,
  });

  int? whichSlider(int ccNumber) {
    if (slider1 == ccNumber) return 1;
    if (slider2 == ccNumber) return 2;
    if (slider3 == ccNumber) return 3;
    if (slider4 == ccNumber) return 4;
    if (slider5 == ccNumber) return 5;
    if (slider6 == ccNumber) return 6;
    if (slider7 == ccNumber) return 7;
    if (slider8 == ccNumber) return 8;
    return null;
  }

  int forSlot(int slot) {
    return switch (slot) {
      1 => slider1,
      2 => slider2,
      3 => slider3,
      4 => slider4,
      5 => slider5,
      6 => slider6,
      7 => slider7,
      8 => slider8,
      _ => slot,
    };
  }

  CCMapping copyWith({
    int? slider1, int? slider2, int? slider3, int? slider4,
    int? slider5, int? slider6, int? slider7, int? slider8,
  }) {
    return CCMapping(
      slider1: slider1 ?? this.slider1,
      slider2: slider2 ?? this.slider2,
      slider3: slider3 ?? this.slider3,
      slider4: slider4 ?? this.slider4,
      slider5: slider5 ?? this.slider5,
      slider6: slider6 ?? this.slider6,
      slider7: slider7 ?? this.slider7,
      slider8: slider8 ?? this.slider8,
    );
  }

  Map<String, dynamic> toJson() => {
    'slider1': slider1,
    'slider2': slider2,
    'slider3': slider3,
    'slider4': slider4,
    'slider5': slider5,
    'slider6': slider6,
    'slider7': slider7,
    'slider8': slider8,
  };

  factory CCMapping.fromJson(Map<String, dynamic> json) => CCMapping(
    slider1: json['slider1'] as int? ?? 1,
    slider2: json['slider2'] as int? ?? 2,
    slider3: json['slider3'] as int? ?? 3,
    slider4: json['slider4'] as int? ?? 4,
    slider5: json['slider5'] as int? ?? 5,
    slider6: json['slider6'] as int? ?? 6,
    slider7: json['slider7'] as int? ?? 7,
    slider8: json['slider8'] as int? ?? 8,
  );
}
