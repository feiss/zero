import sys
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "src" / "python" / "png"))
import zero

checks = 0


def check(cond, msg):
    global checks
    checks += 1
    assert cond, msg


# RGB scaled 2x
zero.zero_open("py_png_rgb.png", 2, 2, 3, 2)
fb = bytes([
    255, 0, 0,    0, 255, 0,
    0, 0, 255,    10, 20, 30
])
check(zero.zero_update(fb) is True, "RGB update")
with Image.open("py_png_rgb.png") as img:
    check(img.mode == "RGB" and img.size == (4, 4), "RGB PNG size/mode")
    check(img.getpixel((0, 0)) == (255, 0, 0), "RGB red top-left")
    check(img.getpixel((3, 3)) == (10, 20, 30), "RGB bottom-right scaled")

# RGBA
zero.zero_open("py_png_rgba.png", 2, 2, 4, 1)
fb = bytes([
    100, 0, 0, 255,   0, 100, 0, 128,
    0, 0, 100, 64,    10, 20, 30, 200
])
check(zero.zero_update(fb) is True, "RGBA update")
with Image.open("py_png_rgba.png") as img:
    check(img.mode == "RGBA" and img.size == (2, 2), "RGBA PNG size/mode")
    check(img.getpixel((1, 0)) == (0, 100, 0, 128), "RGBA pixel")

# Indexed guard, then palette and palette reuse
pal = bytearray(256 * 3)
pal[0:3] = bytes((255, 0, 0))
pal[3:6] = bytes((0, 255, 0))
pal[6:9] = bytes((0, 0, 255))
pal[9:12] = bytes((10, 20, 30))
idx = bytes((0, 1, 2, 3))
idx2 = bytes((3, 2, 1, 0))
zero.zero_open("py_png_indexed.png", 2, 2, 1, 1)
check(zero.zero_update(idx) is False, "indexed without palette fails")
check(zero.zero_update(idx, pal) is True, "indexed with palette")
check(zero.zero_update(idx2) is True, "indexed palette reuse")
with Image.open("py_png_indexed.png") as img:
    check(img.mode == "RGBA" and img.size == (2, 2), "indexed PNG size/mode")
    check(img.getpixel((0, 0)) == (10, 20, 30, 255), "indexed palette pixel")
    check(img.getpixel((1, 1)) == (255, 0, 0, 255), "indexed reused palette pixel")

# New open resets palette
zero.zero_open("py_png_guard.png", 2, 2, 1, 1)
check(zero.zero_update(idx) is False, "palette reset on open")
check(not Path("py_png_guard.png").exists(), "guard file not written")
zero.zero_close()

print(f"python/png: {checks} checks, 0 failed")
