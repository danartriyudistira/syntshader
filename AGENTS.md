# SyntShader — Project Roadmap

## Project Purpose
Visual synth platform: fragment shader player with MIDI controller integration.
Target: Android tablet + Android TV (stability-critical).

## Architecture (Two Separate Apps)

### Phase 1: Player (current — **SyntShader** Flutter app)
- **Shaders are source; app is player.** Zero changes to Dart/Flutter code — only `default.frag` is modified during shader work.
- Single active shader: `assets/shaders/default.frag`
- Uniforms passed by index via `Float32List[111]` — declaration order in `.frag` must match `UniformBridge` layout exactly.
- MIDI → VisualParams→ UniformBridge → shader pipeline.
- `.syntshader` format = single file embedding manifest JSON + shader source + MIDI mappings.
- **Fallback:** failed shader compile → show `default.frag` silently, never crash.
- **Shader safety limits:** no heavy loops, minimal texture ops, avoid expensive math in fragment.
- **MIDI on Android TV:** USB Host / BLE — limited; must handle gracefully when unavailable.

### Phase 2: Editor (future — standalone web app)
- Web-based, multi-platform.
- GLSL live-coding, parameter binding, export `.syntshader`.
- Format 100% compatible with Player output.

## Current State
- **Active work:** `default.frag` — porting ISF "patternblok" style grid typography shader.
- **Current issue:** shader displays black screen. Investigation ongoing (suspect: array initializer syntax, fade logic, or int() usage).
- **Shaders in project:** `default.frag`, `waves.frag`, `particles.frag`, `fractal.frag`, `tunnel.frag`, `template.frag` — all with identical uniform declaration order.
- **Shader convention:** `#include <flutter/runtime_effect.glsl>`, `FlutterFragCoord()`, `out vec4 fragColor`.

## Key Conventions
- Only modify `.frag` files (assets/shaders/). Never touch Dart files for shader work.
- All .frag files share identical uniform block at top (23 uniforms, matching index layout 0-110).
- `flutter analyze` must pass with 0 issues before considering work done.

## Contact
- Report issues: https://github.com/anomalyco/opencode/issues
