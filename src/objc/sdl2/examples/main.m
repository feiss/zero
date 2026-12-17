#include "../zero.m"

static int running = 1;

static void on_event(int type, int p1, int p2) {
  (void)p1;
  (void)p2;
  if (type == KEY_DOWN || type == MOUSE_UP) running = 0;
}

int main(void) {
  static unsigned char fb[320 * 200 * 4];
  for (int y = 0; y < 200; y++) {
    for (int x = 0; x < 320; x++) {
      int i = (y * 320 + x) * 4;
      fb[i + 0] = (unsigned char)(x * 255 / 319);
      fb[i + 1] = (unsigned char)(y * 255 / 199);
      fb[i + 2] = 64;
      fb[i + 3] = 255;
    }
  }
  zero_open("Zero SDL2 demo", 320, 200, 4, 2);
  zero_events(on_event);
  while (running) {
    if (!zero_update(fb, NULL)) break;
  }
  zero_close();
  return 0;
}
