const assert = require('assert');
const fs = require('fs');
const path = require('path');
const vm = require('vm');

function makeImageData(w, h) {
  return { width: w, height: h, data: new Uint8ClampedArray(w * h * 4) };
}

function makeEventTarget(extra) {
  const target = {
    listeners: [],
    addEventListener(type, fn) {
      this.listeners.push({ type, fn });
    },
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

function makeCanvas() {
  const canvas = {
    width: 0,
    height: 0,
    parentNode: null,
    listeners: [],
    contexts: [],
    addEventListener(type, fn) {
      this.listeners.push({ type, fn });
    },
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
  canvas.getContext = function() {
    const ctx = {
      canvas,
      imageSmoothingEnabled: true,
      lastImage: null,
      putCalls: 0,
      drawCalls: [],
      createImageData: makeImageData,
      putImageData(img) {
        this.lastImage = img;
        this.putCalls++;
      },
      drawImage(src, sx, sy, sw, sh) {
        this.drawCalls.push({ src, sx, sy, sw, sh });
      }
    };
    canvas.contexts.push(ctx);
    return ctx;
  };
  return canvas;
}

const container = makeEventTarget({
  children: [],
  appendChild(child) {
    child.parentNode = this;
    this.children.push(child);
  },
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
  querySelector(selector) {
    assert.strictEqual(selector, '#app');
    return container;
  }
};

const windowTarget = makeEventTarget({ innerWidth: 800, innerHeight: 600 });

const source = fs.readFileSync(
  path.resolve(__dirname, '../../src/js/canvas/zero.js'), 'utf8') +
  `\n;globalThis.__zero = { zero_open, zero_update, zero_events, zero_close,
     RESIZE, KEY_DOWN, KEY_UP, MOUSE_DOWN, MOUSE_UP, MOUSE_MOVE,
     MOUSE_ENTER, MOUSE_LEAVE, SHIFT, CONTROL, ALT, SUPER,
     MOUSE_LEFT, MOUSE_RIGHT, MOUSE_MIDDLE };`;

const sandbox = {
  console,
  document,
  window: windowTarget,
  Uint8ClampedArray,
  Math
};
vm.createContext(sandbox);
vm.runInContext(source, sandbox);
const Z = sandbox.__zero;

let checks = 0;
function check(cond, msg) {
  checks++;
  assert.ok(cond, msg);
}

// ---- RGB rendering + scaling ----
let fb = Z.zero_open('#app', 2, 2, 3, 2);
check(container.children.length === 1, 'canvas appended');
let canvas = container.children[0];
check(canvas.width === 4 && canvas.height === 4, 'canvas scaled dimensions');
check(fb.width === 2 && fb.height === 2, 'image data dimensions');
check(fb.data.length === 16, 'RGBA image data length');
for (let i = 0; i < 16; i += 4) {
  fb.data[i + 0] = i * 4;
  fb.data[i + 1] = i * 4 + 1;
  fb.data[i + 2] = i * 4 + 2;
  fb.data[i + 3] = 255;
}
let mainCtx = canvas.contexts[0];
check(mainCtx.imageSmoothingEnabled === false, 'main canvas smoothing disabled');
Z.zero_update(fb);
check(mainCtx.putCalls === 0, 'main context does not receive putImageData');
check(mainCtx.drawCalls.length === 1, 'drawImage called once');
let draw = mainCtx.drawCalls[0];
let dirtyCanvas = draw.src;
let dirtyCtx = dirtyCanvas.contexts[0];
check(dirtyCanvas.width === 2 && dirtyCanvas.height === 2, 'dirty canvas dimensions');
check(dirtyCtx.imageSmoothingEnabled === false, 'dirty canvas smoothing disabled');
check(dirtyCtx.putCalls === 1 && dirtyCtx.lastImage === fb, 'framebuffer uploaded');
check(draw.sx === 0 && draw.sy === 0 && draw.sw === 4 && draw.sh === 4, 'image drawn scaled');

// ---- Indexed rendering, odd dimensions, palette reuse ----
Z.zero_close();
check(container.children.length === 0, 'canvas removed on close');

let ifb = Z.zero_open('#app', 3, 2, 1, 2);
check(ifb.data.length === 6, 'indexed buffer sized w*h for odd width');
const pal = new Array(256 * 3).fill(0);
const colors = [[255, 0, 0], [0, 255, 0], [0, 0, 255], [10, 20, 30]];
for (let i = 0; i < colors.length; i++) {
  pal[i * 3 + 0] = colors[i][0];
  pal[i * 3 + 1] = colors[i][1];
  pal[i * 3 + 2] = colors[i][2];
}
const indices = [0, 1, 2, 3, 0, 1];
for (let i = 0; i < indices.length; i++) ifb.data[i] = indices[i];
canvas = container.children[0];
mainCtx = canvas.contexts[0];
Z.zero_update(ifb, pal);
check(mainCtx.drawCalls.length === 1, 'indexed drawImage called');
dirtyCanvas = mainCtx.drawCalls[0].src;
dirtyCtx = dirtyCanvas.contexts[0];
check(dirtyCtx.lastImage.width === 3 && dirtyCtx.lastImage.height === 2, 'indexed ImageData 3x2');
let pixels = dirtyCtx.lastImage.data;
for (let i = 0; i < indices.length; i++) {
  const c = colors[indices[i]];
  check(pixels[i * 4 + 0] === c[0] && pixels[i * 4 + 1] === c[1] &&
        pixels[i * 4 + 2] === c[2] && pixels[i * 4 + 3] === 255,
        'indexed pixel ' + i + ' converted through palette');
}
for (let i = 0; i < ifb.data.length; i++) ifb.data[i] = 0;
Z.zero_update(ifb);
pixels = dirtyCtx.lastImage.data;
for (let i = 0; i < indices.length; i++) {
  check(pixels[i * 4 + 0] === 255 && pixels[i * 4 + 1] === 0 && pixels[i * 4 + 2] === 0,
        'palette reused when omitted');
}

// ---- Events ----
const events = [];
const handler = (type, p1, p2) => events.push([type, p1, p2]);
Z.zero_events(handler);
check(canvas.countListeners('mousedown') === 1, 'mousedown listener registered');
check(canvas.countListeners('mouseup') === 1, 'mouseup listener registered');
check(canvas.countListeners('mousemove') === 1, 'mousemove listener registered');
check(canvas.countListeners('mouseenter') === 1, 'mouseenter listener registered');
check(canvas.countListeners('mouseleave') === 1, 'mouseleave listener registered');
check(document.body.countListeners('keydown') === 1, 'keydown listener registered');
check(document.body.countListeners('keyup') === 1, 'keyup listener registered');
check(windowTarget.countListeners('resize') === 1, 'resize listener registered');

canvas.dispatch('mousedown', { button: 0, shiftKey: true, ctrlKey: true });
check(events.pop().every((v, i) => v === [Z.MOUSE_DOWN, Z.MOUSE_LEFT, Z.SHIFT | Z.CONTROL][i]),
      'mousedown button + modifiers');
canvas.dispatch('mouseup', { button: 2, altKey: true });
check(events.pop().every((v, i) => v === [Z.MOUSE_UP, Z.MOUSE_RIGHT, Z.ALT][i]),
      'mouseup right button + alt modifier');
canvas.dispatch('mousedown', { button: 1 });
check(events.pop().every((v, i) => v === [Z.MOUSE_DOWN, Z.MOUSE_MIDDLE, 0][i]),
      'middle mouse button mapping');
canvas.dispatch('mousemove', { offsetX: 10, offsetY: 4 });
check(events.pop().every((v, i) => v === [Z.MOUSE_MOVE, 5, 2][i]),
      'mouse move coordinates divided by scale');
canvas.dispatch('mouseenter', {});
check(events.pop().every((v, i) => v === [Z.MOUSE_ENTER, 0, 0][i]), 'mouse enter event');
canvas.dispatch('mouseleave', {});
check(events.pop().every((v, i) => v === [Z.MOUSE_LEAVE, 0, 0][i]), 'mouse leave event');
check(Z.MOUSE_ENTER === 7 && Z.MOUSE_LEAVE === 8, 'mouse enter/leave constants consistent');

document.body.dispatch('keydown', { keyCode: 65, ctrlKey: true, shiftKey: true });
check(events.pop().every((v, i) => v === [Z.KEY_DOWN, 65, Z.CONTROL | Z.SHIFT][i]),
      'keydown with ctrl+shift');
document.body.dispatch('keyup', { keyCode: 66, metaKey: true, altKey: true });
check(events.pop().every((v, i) => v === [Z.KEY_UP, 66, Z.SUPER | Z.ALT][i]),
      'keyup with super+alt');
windowTarget.innerWidth = 1024;
windowTarget.innerHeight = 768;
windowTarget.dispatch('resize', {});
check(events.pop().every((v, i) => v === [Z.RESIZE, 1024, 768][i]), 'resize event');

Z.zero_events(null);
check(canvas.countListeners() === 0, 'canvas listeners removed by zero_events(null)');
check(document.body.countListeners() === 0, 'body listeners removed by zero_events(null)');
check(windowTarget.countListeners() === 0, 'window listeners removed by zero_events(null)');
canvas.dispatch('mousedown', { button: 0 });
check(events.length === 0, 'null handler does not throw or receive events');

Z.zero_events(handler);
Z.zero_close();
check(container.children.length === 0, 'canvas removed by zero_close');
check(canvas.countListeners() === 0, 'canvas listeners removed by zero_close');
check(document.body.countListeners() === 0, 'body listeners removed by zero_close');
check(windowTarget.countListeners() === 0, 'window listeners removed by zero_close');
Z.zero_close(); // closing twice must be harmless

console.log(`js/canvas: ${checks} checks, 0 failed`);
