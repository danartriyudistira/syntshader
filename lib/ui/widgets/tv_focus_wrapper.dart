import 'package:flutter/material.dart';
import 'package:dpad/dpad.dart';

class TvFocusWrapper extends StatelessWidget {
  final Widget child;
  final VoidCallback? onSelect;
  final ValueChanged<bool>? onFocusChange;

  const TvFocusWrapper({
    super.key,
    required this.child,
    this.onSelect,
    this.onFocusChange,
  });

  @override
  Widget build(BuildContext context) {
    return DpadFocusable(
      onFocusChange: onFocusChange,
      onSelect: () => onSelect?.call(),
      child: child,
    );
  }
}
