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

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(127.1, 311.7))) * 43758.5453);
}

float noise(vec2 p) {
    vec2 i = floor(p);
    vec2 f = fract(p);
    f = f * f * (3.0 - 2.0 * f);
    return mix(mix(hash(i), hash(i + vec2(1.0, 0.0)), f.x),
               mix(hash(i + vec2(0.0, 1.0)), hash(i + vec2(1.0, 1.0)), f.x), f.y);
}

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
    float density = 10.0 + u_cc6 * 90.0;
    float speed = 0.5 + u_cc5 * 4.0;
    float fieldStrength = 0.1 + u_cc7 * 2.0;

    float brightness = u_cc8;
    int particleCount = int(density);
    float total = 0.0;

    for (int i = 0; i < 100; i++) {
        if (i >= particleCount) break;
        float fi = float(i) / float(particleCount);

        float px = noise(vec2(fi * 13.7 + u_time * speed * 0.1, 0.3));
        float py = noise(vec2(fi * 23.1 - u_time * speed * 0.15, 0.7));
        vec2 particlePos = vec2(px - 0.5, py - 0.5) * fieldStrength;

        for (int j = 0; j < 16; j++) {
            if (float(j) >= u_note_count) break;
            float angle = u_note_pitch[j] * 6.28318;
            vec2 notePos = vec2(cos(angle), sin(angle)) * 0.5;
            float pull = u_note_velocity[j] * exp(-u_note_age[j] * 2.0) * (0.3 + u_cc3 * 2.0);
            vec2 offset = (notePos - particlePos) * pull * 0.02;
            particlePos += offset;
        }

        float d = length(p - particlePos);
        float size = 0.003 + fi * 0.008 * u_cc4;
        float glow = exp(-d * d / (size * size));
        total += glow;
    }

    float triggerGlow = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_trigger_count) break;
        float tdecay = exp(-u_trigger_time[i] * 1.5);
        float angle = u_trigger_pitch[i] * 6.28318;
        vec2 tpos = vec2(cos(angle), sin(angle)) * 0.3;
        float td = length(p - tpos);
        triggerGlow += u_trigger_velocity[i] * tdecay * exp(-td * 4.0);
    }

    float bpmPulse = 1.0;
    if (u_bpm > 0.0) {
        float bp = mod(u_time, 60.0 / u_bpm) / (60.0 / u_bpm);
        bpmPulse = 1.0 + sin(bp * 6.28318) * 0.15;
    }

    total = total / (1.0 + total * 2.0);
    vec3 bg = hsv2rgb(vec3(hue, u_cc2, brightness * 0.05));
    vec3 fg = hsv2rgb(vec3(fract(hue + 0.5), 0.6, 0.9));
    vec3 color = mix(bg, fg, total * bpmPulse * u_cc6);
    color += triggerGlow * vec3(1.0, 0.6, 0.2) * u_cc5;

    float drumBlast = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_drum_count) break;
        float ddecay = exp(-u_drum_age[i] * 6.0);
        float distC = length(p);
        drumBlast += u_drum_velocity[i] * ddecay * exp(-distC * 5.0);
    }
    color += drumBlast * vec3(1.0, 0.95, 0.6) * 2.0;

    fragColor = vec4(color, 1.0);
}
