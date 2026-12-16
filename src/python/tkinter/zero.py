"""ZERO Tkinter backend - simple window rendering and events using stdlib Tkinter."""

import base64
import struct
import tkinter as tk
import zlib

RESIZE = 1
KEY_DOWN = 2
KEY_UP = 3
MOUSE_DOWN = 4
MOUSE_UP = 5
MOUSE_MOVE = 6
MOUSE_ENTER = 7
MOUSE_LEAVE = 8

SHIFT = 1
CONTROL = 2
ALT = 4
SUPER = 8

MOUSE_LEFT = 0
MOUSE_RIGHT = 1
MOUSE_MIDDLE = 2

_state = {
    "root": None,
    "canvas": None,
    "photo": None,
    "photo_item": None,
    "width": 0,
    "height": 0,
    "depth": 0,
    "scale": 1,
    "palette": None,
    "handler": None,
}


def _as_bytes(values):
    if values is None:
        return None
    if isinstance(values, (bytes, bytearray, memoryview)):
        return bytes(values)
    return bytes(values)


def _png_bytes(width, height, rgb):
    stride = width * 3
    raw = bytearray()
    for y in range(height):
        raw.append(0)
        raw.extend(rgb[y * stride:(y + 1) * stride])

    def chunk(tag, data):
        return (struct.pack(">I", len(data)) + tag + data +
                struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    ihdr = struct.pack(">IIBBBBB", width, height, 8, 2, 0, 0, 0)
    return (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", ihdr) +
            chunk(b"IDAT", zlib.compress(bytes(raw), 6)) +
            chunk(b"IEND", b""))


def _modifiers(state):
    mods = 0
    if state & 0x0001:
        mods |= SHIFT
    if state & 0x0004:
        mods |= CONTROL
    if state & 0x0008:
        mods |= ALT
    if state & 0x0040:
        mods |= SUPER
    return mods


def _button(num):
    return {1: MOUSE_LEFT, 3: MOUSE_RIGHT, 2: MOUSE_MIDDLE}.get(num, -1)


def _on_key_press(event):
    if _state["handler"]:
        _state["handler"](KEY_DOWN, int(getattr(event, "keycode", 0)), _modifiers(event.state))


def _on_key_release(event):
    if _state["handler"]:
        _state["handler"](KEY_UP, int(getattr(event, "keycode", 0)), _modifiers(event.state))


def _on_button(event, event_type):
    if _state["handler"]:
        button = _button(int(getattr(event, "num", 0)))
        if button >= 0:
            _state["handler"](event_type, button, _modifiers(event.state))


def _on_mouse_move(event):
    if _state["handler"]:
        scale = _state["scale"]
        _state["handler"](MOUSE_MOVE, int(event.x // scale), int(event.y // scale))


def _on_enter(event):
    if _state["handler"]:
        _state["handler"](MOUSE_ENTER, 0, 0)


def _on_leave(event):
    if _state["handler"]:
        _state["handler"](MOUSE_LEAVE, 0, 0)


def _on_configure(event):
    if _state["handler"]:
        _state["handler"](RESIZE, int(event.width), int(event.height))


def zero_open(target, width, height, depth, scale=1):
    if _state["root"] is not None:
        zero_close()

    width = max(1, int(width))
    height = max(1, int(height))
    scale = max(1, int(scale))
    depth = 1 if depth == 1 else (3 if depth == 3 else 4)

    root = tk.Tk()
    root.title(str(target))
    canvas = tk.Canvas(root, width=width * scale, height=height * scale,
                       highlightthickness=0)
    canvas.pack()

    root.bind("<KeyPress>", _on_key_press)
    root.bind("<KeyRelease>", _on_key_release)
    root.bind("<Configure>", _on_configure)
    canvas.bind("<ButtonPress>", lambda e: _on_button(e, MOUSE_DOWN))
    canvas.bind("<ButtonRelease>", lambda e: _on_button(e, MOUSE_UP))
    canvas.bind("<Motion>", _on_mouse_move)
    canvas.bind("<Enter>", _on_enter)
    canvas.bind("<Leave>", _on_leave)
    canvas.focus_set()

    _state.update({
        "root": root,
        "canvas": canvas,
        "photo": None,
        "photo_item": None,
        "width": width,
        "height": height,
        "depth": depth,
        "scale": scale,
        "palette": None,
        "handler": None,
    })


def zero_update(framebuffer, palette=None):
    root = _state["root"]
    if root is None:
        return False

    width = _state["width"]
    height = _state["height"]
    depth = _state["depth"]
    scale = _state["scale"]
    fb = _as_bytes(framebuffer)
    pal = _as_bytes(palette)

    rgb = bytearray(width * height * 3)
    if depth == 1:
        if pal is not None:
            _state["palette"] = pal
        if _state["palette"] is None:
            return False
        palette_bytes = _state["palette"]
        for i in range(width * height):
            idx = fb[i]
            rgb[i * 3 + 0] = palette_bytes[idx * 3 + 0]
            rgb[i * 3 + 1] = palette_bytes[idx * 3 + 1]
            rgb[i * 3 + 2] = palette_bytes[idx * 3 + 2]
    elif depth == 3:
        rgb[:] = fb[:width * height * 3]
    else:
        for i in range(width * height):
            rgb[i * 3 + 0] = fb[i * 4 + 0]
            rgb[i * 3 + 1] = fb[i * 4 + 1]
            rgb[i * 3 + 2] = fb[i * 4 + 2]

    data = base64.b64encode(_png_bytes(width, height, bytes(rgb))).decode("ascii")
    photo = tk.PhotoImage(data=data, format="PNG")
    if scale > 1:
        photo = photo.zoom(scale, scale)

    canvas = _state["canvas"]
    if _state["photo_item"] is None:
        _state["photo_item"] = canvas.create_image(0, 0, anchor="nw", image=photo)
    else:
        canvas.itemconfigure(_state["photo_item"], image=photo)
    _state["photo"] = photo

    try:
        root.update()
    except Exception:
        return False
    return True


def zero_events(handler):
    _state["handler"] = handler


def zero_close():
    root = _state["root"]
    if root is not None:
        try:
            root.destroy()
        except Exception:
            pass
    _state.update({
        "root": None,
        "canvas": None,
        "photo": None,
        "photo_item": None,
        "width": 0,
        "height": 0,
        "depth": 0,
        "scale": 1,
        "palette": None,
        "handler": None,
    })
