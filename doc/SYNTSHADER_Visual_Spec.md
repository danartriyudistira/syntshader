# SYNTSHADER Visual Specification v1.0

## Overview

SYNTSHADER visual files are Flutter-compatible GLSL fragment shaders packaged as `.SYNTSHADER` ZIP archives.
The SYNTSHADER engine injects 111 uniform floats every frame — MIDI CC values, note data, trigger events, drum hits, and timing.

## File Format

A `.SYNTSHADER` file is a ZIP archive containing:

```
my_visual.SYNTSHADER
├── manifest.json    (required)
├── shader.frag      (required)
└── preview.png      (optional, 320x180)
```

### manifest.json

```json
{
  "format_version": "1.0",
  "name": "Visual Name",
  "author": "Author",
  "version": "1.0.0",
  "description": "Description",
  "visual_type": "universal",
  "shader": "shader.frag",
  "preview": "preview.png",
  "parameters": [
    { "uniform": "u_cc1", "name": "Hue", "default": 0.5, "min": 0.0, "max": 1.0 },
    { "uniform": "u_cc2", "name": "Saturation", "default": 0.5, "min": 0.0, "max": 1.0 }
  ]
}

`visual_type` can be `"universal"`, `"drum"`, or `"instrument"`. Drum visuals process channel 10 (GM drums) as percussive triggers. Instrument visuals process all other channels as sustained notes.
```

## Shader Template

All SYNTSHADER shaders must declare the following uniforms. The engine sets these every frame.

### Required Header
```glsl
#include <flutter/runtime_effect.glsl>
```

### System Uniforms

| Uniform | Type | Description |
|---|---|---|
| `u_time` | float | Elapsed time in seconds |
| `u_resolution` | vec2 | Viewport size in pixels (width, height) |
| `u_bpm` | float | MIDI clock BPM (0 if no clock) |

### MIDI CC Sliders (normalized 0.0 - 1.0)

| Uniform | Default CC# | Description |
|---|---|---|
| `u_cc1` | 1 | Hue / Color |
| `u_cc2` | 2 | Saturation / Density |
| `u_cc3` | 3 | Distortion / Blend |
| `u_cc4` | 4 | Zoom / Scale / Size |
| `u_cc5` | 5 | Speed / Rate |
| `u_cc6` | 6 | Intensity / Density |
| `u_cc7` | 7 | Warp / Field Strength |
| `u_cc8` | 8 | Background / Brightness |

### Active Notes (up to 16 simultaneous)

| Uniform | Type | Description |
|---|---|---|
| `u_note_count` | float | Number of currently active notes |
| `u_note_pitch[16]` | float[16] | Normalized pitch (0.0 = C0, 1.0 = C10) |
| `u_note_velocity[16]` | float[16] | Velocity (0.0 - 1.0) |
| `u_note_age[16]` | float[16] | Seconds since note was triggered |

### Recent Triggers (last 8 note-on events — instrument channels)

| Uniform | Type | Description |
|---|---|---|
| `u_trigger_count` | float | Number of recent triggers |
| `u_trigger_pitch[8]` | float[8] | Normalized pitch |
| `u_trigger_velocity[8]` | float[8] | Velocity |
| `u_trigger_time[8]` | float[8] | Seconds since trigger (decays) |

### Drum Triggers (last 8 note-on events on channel 10)

| Uniform | Type | Description |
|---|---|---|
| `u_drum_count` | float | Number of recent drum hits |
| `u_drum_pitch[8]` | float[8] | Normalized pitch (GM drum note) |
| `u_drum_velocity[8]` | float[8] | Velocity |
| `u_drum_age[8]` | float[8] | Seconds since hit (fast decay) |

Drum hits on MIDI channel 10 are routed to `u_drum_*` arrays automatically. All other channels populate `u_note_*` and `u_trigger_*` arrays. Shader authors can render drums as percussive bursts (fast decay) and instrument notes as sustained elements (rings, lines, etc.).

## Writing a Shader

### Minimal Visual
```glsl
#include <flutter/runtime_effect.glsl>

uniform float u_time;
uniform vec2 u_resolution;
uniform float u_cc1;
// ... declare all other uniforms ...

out vec4 fragColor;

void main() {
    vec2 uv = FlutterFragCoord().xy / u_resolution;
    fragColor = vec4(uv, u_cc1, 1.0);
}
```

### Built-in Helpers
- `FlutterFragCoord()` — Returns vec4 with pixel coordinates (replaces `gl_FragCoord`)
- `out vec4 fragColor` — Output color (replaces `gl_FragColor`)

## Testing

Open `shader_editor/index.html` in any browser. It:
- Preprocesses Flutter `#include` and `FlutterFragCoord` for WebGL
- Simulates MIDI CC via sliders
- Simulates note/trigger via keyboard (A-K keys)
- Shows compile errors inline

## Loading on SYNTSHADER

1. Place `.SYNTSHADER` files in `/sdcard/SYNTSHADER/visuals/` on your Android TV
2. Or connect USB drive with `.SYNTSHADER` files in `/SYNTSHADER/visuals/`
3. Open Library screen to browse and select

## Built-in Shaders Reference

| Shader | Key Visual | CC Usage |
|---|---|---|
| **Rings** (default) | Concentric rings + orbiting dots | CC1=hue, CC2=saturation, CC3=ring blend, CC4=size, CC5=speed, CC6=intensity, CC7=warp, CC8=bg brightness |
| **Waves** | Multi-layer interference waves | CC1=hue, CC2=wave count, CC3=blend, CC4=zoom, CC5=speed, CC6=note intensity, CC7=color shift, CC8=bg |
| **Particles** | Noise-based particle field | CC1=hue, CC2=sat, CC3=gravity pull, CC4=size, CC5=speed, CC6=density, CC7=field strength, CC8=brightness |
| **Fractal** | Julia set fractal | CC1=hue, CC2=hue shift, CC3=seed modulation, CC4=zoom, CC5=evolve speed, CC6=iterations, CC7=exponent, CC8=bg |
| **Tunnel** | 3D psychedelic tunnel | CC1=hue, CC2=sat, CC3=twist, CC4=zoom, CC5=speed, CC6=depth, CC7=checker blend, CC8=bg |
