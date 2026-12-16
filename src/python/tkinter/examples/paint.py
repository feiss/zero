import os
import sys

sys.path.insert(0, os.path.join(os.path.dirname(__file__), ".."))
import zero

w = h = 256
fb = bytearray(w * h * 4)
state = {"run": True, "drawing": False}


def on_event(t, p1, p2):
    if t == zero.KEY_DOWN:
        state["run"] = False
    elif t == zero.MOUSE_DOWN:
        state["drawing"] = True
    elif t == zero.MOUSE_UP:
        state["drawing"] = False
    elif t == zero.MOUSE_MOVE and state["drawing"]:
        if 0 <= p1 < w and 0 <= p2 < h:
            i = (p2 * w + p1) * 4
            fb[i:i + 4] = bytes((255, 255, 255, 255))


zero.zero_open("Zero Tkinter - Paint example", w, h, 4, 1)
zero.zero_events(on_event)
while state["run"]:
    zero.zero_update(fb)
zero.zero_close()
