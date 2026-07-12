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
    vec2 c = (uv - 0.5) * (3.0 - u_cc4 * 5.0);
    c.x *= u_resolution.x / u_resolution.y;

    float hue = u_cc1;
    float hueShift = u_cc2 * 0.5;
    float iterPower = 2.0 + u_cc7 * 6.0;
    int maxIter = int(8.0 + u_cc6 * 32.0);
    float speed = u_cc5 * 3.0;

    float za = c.x;
    float zb = c.y;

    float za0 = za + sin(u_time * 0.3 * speed) * 0.3 * u_cc3;
    float zb0 = zb + cos(u_time * 0.4 * speed) * 0.3 * u_cc3;

    for (int n = 0; n < 16; n++) {
        if (float(n) >= u_note_count) break;
        float nang = u_note_pitch[n] * 6.28318;
        float npull = u_note_velocity[n] * exp(-u_note_age[n] * 3.0) * 0.02;
        za0 += cos(nang) * npull * u_cc6;
        zb0 += sin(nang) * npull * u_cc6;
    }

    float iter = 0.0;
    for (int i = 0; i < 64; i++) {
        if (i >= maxIter) break;
        float xtemp = za * za - zb * zb + za0;
        zb = iterPower * za * zb + zb0;
        za = xtemp;
        if (za * za + zb * zb > 4.0) break;
        iter += 1.0;
    }

    float smoothIter = iter / float(maxIter);
    float m = smoothIter + 1.0 - log2(log(za * za + zb * zb) * 0.5);

    float beat = 1.0;
    if (u_bpm > 0.0) {
        float bp = mod(u_time, 60.0 / u_bpm) / (60.0 / u_bpm);
        beat = 1.0 + sin(bp * 6.28318) * 0.1;
    }

    float colShift = m * 3.0 + hue + hueShift;
    vec3 fg = hsv2rgb(vec3(fract(colShift), 0.7, 0.8));
    vec3 bg = hsv2rgb(vec3(hue, 0.3, u_cc8 * 0.15));
    vec3 color = mix(bg, fg, m * beat);

    float triggerGlow = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_trigger_count) break;
        float tdecay = exp(-u_trigger_time[i] * 2.0);
        triggerGlow += u_trigger_velocity[i] * tdecay;
    }
    color += triggerGlow * 0.15 * hsv2rgb(vec3(fract(hue + 0.7), 0.5, 0.5));

    float drumFlash = 0.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_drum_count) break;
        float ddecay = exp(-u_drum_age[i] * 5.0);
        drumFlash += u_drum_velocity[i] * ddecay;
    }
    color += drumFlash * vec3(1.0, 0.8, 0.4) * 0.4;

    fragColor = vec4(color, 1.0);
}
