import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import zero

w = h = 256
fb = bytearray(w * h * 3)
for y in range(h):
    for x in range(w):
        i = (y * w + x) * 3
        fb[i + 0] = y
        fb[i + 1] = x
        fb[i + 2] = 255 - x

zero.zero_open("rgb.png", w, h, 3, 1)
zero.zero_update(fb)
