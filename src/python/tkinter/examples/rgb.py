import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import zero

w = h = 256
scale = 2
fb = bytearray(w * h * 3)
for y in range(h):
    for x in range(w):
        i = (y * w + x) * 3
        fb[i + 0] = y
        fb[i + 1] = x
        fb[i + 2] = 255 - x

zero.zero_open("Zero Tkinter - RGB example", w, h, 3, scale)
running = [True]
zero.zero_events(lambda t, p1, p2: running.__setitem__(0, False) if t == zero.KEY_DOWN else None)
while running[0]:
    zero.zero_update(fb)
zero.zero_close()
