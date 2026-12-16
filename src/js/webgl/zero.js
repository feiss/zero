
var _z = {};

const RESIZE = 1;
const KEY_DOWN = 2;
const KEY_UP = 3;
const MOUSE_DOWN = 4;
const MOUSE_UP = 5;
const MOUSE_MOVE = 6;
const MOUSE_ENTER = 7;
const MOUSE_LEAVE = 8;

const SHIFT = 1;
const CONTROL = 2;
const ALT = 4;
const SUPER = 8;

const MOUSE_LEFT = 0;
const MOUSE_RIGHT = 1;
const MOUSE_MIDDLE = 2;

const ZERO_VERTEX_SHADER =
  'attribute vec2 a_pos;\n' +
  'varying vec2 v_uv;\n' +
  'void main() {\n' +
  '  gl_Position = vec4(a_pos, 0.0, 1.0);\n' +
  '  v_uv = vec2((a_pos.x + 1.0) * 0.5, (1.0 - a_pos.y) * 0.5);\n' +
  '}\n';

const ZERO_FRAGMENT_SHADER =
  'precision mediump float;\n' +
  'uniform sampler2D u_tex;\n' +
  'varying vec2 v_uv;\n' +
  'void main() {\n' +
  '  gl_FragColor = texture2D(u_tex, v_uv);\n' +
  '}\n';

const ZERO_INDEXED_FRAGMENT_SHADER =
  'precision mediump float;\n' +
  'uniform sampler2D u_tex;\n' +
  'uniform sampler2D u_pal;\n' +
  'varying vec2 v_uv;\n' +
  'void main() {\n' +
  '  float idx = floor(texture2D(u_tex, v_uv).r * 255.0 + 0.5);\n' +
  '  float u = (idx + 0.5) / 256.0;\n' +
  '  gl_FragColor = texture2D(u_pal, vec2(u, 0.5));\n' +
  '}\n';

function __compile_shader(gl, type, source) {
  var shader = gl.createShader(type);
  gl.shaderSource(shader, source);
  gl.compileShader(shader);
  if (!gl.getShaderParameter(shader, gl.COMPILE_STATUS)) {
    var log = gl.getShaderInfoLog(shader);
    gl.deleteShader(shader);
    throw new Error('zero webgl shader error: ' + log);
  }
  return shader;
}

function __create_program(gl, indexed) {
  var vs = __compile_shader(gl, gl.VERTEX_SHADER, ZERO_VERTEX_SHADER);
  var fs = __compile_shader(gl, gl.FRAGMENT_SHADER,
    indexed ? ZERO_INDEXED_FRAGMENT_SHADER : ZERO_FRAGMENT_SHADER);
  var program = gl.createProgram();
  gl.attachShader(program, vs);
  gl.attachShader(program, fs);
  gl.linkProgram(program);
  if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
    var log = gl.getProgramInfoLog(program);
    gl.deleteShader(vs);
    gl.deleteShader(fs);
    gl.deleteProgram(program);
    throw new Error('zero webgl link error: ' + log);
  }
  gl.deleteShader(vs);
  gl.deleteShader(fs);
  return program;
}

function __palette_to_rgba(pal) {
  var rgba = new Uint8Array(256 * 4);
  for (var i = 0; i < 256; i++) {
    rgba[i * 4 + 0] = pal[i * 3 + 0] || 0;
    rgba[i * 4 + 1] = pal[i * 3 + 1] || 0;
    rgba[i * 4 + 2] = pal[i * 3 + 2] || 0;
    rgba[i * 4 + 3] = 255;
  }
  return rgba;
}

function zero_open(el, w, h, d, s) {
  if (_z.ctx) zero_close();
  s = s > 0 ? s : 1;

  var canvas = document.createElement('canvas');
  document.querySelector(el).appendChild(canvas);
  canvas.width = w * s;
  canvas.height = h * s;

  var gl = canvas.getContext('webgl') || canvas.getContext('experimental-webgl');
  if (!gl) throw new Error('zero webgl: WebGL not supported');

  _z.gl = gl;
  _z.ctx = gl;
  _z.canvas = canvas;
  _z.width = w;
  _z.height = h;
  _z.depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
  _z.scale = s;
  _z.palette = null;
  _z.handler = null;
  _z.listening = false;

  gl.pixelStorei(gl.UNPACK_ALIGNMENT, 1);

  _z.program = __create_program(gl, _z.depth == 1);
  gl.useProgram(_z.program);
  gl.uniform1i(gl.getUniformLocation(_z.program, 'u_tex'), 0);
  if (_z.depth == 1) {
    gl.uniform1i(gl.getUniformLocation(_z.program, 'u_pal'), 1);
  }

  _z.vertexBuffer = gl.createBuffer();
  gl.bindBuffer(gl.ARRAY_BUFFER, _z.vertexBuffer);
  gl.bufferData(gl.ARRAY_BUFFER,
    new Float32Array([-1, -1, 1, -1, -1, 1, 1, 1]), gl.STATIC_DRAW);
  _z.position = gl.getAttribLocation(_z.program, 'a_pos');
  gl.enableVertexAttribArray(_z.position);
  gl.vertexAttribPointer(_z.position, 2, gl.FLOAT, false, 0, 0);

  _z.texture = gl.createTexture();
  gl.bindTexture(gl.TEXTURE_2D, _z.texture);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
  gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);

  if (_z.depth == 1) {
    _z.palTexture = gl.createTexture();
    gl.activeTexture(gl.TEXTURE1);
    gl.bindTexture(gl.TEXTURE_2D, _z.palTexture);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
    gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
  }

  var channels = _z.depth == 1 ? 1 : _z.depth;
  return {
    width: w,
    height: h,
    data: new Uint8Array(w * h * channels)
  };
}

function zero_update(fb, pal) {
  var gl = _z.gl;
  if (!gl) return 0;
  var data = fb && fb.data ? fb.data : fb;

  if (_z.depth == 1) {
    if (pal) {
      _z.palette = __palette_to_rgba(pal);
      gl.activeTexture(gl.TEXTURE1);
      gl.bindTexture(gl.TEXTURE_2D, _z.palTexture);
      gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, 256, 1, 0,
        gl.RGBA, gl.UNSIGNED_BYTE, _z.palette);
    }
    if (!_z.palette) return 0;
  }

  gl.activeTexture(gl.TEXTURE0);
  gl.bindTexture(gl.TEXTURE_2D, _z.texture);
  var format = _z.depth == 1 ? gl.LUMINANCE :
    (_z.depth == 3 ? gl.RGB : gl.RGBA);
  gl.texImage2D(gl.TEXTURE_2D, 0, format, _z.width, _z.height, 0,
    format, gl.UNSIGNED_BYTE, data);

  gl.viewport(0, 0, _z.canvas.width, _z.canvas.height);
  gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
  return 1;
}

function __remove_listeners() {
  if (!_z.listening) return;
  var canvas = _z.canvas;
  canvas.removeEventListener('mousedown', __mouse_handler);
  canvas.removeEventListener('mouseup', __mouse_handler);
  canvas.removeEventListener('mousemove', __mouse_handler);
  canvas.removeEventListener('mouseenter', __mouse_handler);
  canvas.removeEventListener('mouseleave', __mouse_handler);
  document.body.removeEventListener('keydown', __key_handler);
  document.body.removeEventListener('keyup', __key_handler);
  window.removeEventListener('resize', __resize_handler);
  _z.listening = false;
}

function zero_close() {
  __remove_listeners();
  if (_z.gl) {
    var gl = _z.gl;
    if (_z.texture) gl.deleteTexture(_z.texture);
    if (_z.palTexture) gl.deleteTexture(_z.palTexture);
    if (_z.vertexBuffer) gl.deleteBuffer(_z.vertexBuffer);
    if (_z.program) gl.deleteProgram(_z.program);
  }
  if (_z.canvas && _z.canvas.parentNode) {
    _z.canvas.parentNode.removeChild(_z.canvas);
  }
  _z = {};
}

function zero_events(handler) {
  __remove_listeners();
  _z.handler = handler;
  if (!handler) return;

  _z.listening = true;
  _z.canvas.addEventListener('mousedown', __mouse_handler);
  _z.canvas.addEventListener('mouseup', __mouse_handler);
  _z.canvas.addEventListener('mousemove', __mouse_handler);
  _z.canvas.addEventListener('mouseenter', __mouse_handler);
  _z.canvas.addEventListener('mouseleave', __mouse_handler);
  document.body.addEventListener('keydown', __key_handler);
  document.body.addEventListener('keyup', __key_handler);
  window.addEventListener('resize', __resize_handler);
}

function __modifiers(evt) {
  return (evt.metaKey ? SUPER : 0) |
    (evt.altKey ? ALT : 0) |
    (evt.ctrlKey ? CONTROL : 0) |
    (evt.shiftKey ? SHIFT : 0);
}

function __mouse_handler (evt) {
  if (!_z.handler) return;
  const MAP_BUTTON = [0, 2, 1];
  var type = {
    'mousedown': MOUSE_DOWN,
    'mouseup': MOUSE_UP,
    'mousemove': MOUSE_MOVE,
    'mouseenter': MOUSE_ENTER,
    'mouseleave': MOUSE_LEAVE
  }[evt.type];
  if (type === undefined) return;
  var param1, param2;
  if (type === MOUSE_MOVE) {
    var scale = _z.scale > 0 ? _z.scale : 1;
    param1 = Math.floor(evt.offsetX / scale);
    param2 = Math.floor(evt.offsetY / scale);
  } else if (type === MOUSE_DOWN || type === MOUSE_UP) {
    param1 = MAP_BUTTON[evt.button];
    param2 = __modifiers(evt);
  } else {
    param1 = 0;
    param2 = 0;
  }
  _z.handler(type, param1, param2);
}

function __key_handler (evt) {
  if (!_z.handler) return;
  _z.handler(evt.type === 'keydown' ? KEY_DOWN : KEY_UP,
    evt.keyCode, __modifiers(evt));
}

function __resize_handler (evt) {
  if (!_z.handler) return;
  _z.handler(RESIZE, window.innerWidth, window.innerHeight);
}
