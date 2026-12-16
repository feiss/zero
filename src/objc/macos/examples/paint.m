#include "../zero.m"

static int run = 1;
static int drawing = 0;
static unsigned int fb[256 * 256];

static void event_handler(int type, int param1, int param2) {
  switch (type) {
    case KEY_DOWN:
      run = 0;
      break;
    case MOUSE_DOWN:
      drawing = 1;
      break;
    case MOUSE_UP:
      drawing = 0;
      break;
    case MOUSE_MOVE:
      if (drawing && param1 >= 0 && param1 < 256 && param2 >= 0 && param2 < 256) {
        fb[param2 * 256 + param1] = MAKE_RGBA(255, 255, 255, 255);
      }
      break;
  }
}

int main(void) {
  zero_open("Zero Cocoa - Paint example", 256, 256, 4, 1);
  zero_events(event_handler);
  while (run) {
    if (!zero_update(fb, NULL)) break;
  }
  zero_close();
  return 0;
}
