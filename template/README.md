# SyntShader Visual Template

This is the official SyntShader shader template for creating custom visuals.

## Quick Start

1. Copy `shader.frag` and `manifest.json` to a new folder
2. Edit `shader.frag` with your GLSL code (keep all uniform declarations)
3. Update `manifest.json` with your visual's name and parameters
4. Test in any browser: open `../shader_editor/index.html`
5. Zip the files (not the folder) and rename to `.syntshader`
6. Load on SyntShader via USB or internal storage

## GLSL Format

All SyntShader visuals use Flutter's FragmentProgram format:
- Start with `#include <flutter/runtime_effect.glsl>`
- Output to `out vec4 fragColor;` (not `gl_FragColor`)
- Use `FlutterFragCoord()` instead of `gl_FragCoord`
- All uniforms are `float` type (even counts are float)

## Standard Uniforms

See `../doc/SYNTSHADER_Visual_Spec.md` for the complete uniform reference.

All 87 uniform values are set every frame by the engine.
You must declare ALL uniforms listed in the template — unused ones won't cause errors.

## MIDI CC to Visual Parameter Mapping

The 8 CC sliders map to `u_cc1` through `u_cc8`. Users assign physical MIDI CC numbers to
these slots in SyntShader Settings. Each shader's `manifest.json` defines human-readable names.

## Testing Tips

- Use the web shader editor (`shader_editor/index.html`) for instant feedback
- Simulate MIDI with the CC sliders on the right panel
- Press A-K keys to trigger simulated notes
- The editor preprocesses Flutter-specific syntax for WebGL compatibility
