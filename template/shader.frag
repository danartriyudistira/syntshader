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
    float dist = length(p);
    float speed = 0.2 + u_cc5 * 3.0;
    float wave = sin(dist * (10.0 + u_cc2 * 20.0) - u_time * speed) * 0.5 + 0.5;

    vec3 baseColor = hsv2rgb(vec3(hue, u_cc2, 0.08 + u_cc8 * 0.25));

    float notePulse = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_trigger_count) break;
        float decay = exp(-u_trigger_time[i] * 3.0);
        float angPos = u_trigger_pitch[i] * 6.28318;
        vec2 noteDir = vec2(cos(angPos), sin(angPos));
        float proj = dot(p, noteDir);
        notePulse += u_trigger_velocity[i] * decay * exp(-abs(proj) * 2.0);
    }

    float rings = 0.0;
    for (int i = 0; i < 16; i++) {
        if (float(i) >= u_note_count) break;
        float ringDist = abs(dist - u_note_pitch[i] * 0.8);
        rings += u_note_velocity[i] * exp(-ringDist * 15.0);
    }

    vec3 color = baseColor * (0.3 + wave * 0.5 * u_cc3);
    color += vec3(0.8, 0.4, 0.2) * notePulse * u_cc6;
    color += vec3(0.2, 0.6, 1.0) * rings * u_cc5;
    color += u_cc4 * 0.5 * (1.0 - dist * 2.0);

    float drumBurst = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_drum_count) break;
        float ddecay = exp(-u_drum_age[i] * 6.0);
        float dang = u_drum_pitch[i] * 6.28318;
        vec2 dpos = vec2(cos(dang), sin(dang)) * 0.3;
        float ddist = length(p - dpos);
        drumBurst += u_drum_velocity[i] * ddecay * exp(-ddist * 6.0);
    }
    color += drumBurst * vec3(1.0, 0.85, 0.4) * 1.5;

    fragColor = vec4(color, 1.0);
}
