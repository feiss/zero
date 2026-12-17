import zero

w, h = 320, 200
fb = bytearray(w * h * 4)
for y in range(h):
    for x in range(w):
        i = (y * w + x) * 4
        fb[i + 0] = x * 255 // (w - 1)
        fb[i + 1] = y * 255 // (h - 1)
        fb[i + 2] = 64
        fb[i + 3] = 255

state = {"running": True}
zero.zero_open("Zero SDL2 demo", w, h, 4, 2)
zero.zero_events(lambda t, p1, p2: state.update(running=False)
                 if t in (zero.KEY_DOWN, zero.MOUSE_UP) else None)
while state["running"]:
    if not zero.zero_update(fb):
        break
zero.zero_close()
