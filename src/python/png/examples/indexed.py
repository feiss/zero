import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import zero

w = h = 256
fb = bytearray(w * h)
pal = bytearray(256 * 3)
for i in range(256):
    pal[i * 3 + 0] = i // 2 + 128
    pal[i * 3 + 1] = i // 2
    pal[i * 3 + 2] = 255 - i
for y in range(h):
    for x in range(w):
        fb[y * w + x] = x

zero.zero_open("indexed.png", w, h, 1, 1)
zero.zero_update(fb, pal)
