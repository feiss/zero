#include "test_util.h"
#include "../../src/c/wingl/zero.h"
#include <string.h>

typedef struct {
  int type;
  int p1;
  int p2;
} RecordedEvent;

static RecordedEvent events[32];
static int event_count = 0;

static void handler(int type, int param1, int param2) {
  if (event_count < 32) {
    events[event_count].type = type;
    events[event_count].p1 = param1;
    events[event_count].p2 = param2;
    event_count++;
  }
}

static void clear_events(void) {
  event_count = 0;
  memset(events, 0, sizeof(events));
}

static unsigned char readback[4 * 4 * 4];
static void read_screen(int w, int h) {
  glReadBuffer(GL_FRONT);
  glFinish();
  memset(readback, 0, sizeof(readback));
  glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, readback);
}

static void check_pixel(int w, int x, int y, int r, int g, int b) {
  unsigned char *p = readback + (y * w + x) * 4;
  if (!(p[0] == r && p[1] == g && p[2] == b)) {
    printf("gl pixel (%d,%d) got (%d,%d,%d) expected (%d,%d,%d)\n",
      x, y, p[0], p[1], p[2], r, g, b);
  }
  CHECK(p[0] == r && p[1] == g && p[2] == b);
}

static void drain_messages(void) {
  MSG msg;
  while (PeekMessage(&msg, NULL, 0, 0, PM_REMOVE)) {
    TranslateMessage(&msg);
    DispatchMessage(&msg);
  }
}

int main(void) {
  // ---- RGB depth 3, scale 2 ----
  unsigned char fb3[2 * 2 * 3] = {
    255, 0, 0,     0, 255, 0,
    0, 0, 255,     255, 255, 255
  };
  zero_open("ZeroWinglTest3", 2, 2, 3, 2);
  CHECK(wnd != 0);
  CHECK(zero_update(fb3, NULL) == 1);
  CHECK(glGetError() == GL_NO_ERROR);
  read_screen(4, 4);
  // OpenGL readback origin is bottom-left; source row 1 is at the bottom.
  check_pixel(4, 0, 0, 0, 0, 255);
  check_pixel(4, 1, 0, 0, 0, 255);
  check_pixel(4, 2, 0, 255, 255, 255);
  check_pixel(4, 2, 1, 255, 255, 255);
  check_pixel(4, 0, 3, 255, 0, 0);
  check_pixel(4, 1, 2, 255, 0, 0);
  check_pixel(4, 2, 3, 0, 255, 0);
  check_pixel(4, 3, 2, 0, 255, 0);
  zero_close();
  CHECK(wnd == 0);

  // ---- RGBA depth 4 ----
  unsigned char fb4[2 * 2 * 4] = {
    255, 0, 0, 255,     0, 255, 0, 128,
    0, 0, 255, 64,      255, 255, 0, 255
  };
  zero_open("ZeroWinglTest4", 2, 2, 4, 1);
  CHECK(zero_update(fb4, NULL) == 1);
  read_screen(2, 2);
  check_pixel(2, 0, 1, 255, 0, 0);
  check_pixel(2, 1, 1, 0, 255, 0);
  check_pixel(2, 0, 0, 0, 0, 255);
  check_pixel(2, 1, 0, 255, 255, 0);
  zero_close();

  // ---- Indexed palette + reuse ----
  unsigned char idx[4] = { 0, 1, 2, 3 };
  unsigned char idx2[4] = { 3, 2, 1, 0 };
  unsigned char pal[256 * 3];
  memset(pal, 0, sizeof(pal));
  pal[0 * 3 + 0] = 255; pal[0 * 3 + 1] = 0;   pal[0 * 3 + 2] = 0;
  pal[1 * 3 + 0] = 0;   pal[1 * 3 + 1] = 255; pal[1 * 3 + 2] = 0;
  pal[2 * 3 + 0] = 0;   pal[2 * 3 + 1] = 0;   pal[2 * 3 + 2] = 255;
  pal[3 * 3 + 0] = 255; pal[3 * 3 + 1] = 255; pal[3 * 3 + 2] = 255;
  zero_open("ZeroWinglTestI", 2, 2, 1, 1);
  CHECK(zero_update(idx, pal) == 1);
  read_screen(2, 2);
  check_pixel(2, 0, 1, 255, 0, 0);
  check_pixel(2, 1, 1, 0, 255, 0);
  check_pixel(2, 0, 0, 0, 0, 255);
  check_pixel(2, 1, 0, 255, 255, 255);
  CHECK(zero_update(idx2, NULL) == 1);
  read_screen(2, 2);
  check_pixel(2, 0, 1, 255, 255, 255);
  check_pixel(2, 1, 1, 0, 0, 255);
  check_pixel(2, 0, 0, 0, 255, 0);
  check_pixel(2, 1, 0, 255, 0, 0);
  zero_close();

  zero_open("ZeroWinglTestI2", 2, 2, 1, 1);
  CHECK(zero_update(idx, NULL) == 0);
  zero_close();

  // ---- Events ----
  zero_open("ZeroWinglTestE", 2, 2, 4, 2);
  drain_messages();
  zero_events(handler);
  clear_events();

  SendMessage(wnd, WM_KEYDOWN, 'A', 0);
  CHECK(event_count == 1 && events[0].type == KEY_DOWN && events[0].p1 == 'A');
  SendMessage(wnd, WM_KEYUP, 'B', 0);
  CHECK(event_count == 2 && events[1].type == KEY_UP && events[1].p1 == 'B');

  SendMessage(wnd, WM_LBUTTONDOWN, MK_SHIFT | MK_CONTROL, MAKELPARAM(10, 6));
  CHECK(event_count == 3 && events[2].type == MOUSE_DOWN &&
        events[2].p1 == MOUSE_LEFT && events[2].p2 == (SHIFT | CONTROL));

  clear_events();
  SendMessage(wnd, WM_MOUSEMOVE, 0, MAKELPARAM(10, 6));
  CHECK(event_count == 2);
  if (event_count == 2) {
    CHECK(events[0].type == MOUSE_ENTER && events[1].type == MOUSE_MOVE &&
          events[1].p1 == 5 && events[1].p2 == 3);
  }
  clear_events();
  SendMessage(wnd, WM_MOUSELEAVE, 0, 0);
  CHECK(event_count == 1 && events[0].type == MOUSE_LEAVE);
  clear_events();
  SendMessage(wnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(320, 240));
  CHECK(event_count == 1 && events[0].type == RESIZE &&
        events[0].p1 == 320 && events[0].p2 == 240);

  clear_events();
  PostMessage(wnd, WM_KEYDOWN, 'C', 0);
  CHECK(zero_update(fb4, NULL) == 1);
  int found = 0;
  for (int i = 0; i < event_count; i++) {
    if (events[i].type == KEY_DOWN && events[i].p1 == 'C') found = 1;
  }
  CHECK(found);
  zero_events(NULL);
  clear_events();
  SendMessage(wnd, WM_KEYDOWN, 'D', 0);
  CHECK(event_count == 0);
  zero_close();

  TEST_SUMMARY("wingl");
}
