const canvas = document.getElementById('canvas');
const gl = canvas.getContext('webgl2') || canvas.getContext('webgl');
if (!gl) { document.getElementById('status').innerHTML = '<span class="error">WebGL not supported</span>'; }

const editor = document.getElementById('editor');
const statusEl = document.getElementById('status');
const timerEl = document.getElementById('timer');
const fpsEl = document.getElementById('fps');

let program = null;
let uniforms = {};
let startTime = Date.now();
let frameCount = 0, fpsTime = Date.now();

const ccValues = {};
for (let i = 1; i <= 8; i++) {
  ccValues[i] = parseFloat(document.getElementById('cc' + i).value);
}

const simulatedNotes = [];
const simulatedTriggers = [];

function updateCC() {
  for (let i = 1; i <= 8; i++) {
    ccValues[i] = parseFloat(document.getElementById('cc' + i).value);
    document.getElementById('vcc' + i).textContent = ccValues[i].toFixed(2);
  }
}

document.addEventListener('keydown', (e) => {
  const noteMap = { 'a':60, 'w':61, 's':62, 'e':63, 'd':64, 'f':65, 't':66, 'g':67, 'y':68, 'h':69, 'u':70, 'j':71, 'k':72 };
  if (noteMap[e.key] && e.repeat) return;
  const n = noteMap[e.key];
  if (n !== undefined) {
    const note = { pitch: n/127, velocity: 0.8, age: 0 };
    simulatedNotes.push(note);
    simulatedTriggers.unshift({ pitch: n/127, velocity: 0.8, time: 0 });
    if (simulatedTriggers.length > 8) simulatedTriggers.length = 8;
  }
});

document.addEventListener('keyup', (e) => {
  const noteMap = { 'a':60, 'w':61, 's':62, 'e':63, 'd':64, 'f':65, 't':66, 'g':67, 'y':68, 'h':69, 'u':70, 'j':71, 'k':72 };
  const n = noteMap[e.key];
  if (n !== undefined) {
    const idx = simulatedNotes.findIndex(x => x.pitch === n/127);
    if (idx >= 0) simulatedNotes.splice(idx, 1);
  }
});

function preprocessFlutter(src) {
  src = src.replace(/#include\s*<\s*flutter\/runtime_effect\.glsl\s*>\s*/g, '');
  src = src.replace(/FlutterFragCoord\(\)/g, 'gl_FragCoord');
  return src;
}

function compileShader() {
  let source = editor.value;
  source = preprocessFlutter(source);

  const isGLES = source.includes('#version 300 es');
  const versionLine = isGLES ? '#version 300 es\n' : '#version 100\nprecision highp float;\n';
  if (!source.includes('#version')) {
    source = versionLine + source;
  }

  const vertSrc = isGLES
    ? '#version 300 es\nin vec2 a_position;\nvoid main() { gl_Position = vec4(a_position, 0.0, 1.0); }'
    : 'attribute vec2 a_position;\nvoid main() { gl_Position = vec4(a_position, 0.0, 1.0); }';

  const vs = gl.createShader(gl.VERTEX_SHADER);
  gl.shaderSource(vs, vertSrc);
  gl.compileShader(vs);
  if (!gl.getShaderParameter(vs, gl.COMPILE_STATUS)) {
    statusEl.innerHTML = '<span class="error">Vertex: ' + gl.getShaderInfoLog(vs) + '</span>';
    return;
  }

  const fs = gl.createShader(gl.FRAGMENT_SHADER);
  gl.shaderSource(fs, source);
  gl.compileShader(fs);
  if (!gl.getShaderParameter(fs, gl.COMPILE_STATUS)) {
    statusEl.innerHTML = '<span class="error">Fragment: ' + gl.getShaderInfoLog(fs) + '</span>';
    gl.deleteShader(vs);
    return;
  }

  if (program) gl.deleteProgram(program);
  program = gl.createProgram();
  gl.attachShader(program, vs);
  gl.attachShader(program, fs);
  gl.linkProgram(program);
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
    statusEl.innerHTML = '<span class="error">Link: ' + gl.getProgramInfoLog(program) + '</span>';
    gl.deleteShader(vs); gl.deleteShader(fs);
    return;
  }

  uniforms = {};
  const numUniforms = gl.getProgramParameter(program, gl.ACTIVE_UNIFORMS);
  for (let i = 0; i < numUniforms; i++) {
    const info = gl.getActiveUniform(program, i);
    uniforms[info.name.split('[')[0]] = gl.getUniformLocation(program, info.name);
  }

  const posLoc = gl.getAttribLocation(program, 'a_position');
  const buf = gl.createBuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER, buf);
  gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([-1,-1, 1,-1, -1,1, 1,1]), gl.STATIC_DRAW);
  gl.vertexAttribPointer(posLoc, 2, gl.FLOAT, false, 0, 0);
  gl.enableVertexAttribArray(posLoc);

  statusEl.innerHTML = '<span class="ok">Compiled OK</span>';
}

function render() {
  requestAnimationFrame(render);
  if (!program) return;

  const elapsed = (Date.now() - startTime) / 1000;
  const dt = 1/60;
  for (const n of simulatedNotes) n.age += dt;
  for (const t of simulatedTriggers) t.time += dt;

  gl.viewport(0, 0, canvas.width, canvas.height);
  gl.useProgram(program);

  if (uniforms['u_time']) gl.uniform1f(uniforms['u_time'], elapsed);
  if (uniforms['u_resolution']) gl.uniform2f(uniforms['u_resolution'], canvas.width, canvas.height);
  if (uniforms['u_bpm']) gl.uniform1f(uniforms['u_bpm'], 120.0);

  for (let i = 1; i <= 8; i++) {
    if (uniforms['u_cc' + i]) gl.uniform1f(uniforms['u_cc' + i], ccValues[i]);
  }

  if (uniforms['u_note_count']) gl.uniform1i(uniforms['u_note_count'], simulatedNotes.length);
  for (let i = 0; i < 16; i++) {
    const n = simulatedNotes[i];
    if (uniforms['u_note_pitch']) gl.uniform1f(uniforms['u_note_pitch'], n ? n.pitch : 0);
    if (uniforms['u_note_velocity']) gl.uniform1f(uniforms['u_note_velocity'], n ? n.velocity : 0);
    if (uniforms['u_note_age']) gl.uniform1f(uniforms['u_note_age'], n ? n.age : 0);
  }

  if (uniforms['u_trigger_count']) gl.uniform1i(uniforms['u_trigger_count'], simulatedTriggers.length);
  for (let i = 0; i < 8; i++) {
    const t = simulatedTriggers[i];
    if (uniforms['u_trigger_pitch']) gl.uniform1f(uniforms['u_trigger_pitch'], t ? t.pitch : 0);
    if (uniforms['u_trigger_velocity']) gl.uniform1f(uniforms['u_trigger_velocity'], t ? t.velocity : 0);
    if (uniforms['u_trigger_time']) gl.uniform1f(uniforms['u_trigger_time'], t ? t.time : 0);
  }

  gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);

  frameCount++;
  const now = Date.now();
  if (now - fpsTime > 1000) {
    fpsEl.textContent = Math.round(frameCount / ((now - fpsTime) / 1000)) + ' fps';
    frameCount = 0;
    fpsTime = now;
  }

  const mins = Math.floor(elapsed / 60);
  const secs = Math.floor(elapsed % 60);
  timerEl.textContent = mins + ':' + String(secs).padStart(2, '0');
}

function loadTemplate() {
  fetch('template.frag')
    .then(r => r.text())
    .then(text => { editor.value = text; compileShader(); })
    .catch(() => {
      editor.value = templateSource;
      compileShader();
    });
}

function exportShader() {
  const blob = new Blob([editor.value], { type: 'text/plain' });
  const a = document.createElement('a');
  a.href = URL.createObjectURL(blob);
  a.download = 'shader.frag';
  a.click();
}

function resize() {
  canvas.width = canvas.clientWidth * window.devicePixelRatio;
  canvas.height = canvas.clientHeight * window.devicePixelRatio;
}
window.addEventListener('resize', resize);
resize();

const templateSource = `#include <flutter/runtime_effect.glsl>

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

    fragColor = vec4(color, 1.0);
}`;

editor.value = templateSource;
compileShader();
render();
