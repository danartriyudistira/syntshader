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
    vec2 p = (uv - 0.5) * 2.0;
    p.x *= u_resolution.x / u_resolution.y;

    float hue = u_cc1;
    float twist = 1.0 + u_cc3 * 8.0;
    float speed = 0.5 + u_cc5 * 4.0;
    float zoom = 1.5 + u_cc4 * 3.0;
    float tunnelDepth = 2.0 + u_cc6 * 6.0;

    float angle = atan(p.y, p.x);
    float radius = length(p);

    float depth = zoom / (radius + 0.1);

    for (int i = 0; i < 16; i++) {
        if (float(i) >= u_note_count) break;
        float nrad = u_note_pitch[i] * 0.6 + 0.1;
        float pull = u_note_velocity[i] * exp(-u_note_age[i] * 2.5) * u_cc6;
        depth += pull * 0.05 / (abs(radius - nrad) + 0.05);
    }

    float a = angle + depth * 0.1 * twist;
    float spiral = sin(a * 8.0 + u_time * speed) * 0.5 + 0.5;
    float rings = sin(depth * 3.0 - u_time * speed * 2.0) * 0.5 + 0.5;
    float checker = mod(floor(a * tunnelDepth * 0.8) + floor(depth * 0.5), 2.0);

    float triggerRays = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_trigger_count) break;
        float tdecay = exp(-u_trigger_time[i] * 1.5);
        float tang = u_trigger_pitch[i] * 6.28318;
        float rayDist = abs(sin(angle - tang) * radius);
        triggerRays += u_trigger_velocity[i] * tdecay * exp(-rayDist * 3.0);
    }

    float bpmPulse = 1.0;
    if (u_bpm > 0.0) {
        float bp = mod(u_time, 60.0 / u_bpm) / (60.0 / u_bpm);
        bpmPulse = 1.0 + sin(bp * 6.28318) * 0.3;
    }

    float fog = 1.0 - exp(-radius * 4.0);

    vec3 c1 = hsv2rgb(vec3(hue, u_cc2, 0.7));
    vec3 c2 = hsv2rgb(vec3(fract(hue + 0.15), 0.8, 0.5));
    vec3 c3 = hsv2rgb(vec3(fract(hue + 0.5), 0.5, 0.3));
    vec3 c4 = hsv2rgb(vec3(fract(hue + 0.8), 0.4, u_cc8 * 0.4));

    vec3 color = mix(c4, c3, spiral);
    color = mix(color, c2, rings * u_cc7);
    color = mix(color, c1, checker * 0.3);
    color += triggerRays * vec3(1.0, 0.7, 0.3) * u_cc6;
    color *= fog * bpmPulse;

    float drumPulse = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_drum_count) break;
        float ddecay = exp(-u_drum_age[i] * 6.0);
        drumPulse += u_drum_velocity[i] * ddecay;
    }
    float dr = 1.0 + drumPulse * 0.5;
    color = mix(color, vec3(1.0, 0.9, 0.5), drumPulse * 0.3);

    fragColor = vec4(color * dr, 1.0);
}
