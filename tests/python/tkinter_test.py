import base64
import importlib.util
import io
import sys
import types
from pathlib import Path
from types import SimpleNamespace

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]

roots = []
photos = []
canvases = []


class FakePhotoImage:
    def __init__(self, **kwargs):
        self.kwargs = kwargs
        self.source = None
        self.zoom_factor = None
        if kwargs.get("data"):
            self.source = base64.b64decode(kwargs["data"])
        photos.append(self)

    def zoom(self, sx, sy):
        copy = FakePhotoImage()
        copy.source = self.source
        copy.zoom_factor = (sx, sy)
        return copy


class FakeCanvas:
    def __init__(self, root, **kwargs):
        self.root = root
        self.kwargs = kwargs
        self.bindings = {}
        self.items = {}
        self.next_id = 1
        self.focused = False
        self.packed = False
        canvases.append(self)

    def pack(self):
        self.packed = True

    def bind(self, event, fn):
        self.bindings[event] = fn

    def focus_set(self):
        self.focused = True

    def create_image(self, x, y, anchor=None, image=None):
        item_id = self.next_id
        self.next_id += 1
        self.items[item_id] = {"x": x, "y": y, "anchor": anchor, "image": image}
        return item_id

    def itemconfigure(self, item_id, image=None):
        self.items[item_id]["image"] = image


class FakeRoot:
    def __init__(self):
        self.title_text = ""
        self.bindings = {}
        self.updates = 0
        self.destroyed = False
        roots.append(self)

    def title(self, text):
        self.title_text = text

    def bind(self, event, fn):
        self.bindings[event] = fn

    def update(self):
        self.updates += 1

    def destroy(self):
        self.destroyed = True


fake_tk = types.ModuleType("tkinter")
fake_tk.Tk = FakeRoot
fake_tk.Canvas = FakeCanvas
fake_tk.PhotoImage = FakePhotoImage
sys.modules["tkinter"] = fake_tk

spec = importlib.util.spec_from_file_location(
    "zero_tk", ROOT / "src" / "python" / "tkinter" / "zero.py")
zero = importlib.util.module_from_spec(spec)
spec.loader.exec_module(zero)

checks = 0


def check(cond, msg):
    global checks
    checks += 1
    assert cond, msg


def photo_image(photo):
    img = Image.open(io.BytesIO(photo.source))
    img.load()
    return img


# ---- RGB rendering + scale ----
zero.zero_open("Tk Test", 2, 2, 3, 2)
check(len(roots) == 1 and roots[0].title_text == "Tk Test", "root title")
root = roots[0]
canvas = canvases[0]
check(canvas.kwargs["width"] == 4 and canvas.kwargs["height"] == 4, "canvas scaled size")
check(canvas.packed and canvas.focused, "canvas packed/focused")
for event in ("<ButtonPress>", "<ButtonRelease>", "<Motion>", "<Enter>", "<Leave>"):
    check(event in canvas.bindings, "canvas binding " + event)
for event in ("<KeyPress>", "<KeyRelease>", "<Configure>"):
    check(event in root.bindings, "root binding " + event)

fb = bytes([
    255, 0, 0,    0, 255, 0,
    0, 0, 255,    10, 20, 30
])
check(zero.zero_update(fb) is True, "RGB update")
check(root.updates == 1, "root updated")
item = canvas.items[1]
check(item["anchor"] == "nw" and item["image"].zoom_factor == (2, 2), "zoomed image item")
img = photo_image(item["image"])
check(img.mode == "RGB" and img.size == (2, 2), "PNG image decoded")
check(img.tobytes() == fb, "PNG RGB pixel data")

# ---- Indexed guard + palette reuse ----
zero.zero_close()
check(root.destroyed, "root destroyed")
check(zero._state["root"] is None, "state reset")

zero.zero_open("Tk Indexed", 3, 2, 1, 1)
root = roots[-1]
canvas = canvases[-1]
pal = bytearray(256 * 3)
pal[0:3] = bytes((255, 0, 0))
pal[3:6] = bytes((0, 255, 0))
pal[6:9] = bytes((0, 0, 255))
idx = bytes((0, 1, 2, 0, 1, 2))
updates_before = root.updates
check(zero.zero_update(idx) is False, "indexed without palette fails")
check(root.updates == updates_before, "no update without palette")
check(zero.zero_update(idx, pal) is True, "indexed with palette")
check(root.updates == updates_before + 1, "indexed root update")
img = photo_image(canvas.items[1]["image"])
expected = bytes((255, 0, 0, 0, 255, 0, 0, 0, 255,
                  255, 0, 0, 0, 255, 0, 0, 0, 255))
check(img.size == (3, 2) and img.tobytes() == expected, "indexed PNG pixels")
idx2 = bytes((2, 2, 2, 1, 1, 1))
check(zero.zero_update(idx2) is True, "indexed palette reuse")
img = photo_image(canvas.items[1]["image"])
check(img.tobytes() == bytes((0, 0, 255) * 3 + (0, 255, 0) * 3),
      "reused palette pixels")

# ---- RGBA rendering ----
zero.zero_close()
zero.zero_open("Tk RGBA", 2, 2, 4, 1)
root = roots[-1]
canvas = canvases[-1]
fb_rgba = bytes([
    100, 0, 0, 255,   0, 100, 0, 128,
    0, 0, 100, 64,    10, 20, 30, 200
])
check(zero.zero_update(fb_rgba) is True, "RGBA update")
img = photo_image(canvas.items[1]["image"])
check(img.tobytes() == bytes((100, 0, 0, 0, 100, 0, 0, 0, 100, 10, 20, 30)),
      "RGBA converted to RGB PNG")

# ---- Events ----
events = []
zero.zero_events(lambda t, p1, p2: events.append((t, p1, p2)))

root.bindings["<KeyPress>"](SimpleNamespace(keycode=65, state=0x1 | 0x4))
check(events.pop() == (zero.KEY_DOWN, 65, zero.SHIFT | zero.CONTROL), "key press")
root.bindings["<KeyRelease>"](SimpleNamespace(keycode=66, state=0x8 | 0x40))
check(events.pop() == (zero.KEY_UP, 66, zero.ALT | zero.SUPER), "key release")

canvas.bindings["<ButtonPress>"](SimpleNamespace(num=1, state=0x8, x=0, y=0))
check(events.pop() == (zero.MOUSE_DOWN, zero.MOUSE_LEFT, zero.ALT), "left button")
canvas.bindings["<ButtonPress>"](SimpleNamespace(num=3, state=0, x=0, y=0))
check(events.pop() == (zero.MOUSE_DOWN, zero.MOUSE_RIGHT, 0), "right button")
canvas.bindings["<ButtonRelease>"](SimpleNamespace(num=2, state=0, x=0, y=0))
check(events.pop() == (zero.MOUSE_UP, zero.MOUSE_MIDDLE, 0), "middle button")
canvas.bindings["<Motion>"](SimpleNamespace(x=10, y=6))
check(events.pop() == (zero.MOUSE_MOVE, 10, 6), "mouse move")
canvas.bindings["<Enter>"](SimpleNamespace())
check(events.pop() == (zero.MOUSE_ENTER, 0, 0), "mouse enter")
canvas.bindings["<Leave>"](SimpleNamespace())
check(events.pop() == (zero.MOUSE_LEAVE, 0, 0), "mouse leave")
root.bindings["<Configure>"](SimpleNamespace(width=640, height=480))
check(events.pop() == (zero.RESIZE, 640, 480), "resize")

zero.zero_events(None)
canvas.bindings["<Motion>"](SimpleNamespace(x=1, y=2))
check(events == [], "handler cleared")
zero.zero_close()
zero.zero_close()

print(f"python/tkinter: {checks} checks, 0 failed")
