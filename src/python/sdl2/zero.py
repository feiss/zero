"""ZERO Python SDL2 backend using only ctypes from the standard library."""

import ctypes
import ctypes.util
import os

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

SDL_INIT_VIDEO = 0x20
SDL_WINDOWPOS_CENTERED = 0x2FFF0000
SDL_WINDOW_SHOWN = 0x4
SDL_RENDERER_ACCELERATED = 0x2
SDL_TEXTUREACCESS_STREAMING = 1
SDL_PIXELFORMAT_RGBA32 = 0x16762004
SDL_BLENDMODE_NONE = 0

SDL_QUIT = 0x100
SDL_WINDOWEVENT = 0x200
SDL_KEYDOWN = 0x300
SDL_KEYUP = 0x301
SDL_MOUSEMOTION = 0x400
SDL_MOUSEBUTTONDOWN = 0x401
SDL_MOUSEBUTTONUP = 0x402

SDL_WINDOWEVENT_RESIZED = 5
SDL_WINDOWEVENT_SIZE_CHANGED = 6
SDL_WINDOWEVENT_ENTER = 10
SDL_WINDOWEVENT_LEAVE = 11

SDL_BUTTON_LEFT = 1
SDL_BUTTON_MIDDLE = 2
SDL_BUTTON_RIGHT = 3

KMOD_SHIFT = 0x0003
KMOD_CTRL = 0x00C0
KMOD_ALT = 0x0300
KMOD_GUI = 0x0C00


class SDL_Rect(ctypes.Structure):
    _fields_ = [("x", ctypes.c_int), ("y", ctypes.c_int),
                ("w", ctypes.c_int), ("h", ctypes.c_int)]


class SDL_Keysym(ctypes.Structure):
    _fields_ = [("scancode", ctypes.c_int), ("sym", ctypes.c_int),
                ("mod", ctypes.c_uint16), ("unused", ctypes.c_uint32)]


class SDL_KeyboardEvent(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_uint32), ("timestamp", ctypes.c_uint32),
        ("windowID", ctypes.c_uint32), ("state", ctypes.c_uint8),
        ("repeat", ctypes.c_uint8), ("padding2", ctypes.c_uint8),
        ("padding3", ctypes.c_uint8), ("keysym", SDL_Keysym),
    ]


class SDL_MouseButtonEvent(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_uint32), ("timestamp", ctypes.c_uint32),
        ("windowID", ctypes.c_uint32), ("which", ctypes.c_uint32),
        ("button", ctypes.c_uint8), ("state", ctypes.c_uint8),
        ("clicks", ctypes.c_uint8), ("padding1", ctypes.c_uint8),
        ("x", ctypes.c_int32), ("y", ctypes.c_int32),
    ]


class SDL_MouseMotionEvent(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_uint32), ("timestamp", ctypes.c_uint32),
        ("windowID", ctypes.c_uint32), ("which", ctypes.c_uint32),
        ("state", ctypes.c_uint32), ("x", ctypes.c_int32),
        ("y", ctypes.c_int32), ("xrel", ctypes.c_int32),
        ("yrel", ctypes.c_int32),
    ]


class SDL_WindowEvent(ctypes.Structure):
    _fields_ = [
        ("type", ctypes.c_uint32), ("timestamp", ctypes.c_uint32),
        ("windowID", ctypes.c_uint32), ("event", ctypes.c_uint8),
        ("padding1", ctypes.c_uint8), ("padding2", ctypes.c_uint8),
        ("padding3", ctypes.c_uint8), ("data1", ctypes.c_int32),
        ("data2", ctypes.c_int32),
    ]


class SDL_Event(ctypes.Union):
    _fields_ = [
        ("type", ctypes.c_uint32), ("key", SDL_KeyboardEvent),
        ("button", SDL_MouseButtonEvent), ("motion", SDL_MouseMotionEvent),
        ("window", SDL_WindowEvent), ("padding", ctypes.c_uint8 * 56),
    ]


_lib = None


def _configure(lib):
    lib.SDL_Init.argtypes = [ctypes.c_uint32]
    lib.SDL_Init.restype = ctypes.c_int
    lib.SDL_Quit.argtypes = []
    lib.SDL_Quit.restype = None
    lib.SDL_CreateWindow.argtypes = [
        ctypes.c_char_p, ctypes.c_int, ctypes.c_int, ctypes.c_int,
        ctypes.c_int, ctypes.c_uint32]
    lib.SDL_CreateWindow.restype = ctypes.c_void_p
    lib.SDL_DestroyWindow.argtypes = [ctypes.c_void_p]
    lib.SDL_DestroyWindow.restype = None
    lib.SDL_CreateRenderer.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_uint32]
    lib.SDL_CreateRenderer.restype = ctypes.c_void_p
    lib.SDL_DestroyRenderer.argtypes = [ctypes.c_void_p]
    lib.SDL_DestroyRenderer.restype = None
    lib.SDL_CreateTexture.argtypes = [
        ctypes.c_void_p, ctypes.c_uint32, ctypes.c_int, ctypes.c_int, ctypes.c_int]
    lib.SDL_CreateTexture.restype = ctypes.c_void_p
    lib.SDL_DestroyTexture.argtypes = [ctypes.c_void_p]
    lib.SDL_DestroyTexture.restype = None
    lib.SDL_SetTextureBlendMode.argtypes = [ctypes.c_void_p, ctypes.c_int]
    lib.SDL_SetTextureBlendMode.restype = ctypes.c_int
    lib.SDL_UpdateTexture.argtypes = [
        ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_int]
    lib.SDL_UpdateTexture.restype = ctypes.c_int
    lib.SDL_RenderClear.argtypes = [ctypes.c_void_p]
    lib.SDL_RenderClear.restype = ctypes.c_int
    lib.SDL_RenderCopy.argtypes = [
        ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p,
        ctypes.POINTER(SDL_Rect)]
    lib.SDL_RenderCopy.restype = ctypes.c_int
    lib.SDL_RenderPresent.argtypes = [ctypes.c_void_p]
    lib.SDL_RenderPresent.restype = None
    lib.SDL_PollEvent.argtypes = [ctypes.POINTER(SDL_Event)]
    lib.SDL_PollEvent.restype = ctypes.c_int
    lib.SDL_GetModState.argtypes = []
    lib.SDL_GetModState.restype = ctypes.c_int


def _get_lib():
    global _lib
    if _lib is not None:
        return _lib
    candidates = []
    env = os.environ.get("SDL2_LIBRARY")
    if env:
        candidates.append(env)
    if os.name == "nt":
        candidates.append("SDL2.dll")
    elif os.uname().sysname == "Darwin":
        candidates.extend(["libSDL2-2.0.0.dylib", "libSDL2.dylib"])
    else:
        candidates.extend(["libSDL2-2.0.so.0", "libSDL2.so"])
    found = ctypes.util.find_library("SDL2")
    if found:
        candidates.append(found)
    last_error = None
    for name in candidates:
        if not name:
            continue
        try:
            lib = ctypes.CDLL(name)
            _configure(lib)
            _lib = lib
            return lib
        except OSError as err:
            last_error = err
    raise RuntimeError("SDL2 library not found. Install SDL2 or set SDL2_LIBRARY.") from last_error


_state = {
    "lib": None,
    "window": None,
    "renderer": None,
    "texture": None,
    "width": 1,
    "height": 1,
    "depth": 3,
    "scale": 1,
    "palette": None,
    "converted": None,
    "handler": None,
}


def _modifiers(mod):
    out = 0
    if mod & KMOD_SHIFT:
        out |= SHIFT
    if mod & KMOD_CTRL:
        out |= CONTROL
    if mod & KMOD_ALT:
        out |= ALT
    if mod & KMOD_GUI:
        out |= SUPER
    return out


def _button_code(button):
    return {SDL_BUTTON_LEFT: MOUSE_LEFT, SDL_BUTTON_RIGHT: MOUSE_RIGHT,
            SDL_BUTTON_MIDDLE: MOUSE_MIDDLE}.get(button, -1)


def _as_bytes(values):
    if values is None:
        return None
    if isinstance(values, (bytes, bytearray, memoryview)):
        return bytes(values)
    return bytes(values)


def zero_open(title, width, height, depth, scale=1):
    zero_close()
    lib = _get_lib()
    width = max(1, int(width))
    height = max(1, int(height))
    scale = max(1, int(scale))
    depth = 1 if depth == 1 else (3 if depth == 3 else 4)

    if lib.SDL_Init(SDL_INIT_VIDEO) != 0:
        raise RuntimeError("SDL_Init failed")
    window = lib.SDL_CreateWindow(
        str(title).encode("utf-8"), SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        width * scale, height * scale, SDL_WINDOW_SHOWN)
    if not window:
        raise RuntimeError("SDL_CreateWindow failed")
    renderer = lib.SDL_CreateRenderer(window, -1, SDL_RENDERER_ACCELERATED)
    if not renderer:
        renderer = lib.SDL_CreateRenderer(window, -1, 0)
    if not renderer:
        lib.SDL_DestroyWindow(window)
        raise RuntimeError("SDL_CreateRenderer failed")
    texture = lib.SDL_CreateTexture(
        renderer, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING,
        width, height)
    if not texture:
        lib.SDL_DestroyRenderer(renderer)
        lib.SDL_DestroyWindow(window)
        raise RuntimeError("SDL_CreateTexture failed")
    lib.SDL_SetTextureBlendMode(texture, SDL_BLENDMODE_NONE)

    _state.update({
        "lib": lib, "window": window, "renderer": renderer, "texture": texture,
        "width": width, "height": height, "depth": depth, "scale": scale,
        "palette": None, "handler": None,
        "converted": (ctypes.c_ubyte * (width * height * 4))(),
    })


def zero_update(framebuffer, palette=None):
    lib = _state["lib"]
    if lib is None or not _state["window"]:
        return False
    if palette is not None:
        _state["palette"] = _as_bytes(palette)
    if _state["depth"] == 1 and _state["palette"] is None:
        return False

    width = _state["width"]
    height = _state["height"]
    depth = _state["depth"]
    scale = _state["scale"]
    fb = _as_bytes(framebuffer)
    rgba = bytearray(width * height * 4)

    if depth == 1:
        pal = _state["palette"]
        for i in range(width * height):
            idx = fb[i]
            o = i * 4
            rgba[o + 0] = pal[idx * 3 + 0]
            rgba[o + 1] = pal[idx * 3 + 1]
            rgba[o + 2] = pal[idx * 3 + 2]
            rgba[o + 3] = 255
    elif depth == 3:
        for i in range(width * height):
            s = i * 3
            o = i * 4
            rgba[o + 0] = fb[s + 0]
            rgba[o + 1] = fb[s + 1]
            rgba[o + 2] = fb[s + 2]
            rgba[o + 3] = 255
    else:
        rgba[:] = fb[:width * height * 4]

    converted = _state["converted"]
    ctypes.memmove(converted, bytes(rgba), len(rgba))
    lib.SDL_UpdateTexture(
        _state["texture"], None, ctypes.cast(converted, ctypes.c_void_p),
        width * 4)
    lib.SDL_RenderClear(_state["renderer"])
    dst = SDL_Rect(0, 0, width * scale, height * scale)
    lib.SDL_RenderCopy(_state["renderer"], _state["texture"], None, ctypes.byref(dst))
    lib.SDL_RenderPresent(_state["renderer"])

    alive = True
    event = SDL_Event()
    while lib.SDL_PollEvent(ctypes.byref(event)):
        etype = event.type
        handler = _state["handler"]
        if etype == SDL_QUIT:
            alive = False
        elif etype in (SDL_KEYDOWN, SDL_KEYUP):
            if handler:
                handler(KEY_DOWN if etype == SDL_KEYDOWN else KEY_UP,
                        int(event.key.keysym.sym),
                        _modifiers(event.key.keysym.mod))
        elif etype in (SDL_MOUSEBUTTONDOWN, SDL_MOUSEBUTTONUP):
            mapped = _button_code(event.button.button)
            if handler and mapped >= 0:
                handler(MOUSE_DOWN if etype == SDL_MOUSEBUTTONDOWN else MOUSE_UP,
                        mapped, _modifiers(lib.SDL_GetModState()))
        elif etype == SDL_MOUSEMOTION:
            if handler:
                handler(MOUSE_MOVE,
                        int(event.motion.x // scale),
                        int(event.motion.y // scale))
        elif etype == SDL_WINDOWEVENT:
            if not handler:
                continue
            wevent = event.window.event
            if wevent == SDL_WINDOWEVENT_ENTER:
                handler(MOUSE_ENTER, 0, 0)
            elif wevent == SDL_WINDOWEVENT_LEAVE:
                handler(MOUSE_LEAVE, 0, 0)
            elif wevent in (SDL_WINDOWEVENT_RESIZED, SDL_WINDOWEVENT_SIZE_CHANGED):
                handler(RESIZE, int(event.window.data1), int(event.window.data2))
    return alive


def zero_events(handler):
    _state["handler"] = handler


def zero_close():
    lib = _state["lib"]
    if lib is not None:
        if _state["texture"]:
            lib.SDL_DestroyTexture(_state["texture"])
        if _state["renderer"]:
            lib.SDL_DestroyRenderer(_state["renderer"])
        if _state["window"]:
            lib.SDL_DestroyWindow(_state["window"])
        lib.SDL_Quit()
    _state.update({
        "lib": None, "window": None, "renderer": None, "texture": None,
        "width": 1, "height": 1, "depth": 3, "scale": 1,
        "palette": None, "converted": None, "handler": None,
    })
