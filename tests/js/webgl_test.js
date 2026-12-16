const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

function makeEventTarget(extra) {
  const target = {
    listeners: [],
    addEventListener(type, fn) { this.listeners.push({ type, fn }); },
    removeEventListener(type, fn) {
      this.listeners = this.listeners.filter(l => !(l.type === type && l.fn === fn));
    },
    dispatch(type, evt) {
      for (const l of this.listeners.filter(l => l.type === type)) {
        l.fn(Object.assign({ type }, evt));
      }
    },
    countListeners(type) {
      return this.listeners.filter(l => !type || l.type === type).length;
    }
  };
  return Object.assign(target, extra || {});
}

function makeWebGLContext(canvas) {
  const gl = {
    canvas,
    activeTextureUnit: null,
    uniforms: {},
    texUploads: [],
    drawCalls: [],
    viewports: [],
    deletedTextures: 0,
    deletedPrograms: 0,
    deletedBuffers: 0,
    deletedShaders: 0
  };
  const constants = [
    'VERTEX_SHADER', 'FRAGMENT_SHADER', 'COMPILE_STATUS', 'LINK_STATUS',
    'ARRAY_BUFFER', 'STATIC_DRAW', 'FLOAT', 'TRIANGLE_STRIP', 'TEXTURE_2D',
    'TEXTURE_WRAP_S', 'TEXTURE_WRAP_T', 'CLAMP_TO_EDGE', 'TEXTURE_MIN_FILTER',
    'TEXTURE_MAG_FILTER', 'NEAREST', 'TEXTURE0', 'TEXTURE1', 'UNPACK_ALIGNMENT',
    'LUMINANCE', 'RGB', 'RGBA', 'UNSIGNED_BYTE'
  ];
  constants.forEach((name, i) => { gl[name] = 0x1000 + i; });

  gl.createShader = type => ({ type, source: '', compiled: false });
  gl.shaderSource = (shader, source) => { shader.source = source; };
  gl.compileShader = shader => { shader.compiled = true; };
  gl.getShaderParameter = (shader, pname) =>
    pname === gl.COMPILE_STATUS ? shader.compiled : 0;
  gl.getShaderInfoLog = () => '';
  gl.createProgram = () => ({ shaders: [], linked: false });
  gl.attachShader = (p, s) => { p.shaders.push(s); };
  gl.linkProgram = p => { p.linked = true; };
  gl.getProgramParameter = (p, pname) =>
    pname === gl.LINK_STATUS ? p.linked : 0;
  gl.getProgramInfoLog = () => '';
  gl.deleteShader = () => { gl.deletedShaders++; };
  gl.deleteProgram = () => { gl.deletedPrograms++; };
  gl.useProgram = p => { gl.program = p; };
  gl.getUniformLocation = (p, name) => name;
  gl.uniform1i = (loc, value) => { gl.uniforms[loc] = value; };
  gl.createBuffer = () => ({});
  gl.bindBuffer = () => {};
  gl.bufferData = (target, data, usage) => {
    gl.bufferDataArgs = { target, data, usage };
  };
  gl.getAttribLocation = (p, name) => 0;
  gl.enableVertexAttribArray = () => {};
  gl.vertexAttribPointer = () => {};
  gl.createTexture = () => ({});
  gl.activeTexture = unit => { gl.activeTextureUnit = unit; };
  gl.bindTexture = (target, tex) => { gl.boundTexture = tex; };
  gl.texParameteri = () => {};
  gl.pixelStorei = (pname, value) => {
    if (pname === gl.UNPACK_ALIGNMENT) gl.unpackAlignment = value;
  };
  gl.texImage2D = (...args) => {
    gl.texUploads.push({
      args,
      activeTexture: gl.activeTextureUnit
    });
  };
  gl.viewport = (...args) => { gl.viewports.push(args); };
  gl.drawArrays = (...args) => { gl.drawCalls.push(args); };
  gl.deleteTexture = () => { gl.deletedTextures++; };
  gl.deleteBuffer = () => { gl.deletedBuffers++; };
  return gl;
}

function makeCanvas() {
  const canvas = {
    width: 0,
    height: 0,
    parentNode: null,
    listeners: [],
    contexts: [],
    addEventListener(type, fn) { this.listeners.push({ type, fn }); },
    removeEventListener(type, fn) {
      this.listeners = this.listeners.filter(l => !(l.type === type && l.fn === fn));
    },
    dispatch(type, evt) {
      for (const l of this.listeners.filter(l => l.type === type)) {
        l.fn(Object.assign({ type }, evt));
      }
    },
    countListeners(type) {
      return this.listeners.filter(l => !type || l.type === type).length;
    }
  };
  canvas.getContext = type => {
    if (type !== 'webgl' && type !== 'experimental-webgl') return null;
    if (!canvas.gl) {
      canvas.gl = makeWebGLContext(canvas);
      canvas.contexts.push(canvas.gl);
    }
    return canvas.gl;
  };
  return canvas;
}

const container = makeEventTarget({
  children: [],
  appendChild(child) { child.parentNode = this; this.children.push(child); },
  removeChild(child) {
    this.children = this.children.filter(c => c !== child);
    child.parentNode = null;
  }
});
const document = {
  body: makeEventTarget(),
  createElement(tag) {
    assert.strictEqual(tag, 'canvas');
    return makeCanvas();
  },
  querySelector(sel) {
    assert.strictEqual(sel, '#app');
    return container;
  }
};
const windowTarget = makeEventTarget({ innerWidth: 800, innerHeight: 600 });

const source = fs.readFileSync(
  path.resolve(__dirname, '../../src/js/webgl/zero.js'), 'utf8') +
  `\n;globalThis.__zero = { zero_open, zero_update, zero_events, zero_close,
     RESIZE, KEY_DOWN, KEY_UP, MOUSE_DOWN, MOUSE_UP, MOUSE_MOVE,
     MOUSE_ENTER, MOUSE_LEAVE, SHIFT, CONTROL, ALT, SUPER,
     MOUSE_LEFT, MOUSE_RIGHT, MOUSE_MIDDLE };`;
const sandbox = { console, document, window: windowTarget, Uint8Array, Float32Array, Math };
vm.createContext(sandbox);
vm.runInContext(source, sandbox);
const Z = sandbox.__zero;

let checks = 0;
function check(cond, msg) {
  checks++;
  assert.ok(cond, msg);
}

// ---- RGB rendering ----
let fb = Z.zero_open('#app', 3, 2, 3, 2);
check(container.children.length === 1, 'canvas appended');
let canvas = container.children[0];
check(canvas.width === 6 && canvas.height === 4, 'canvas scaled');
let gl = canvas.contexts[0];
check(gl.uniforms.u_tex === 0, 'u_tex sampler unit');
check(gl.unpackAlignment === 1, 'unpack alignment set');
check(gl.bufferDataArgs.data.length === 8, 'quad vertex data');
check(fb.width === 3 && fb.height === 2 && fb.data.length === 18, 'RGB buffer size');
for (let i = 0; i < 18; i++) fb.data[i] = i;
check(Z.zero_update(fb) === 1, 'RGB update returns 1');
check(gl.drawCalls.length === 1, 'draw called');
check(gl.drawCalls[0][0] === gl.TRIANGLE_STRIP && gl.drawCalls[0][2] === 4,
      'fullscreen triangle strip');
check(gl.viewports[0].join(',') === '0,0,6,4', 'viewport matches scaled canvas');
let upload = gl.texUploads[gl.texUploads.length - 1];
check(upload.activeTexture === gl.TEXTURE0, 'framebuffer on texture unit 0');
check(upload.args[2] === gl.RGB && upload.args[6] === gl.RGB, 'RGB upload format');
check(upload.args[3] === 3 && upload.args[4] === 2, 'RGB upload dims');
check(upload.args[8] === fb.data, 'RGB upload uses framebuffer data');

// ---- Indexed rendering + palette reuse ----
Z.zero_close();
check(gl.deletedTextures >= 1 && gl.deletedPrograms === 1 && gl.deletedBuffers === 1,
      'WebGL resources deleted');
check(container.children.length === 0, 'canvas removed');

let ifb = Z.zero_open('#app', 3, 2, 1, 1);
canvas = container.children[0];
gl = canvas.contexts[0];
check(ifb.data.length === 6, 'indexed buffer w*h');
const pal = new Array(256 * 3).fill(0);
pal[0] = 255; pal[1] = 0; pal[2] = 0;
pal[3] = 0; pal[4] = 255; pal[5] = 0;
for (let i = 0; i < 6; i++) ifb.data[i] = i % 2;
check(Z.zero_update(ifb, pal) === 1, 'indexed update returns 1');
const paletteUploads = gl.texUploads.filter(u => u.activeTexture === gl.TEXTURE1);
check(paletteUploads.length === 1, 'palette texture uploaded');
check(paletteUploads[0].args[3] === 256 && paletteUploads[0].args[4] === 1,
      'palette texture 256x1');
const palData = paletteUploads[0].args[8];
check(palData.length === 1024 && palData[0] === 255 && palData[4] === 0 &&
      palData[5] === 255 && palData[7] === 255, 'palette converted to RGBA');
upload = gl.texUploads[gl.texUploads.length - 1];
check(upload.activeTexture === gl.TEXTURE0, 'indexed framebuffer on unit 0');
check(upload.args[2] === gl.LUMINANCE && upload.args[6] === gl.LUMINANCE,
      'indexed luminance upload');
check(upload.args[8] === ifb.data, 'indexed framebuffer data');
check(Z.zero_update(ifb) === 1, 'indexed update with reused palette');
check(gl.texUploads.filter(u => u.activeTexture === gl.TEXTURE1).length === 1,
      'palette not re-uploaded when omitted');
Z.zero_close();

// Indexed without palette guard.
ifb = Z.zero_open('#app', 3, 2, 1, 1);
canvas = container.children[0];
gl = canvas.contexts[0];
check(Z.zero_update(ifb) === 0, 'indexed without palette returns 0');
check(gl.drawCalls.length === 0, 'no draw without palette');
Z.zero_close();

// ---- RGBA rendering ----
let rfb = Z.zero_open('#app', 2, 2, 4, 1);
canvas = container.children[0];
gl = canvas.contexts[0];
check(rfb.data.length === 16, 'RGBA buffer size');
for (let i = 0; i < 16; i++) rfb.data[i] = i;
check(Z.zero_update(rfb) === 1, 'RGBA update');
upload = gl.texUploads[gl.texUploads.length - 1];
check(upload.args[2] === gl.RGBA && upload.args[6] === gl.RGBA, 'RGBA upload format');
check(upload.args[8] === rfb.data, 'RGBA upload data');

// ---- Events ----
const events = [];
const handler = (t, p1, p2) => events.push([t, p1, p2]);
Z.zero_events(handler);
canvas.dispatch('mousedown', { button: 0, shiftKey: true, ctrlKey: true });
check(events.pop().join(',') === [Z.MOUSE_DOWN, Z.MOUSE_LEFT, Z.SHIFT | Z.CONTROL].join(','),
      'mouse down');
canvas.dispatch('mouseup', { button: 2, altKey: true });
check(events.pop().join(',') === [Z.MOUSE_UP, Z.MOUSE_RIGHT, Z.ALT].join(','),
      'mouse up right + alt');
canvas.dispatch('mousemove', { offsetX: 10, offsetY: 4 });
check(events.pop().join(',') === [Z.MOUSE_MOVE, 10, 4].join(','), 'mouse move scale 1');
canvas.dispatch('mouseenter', {});
check(events.pop().join(',') === [Z.MOUSE_ENTER, 0, 0].join(','), 'mouse enter');
canvas.dispatch('mouseleave', {});
check(events.pop().join(',') === [Z.MOUSE_LEAVE, 0, 0].join(','), 'mouse leave');
document.body.dispatch('keydown', { keyCode: 65, ctrlKey: true, shiftKey: true });
check(events.pop().join(',') === [Z.KEY_DOWN, 65, Z.CONTROL | Z.SHIFT].join(','),
      'key down modifiers');
document.body.dispatch('keyup', { keyCode: 66, metaKey: true, altKey: true });
check(events.pop().join(',') === [Z.KEY_UP, 66, Z.SUPER | Z.ALT].join(','),
      'key up modifiers');
windowTarget.innerWidth = 1024;
windowTarget.innerHeight = 768;
windowTarget.dispatch('resize', {});
check(events.pop().join(',') === [Z.RESIZE, 1024, 768].join(','), 'resize');
Z.zero_events(null);
check(canvas.countListeners() === 0 && document.body.countListeners() === 0 &&
      windowTarget.countListeners() === 0, 'listeners removed');
Z.zero_close();
check(container.children.length === 0, 'closed removes canvas');
Z.zero_close();

console.log(`js/webgl: ${checks} checks, 0 failed`);
