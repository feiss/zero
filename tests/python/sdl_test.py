import ctypes
import os
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
MOCK = os.environ.get("ZERO_SDL2_MOCK")
if not MOCK:
    raise SystemExit("ZERO_SDL2_MOCK environment variable not set")
os.environ["SDL2_LIBRARY"] = MOCK

sys.path.insert(0, str(ROOT / "src" / "python" / "sdl2"))
import zero

lib = ctypes.CDLL(MOCK)
lib.mock_reset.argtypes = []
lib.mock_push_key.argtypes = [ctypes.c_uint32, ctypes.c_int, ctypes.c_int]
lib.mock_push_button.argtypes = [ctypes.c_uint32, ctypes.c_int]
lib.mock_push_motion.argtypes = [ctypes.c_int, ctypes.c_int]
lib.mock_push_window.argtypes = [ctypes.c_int, ctypes.c_int, ctypes.c_int]
lib.mock_push_quit.argtypes = []
lib.mock_set_mod_state.argtypes = [ctypes.c_int]
lib.mock_get_uploaded.argtypes = [ctypes.POINTER(ctypes.c_ubyte)]
lib.mock_get_update_pitch.restype = ctypes.c_int
lib.mock_get_dst_rect.argtypes = [ctypes.POINTER(ctypes.c_int)]
lib.mock_get_int_state.argtypes = [ctypes.POINTER(ctypes.c_int)]

checks = 0


def check(cond, msg):
    global checks
    checks += 1
    assert cond, msg


def int_state():
    arr = (ctypes.c_int * 20)()
    lib.mock_get_int_state(arr)
    return list(arr)


def uploaded():
    arr = (ctypes.c_ubyte * 4096)()
    lib.mock_get_uploaded(arr)
    return bytes(arr)


def dst_rect():
    arr = (ctypes.c_int * 4)()
    lib.mock_get_dst_rect(arr)
    return tuple(arr)


# RGB rendering
lib.mock_reset()
zero.zero_open("SDL test", 2, 2, 3, 2)
s = int_state()
check(s[0] == 1, "SDL_Init")
check(s[2] == 1 and s[4] == 4 and s[5] == 4, "window scaled")
check(s[6] == 1, "renderer created")
check(s[8] == 1 and s[10] == 0x16762004 and s[11] == 1, "texture format/access")
check(s[12] == 2 and s[13] == 2, "texture size")
check(s[14] == 0, "blend mode none")

fb_rgb = bytes([
    255, 0, 0, 0, 255, 0,
    0, 0, 255, 10, 20, 30,
])
check(zero.zero_update(fb_rgb) is True, "RGB update")
s = int_state()
check(s[15] == 1 and lib.mock_get_update_pitch() == 8, "texture upload")
up = uploaded()
check(up[0:4] == bytes((255, 0, 0, 255)), "red pixel")
check(up[4:8] == bytes((0, 255, 0, 255)), "green pixel")
check(up[8:12] == bytes((0, 0, 255, 255)), "blue pixel")
check(up[12:16] == bytes((10, 20, 30, 255)), "last pixel")
check(dst_rect() == (0, 0, 4, 4), "scaled dst rect")
check(s[16] == 1 and s[17] == 1 and s[18] == 1, "clear/copy/present")
zero.zero_close()
s = int_state()
check(s[3] == 1 and s[7] == 1 and s[9] == 1 and s[1] == 1, "cleanup")

# RGBA rendering
lib.mock_reset()
zero.zero_open("SDL rgba", 2, 2, 4, 1)
fb_rgba = bytes([
    100, 0, 0, 255, 0, 100, 0, 128,
    0, 0, 100, 64, 10, 20, 30, 200,
])
check(zero.zero_update(fb_rgba) is True, "RGBA update")
up = uploaded()
check(up[0:4] == bytes((100, 0, 0, 255)), "RGBA pixel 0")
check(up[4:8] == bytes((0, 100, 0, 128)), "RGBA pixel 1")
zero.zero_close()

# Indexed palette + reuse + guard
lib.mock_reset()
zero.zero_open("SDL indexed", 2, 2, 1, 1)
pal = bytearray(256 * 3)
pal[0] = 255
pal[4] = 255
pal[8] = 255
pal[9] = 10; pal[10] = 20; pal[11] = 30
idx = bytes((0, 1, 2, 3))
idx2 = bytes((3, 2, 1, 0))
check(zero.zero_update(idx) is False, "indexed guard")
check(int_state()[15] == 0, "no upload on guard")
check(zero.zero_update(idx, pal) is True, "indexed update")
up = uploaded()
check(up[0:4] == bytes((255, 0, 0, 255)), "indexed red")
check(up[12:16] == bytes((10, 20, 30, 255)), "indexed palette 3")
check(zero.zero_update(idx2) is True, "indexed palette reuse")
up = uploaded()
check(up[0:4] == bytes((10, 20, 30, 255)), "reused palette first")
check(up[12:16] == bytes((255, 0, 0, 255)), "reused palette last")
zero.zero_close()

# Events
lib.mock_reset()
zero.zero_open("SDL events", 2, 2, 4, 2)
events = []
zero.zero_events(lambda t, p1, p2: events.append((t, p1, p2)))
lib.mock_push_key(zero.SDL_KEYDOWN, 97, zero.KMOD_SHIFT | zero.KMOD_CTRL)
lib.mock_push_key(zero.SDL_KEYUP, 98, zero.KMOD_ALT | zero.KMOD_GUI)
lib.mock_set_mod_state(zero.KMOD_CTRL)
lib.mock_push_button(zero.SDL_MOUSEBUTTONDOWN, zero.SDL_BUTTON_LEFT)
check(zero.zero_update(fb_rgba) is True, "events update 1")
expected = [
    (zero.KEY_DOWN, 97, zero.SHIFT | zero.CONTROL),
    (zero.KEY_UP, 98, zero.ALT | zero.SUPER),
    (zero.MOUSE_DOWN, zero.MOUSE_LEFT, zero.CONTROL),
]
check(events == expected, "event translation 1: " + repr(events))
events.clear()
lib.mock_set_mod_state(0)
lib.mock_push_button(zero.SDL_MOUSEBUTTONUP, zero.SDL_BUTTON_RIGHT)
lib.mock_push_button(zero.SDL_MOUSEBUTTONDOWN, zero.SDL_BUTTON_MIDDLE)
lib.mock_push_motion(10, 6)
lib.mock_push_window(zero.SDL_WINDOWEVENT_ENTER, 0, 0)
lib.mock_push_window(zero.SDL_WINDOWEVENT_LEAVE, 0, 0)
lib.mock_push_window(zero.SDL_WINDOWEVENT_RESIZED, 320, 240)
check(zero.zero_update(fb_rgba) is True, "events update 2")
expected = [
    (zero.MOUSE_UP, zero.MOUSE_RIGHT, 0),
    (zero.MOUSE_DOWN, zero.MOUSE_MIDDLE, 0),
    (zero.MOUSE_MOVE, 5, 3),
    (zero.MOUSE_ENTER, 0, 0),
    (zero.MOUSE_LEAVE, 0, 0),
    (zero.RESIZE, 320, 240),
]
check(events == expected, "event translation 2: " + repr(events))
lib.mock_push_quit()
check(zero.zero_update(fb_rgba) is False, "SDL_QUIT stops loop")
zero.zero_events(None)
events.clear()
lib.mock_push_key(zero.SDL_KEYDOWN, 120, 0)
check(zero.zero_update(fb_rgba) is True, "update after handler cleared")
check(events == [], "handler cleared")
zero.zero_close()

print(f"python/sdl2: {checks} checks, 0 failed")
