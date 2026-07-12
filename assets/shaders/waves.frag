#include <flutter/runtime_effect.glsl>

uniform float   u_time;
uniform vec2    u_resolution;
uniform float   u_bpm;
uniform float   u_cc1;
uniform float   u_cc2;
uniform float   u_cc3;
uniform float   u_cc4;
uniform float   u_cc5;
uniform float   u_cc6;
uniform float   u_cc7;
uniform float   u_cc8;
uniform float   u_note_count;
uniform float   u_note_pitch[16];
uniform float   u_note_velocity[16];
uniform float   u_note_age[16];
uniform float   u_trigger_count;
uniform float   u_trigger_pitch[8];
uniform float   u_trigger_velocity[8];
uniform float   u_trigger_time[8];
uniform float   u_drum_count;
uniform float   u_drum_pitch[8];
uniform float   u_drum_velocity[8];
uniform float   u_drum_age[8];

out vec4 fragColor;

vec3 hsv2rgb(vec3 c) {
    vec4 K = vec4(1.0, 2.0 / 3.0, 1.0 / 3.0, 3.0);
    vec3 p = abs(fract(c.xxx + K.xyz) * 6.0 - K.www);
    return c.z * mix(K.xxx, clamp(p - K.xxx, 0.0, 1.0), c.y);
}

void main() {
    vec2 uv = FlutterFragCoord().xy / u_resolution;
    vec2 p = uv - 0.5;
    p.x *= u_resolution.x / u_resolution.y;

    float hue = u_cc1;
    float waveCount = 2.0 + u_cc2 * 18.0;
    float speed = 1.0 + u_cc5 * 5.0;
    float zoom = 0.5 + u_cc4 * 4.0;

    float wave = 0.0;
    float x = p.x * zoom;
    float y = p.y * zoom;

    for (float f = 1.0; f <= 6.0; f += 1.0) {
        float freq = f * waveCount;
        float amp = 0.4 / f;
        wave += sin(y * freq + u_time * speed * (1.0 + f * 0.2)) * amp;
        wave += cos(x * freq * 1.3 - u_time * speed * 0.8 * f) * amp * 0.7;
    }
    wave = wave * 0.5 + 0.5;

    float noteLines = 0.0;
    for (int i = 0; i < 16; i++) {
        if (float(i) >= u_note_count) break;
        float lineDist = abs(p.x - (u_note_pitch[i] - 0.5) * 0.8);
        float decay = exp(-u_note_age[i] * 2.0);
        noteLines += u_note_velocity[i] * decay * exp(-lineDist * 6.0);
    }

    float triggers = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_trigger_count) break;
        float tdecay = exp(-u_trigger_time[i] * 2.5);
        vec2 tpos = vec2((u_trigger_pitch[i] - 0.5) * 1.2, sin(u_trigger_pitch[i] * 10.0) * 0.5);
        float td = length(p - tpos);
        triggers += u_trigger_velocity[i] * tdecay * exp(-td * 3.0);
    }

    float bpmWave = 0.0;
    if (u_bpm > 0.0) {
        float bp = mod(u_time, 60.0 / u_bpm) / (60.0 / u_bpm);
        bpmWave = sin(bp * 6.28318) * 0.5 + 0.5;
    }

    vec3 c1 = hsv2rgb(vec3(hue, 0.7, 0.6));
    vec3 c2 = hsv2rgb(vec3(fract(hue + 0.33), 0.8, 0.5));
    vec3 c3 = hsv2rgb(vec3(fract(hue + 0.66), 0.6, 0.4));

    vec3 color = mix(c2, c1, wave * u_cc3);
    color = mix(color, c3, uv.y * u_cc7);
    color += noteLines * vec3(1.0, 0.6, 0.2) * u_cc6;
    color += triggers * vec3(0.3, 0.7, 1.0) * u_cc5;
    color += bpmWave * 0.06 * u_cc8;
    color *= u_cc8 * 0.5 + 0.75;

    float drumFlash = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_drum_count) break;
        float ddecay = exp(-u_drum_age[i] * 5.0);
        float dang = u_drum_pitch[i] * 6.28318;
        vec2 dpos = vec2(cos(dang), sin(dang)) * 0.4;
        float ddist = length(p - dpos);
        drumFlash += u_drum_velocity[i] * ddecay * exp(-ddist * 5.0);
    }
    color += drumFlash * vec3(1.0, 0.9, 0.5);

    fragColor = vec4(color, 1.0);
}
