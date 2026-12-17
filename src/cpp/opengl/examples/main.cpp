#include "../zero.hpp"

static int running = 1;

static void on_event(int type, int p1, int p2) {
  (void)p1;
  (void)p2;
  if (type == KEY_DOWN || type == MOUSE_UP) running = 0;
}

int main() {
  const int w = 320;
  const int h = 200;
  static unsigned char fb[w * h * 4];
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      int i = (y * w + x) * 4;
      fb[i + 0] = (unsigned char)(x * 255 / (w - 1));
      fb[i + 1] = (unsigned char)(y * 255 / (h - 1));
      fb[i + 2] = 64;
      fb[i + 3] = 255;
    }
  }
  zero_open("Zero OpenGL demo", w, h, 4, 2);
  zero_events(on_event);
  while (running) {
    if (!zero_update(fb)) break;
  }
  zero_close();
  return 0;
}
