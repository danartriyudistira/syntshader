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

float hash21(vec2 n) {
    return fract(sin(dot(n, vec2(129.9898, 4.1414))) * 2398.5453);
}

vec2 getCellIJ(vec2 uv, float gd) {
    return floor(uv * gd) / gd;
}

float letter(vec2 coord, float size) {
    vec2 gp = floor(coord / size * 7.0);
    vec2 rp = floor(fract(coord / size) * 7.0);
    vec2 odd = fract(rp * 0.5) * 2.0;
    float rnd = hash21(gp);
    float c = max(odd.x, odd.y) * step(0.5, rnd);
    c += min(odd.x, odd.y);
    c *= rp.x * (6.0 - rp.x);
    c *= rp.y * (6.0 - rp.y);
    return clamp(c, 0.0, 1.0);
}

void main() {
    vec2 uv = FlutterFragCoord().xy / u_resolution;
    uv.x *= u_resolution.x / u_resolution.y;
    vec2 p = uv;

    float noteFade = 0.0;
    for (int i = 0; i < 16; i++) {
        if (float(i) >= u_note_count) break;
        float str = u_note_velocity[i] * exp(-u_note_age[i] * 3.0);
        noteFade = max(noteFade, str);
    }
    float fade_amp = 0.05 + noteFade * 0.85;

    float scrollSpeed = 0.2;
    float dims = 8.0;
    for (int i = 0; i < 8; i++) {
        if (float(i) >= u_drum_count) break;
        float age = u_drum_age[i];
        float vel = u_drum_velocity[i];
        float decay = exp(-age * 4.0);
        if (u_drum_pitch[i] < 0.29) {
            scrollSpeed += vel * 0.5 * decay;
        } else {
            dims = mix(dims, 4.0, vel * decay);
        }
    }

    p.y -= u_time * scrollSpeed;

    float cellRand;
    vec2 ij;
    float cd = dims;
    for (int i = 0; i <= 2; i++) {
        ij = getCellIJ(p, cd);
        cellRand = hash21(ij);
        float sub = hash21(ij + 454.4543);
        if (sub > 0.3) break;
        cd *= 2.0;
    }

    float b = letter(p, 1.0 / cd);

    float scrollPos = u_time * scrollSpeed + 0.15;
    float showPos = -ij.y + cellRand;
    float fade = smoothstep(showPos, showPos + fade_amp, scrollPos);
    b *= fade;

    b = clamp(b, 0.0, 1.0);
    fragColor = vec4(vec3(b), 1.0);
}
