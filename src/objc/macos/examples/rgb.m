#include "../zero.m"

static int run = 1;

static void event_handler(int type, int param1, int param2) {
  (void)param1;
  (void)param2;
  if (type == KEY_DOWN || type == MOUSE_UP) run = 0;
}

int main(void) {
  static unsigned char fb[256 * 256 * 3];
  unsigned char *p = fb;
  for (int y = 0; y < 256; y++) {
    for (int x = 0; x < 256; x++) {
      p[0] = (unsigned char)y;
      p[1] = (unsigned char)x;
      p[2] = (unsigned char)(255 - x);
      p += 3;
    }
  }
  zero_open("Zero Cocoa - RGB example", 256, 256, 3, 2);
  zero_events(event_handler);
  while (run) {
    if (!zero_update(fb, NULL)) break;
  }
  zero_close();
  return 0;
}
