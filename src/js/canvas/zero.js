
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

function zero_open(el, w, h, d, s) {
  if (_z.ctx) zero_close();
  s = s > 0 ? s : 1;

  var canvas = document.createElement('canvas');
  var dirtyCanvas = document.createElement('canvas');
  document.querySelector(el).appendChild(canvas);

  canvas.width = w * s;
  canvas.height = h * s;
  _z.ctx = canvas.getContext('2d');
  _z.ctx.imageSmoothingEnabled = false;

  dirtyCanvas.width = w;
  dirtyCanvas.height = h;
  _z.dirtyCtx = dirtyCanvas.getContext('2d');
  _z.dirtyCtx.imageSmoothingEnabled = false;

  _z.width = w;
  _z.height = h;
  _z.depth = d;
  _z.scale = s;
  _z.palette = null;
  _z.handler = null;
  _z.listening = false;

  _z.dirtyImdata = _z.dirtyCtx.createImageData(w, h);

  if (d == 1) {
    _z.dirtyImdataIndexed = { data: new Uint8ClampedArray(w * h) };
    return _z.dirtyImdataIndexed;
  }

  return _z.dirtyImdata;
}

function zero_update(fb, pal) {
  const canvas = _z.ctx.canvas;
  var idx;
  if (_z.depth == 1) {
    if (pal) _z.palette = pal;
    if (!_z.palette) return;
    var data = _z.dirtyImdata.data;
    for (var i = 0, j = 0; i < data.length; i += 4, j++) {
      idx = fb.data[j];
      data[i + 0] = _z.palette[idx * 3 + 0];
      data[i + 1] = _z.palette[idx * 3 + 1];
      data[i + 2] = _z.palette[idx * 3 + 2];
      data[i + 3] = 255;
    };
    _z.dirtyCtx.putImageData(_z.dirtyImdata, 0, 0);
  } else {
    _z.dirtyCtx.putImageData(fb, 0, 0);
  }
  _z.ctx.drawImage(_z.dirtyCtx.canvas, 0, 0, canvas.width, canvas.height);
}

function __remove_listeners() {
  if (!_z.listening) return;
  var canvas = _z.ctx.canvas;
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
  if (_z.ctx && _z.ctx.canvas && _z.ctx.canvas.parentNode) {
    _z.ctx.canvas.parentNode.removeChild(_z.ctx.canvas);
  }
  _z = {};
}

function zero_events(handler) {
  __remove_listeners();
  _z.handler = handler;
  if (!handler) return;

  _z.listening = true;
  _z.ctx.canvas.addEventListener('mousedown', __mouse_handler);
  _z.ctx.canvas.addEventListener('mouseup', __mouse_handler);
  _z.ctx.canvas.addEventListener('mousemove', __mouse_handler);
  _z.ctx.canvas.addEventListener('mouseenter', __mouse_handler);
  _z.ctx.canvas.addEventListener('mouseleave', __mouse_handler);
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
  _z.handler(evt.type === 'keydown' ? KEY_DOWN : KEY_UP, evt.keyCode, __modifiers(evt));
}

function __resize_handler (evt) {
  if (!_z.handler) return;
  _z.handler(RESIZE, window.innerWidth, window.innerHeight);
}
