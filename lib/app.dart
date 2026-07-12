import 'package:flutter/material.dart';
import 'package:dpad/dpad.dart';
import 'package:flutter_riverpod/flutter_riverpod.dart';
import 'package:syntshader/ui/screens/visual_screen.dart';

class SyntshaderApp extends ConsumerWidget {
  const SyntshaderApp({super.key});

  @override
  Widget build(BuildContext context, WidgetRef ref) {
    return MaterialApp(
      title: 'SyntShader',
      debugShowCheckedModeBanner: false,
      theme: ThemeData(
        brightness: Brightness.dark,
        colorScheme: ColorScheme.fromSeed(
          seedColor: Colors.blue,
          brightness: Brightness.dark,
        ),
        scaffoldBackgroundColor: Colors.black,
      ),
      builder: Dpad.wrap(),
      home: const VisualScreen(),
    );
  }
}
