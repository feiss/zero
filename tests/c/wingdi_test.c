#include "test_util.h"
#include "../../src/c/wingdi/zero.h"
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

static int has_event(int type, int p1) {
  for (int i = 0; i < event_count; i++) {
    if (events[i].type == type && events[i].p1 == p1) return 1;
  }
  return 0;
}

#define CHECK_PIXEL(x, y, r, g, b) do { \
  COLORREF _c = GetPixel(hdc, (x), (y)); \
  COLORREF _e = RGB((r), (g), (b)); \
  if (_c != _e) printf("pixel (%d,%d) got %06lx expected %06lx\n", (x), (y), (unsigned long)_c, (unsigned long)_e); \
  CHECK(_c == _e); \
} while (0)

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
  zero_open("ZeroWingdiTest3", 2, 2, 3, 2);
  CHECK(wnd != 0);
  CHECK(zero_update(fb3, NULL) == 1);
  GdiFlush();
  CHECK_PIXEL(0, 0, 255, 0, 0);
  CHECK_PIXEL(1, 1, 255, 0, 0);
  CHECK_PIXEL(2, 0, 0, 255, 0);
  CHECK_PIXEL(3, 1, 0, 255, 0);
  CHECK_PIXEL(0, 2, 0, 0, 255);
  CHECK_PIXEL(1, 3, 0, 0, 255);
  CHECK_PIXEL(2, 2, 255, 255, 255);
  CHECK_PIXEL(3, 3, 255, 255, 255);
  zero_close();
  CHECK(wnd == 0);

  // ---- RGBA depth 4 ----
  unsigned char fb4[2 * 2 * 4] = {
    255, 0, 0, 255,     0, 255, 0, 128,
    0, 0, 255, 64,      255, 255, 0, 255
  };
  zero_open("ZeroWingdiTest4", 2, 2, 4, 1);
  CHECK(zero_update(fb4, NULL) == 1);
  GdiFlush();
  CHECK_PIXEL(0, 0, 255, 0, 0);
  CHECK_PIXEL(1, 0, 0, 255, 0);
  CHECK_PIXEL(0, 1, 0, 0, 255);
  CHECK_PIXEL(1, 1, 255, 255, 0);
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
  zero_open("ZeroWingdiTestI", 2, 2, 1, 1);
  CHECK(zero_update(idx, pal) == 1);
  GdiFlush();
  CHECK_PIXEL(0, 0, 255, 0, 0);
  CHECK_PIXEL(1, 0, 0, 255, 0);
  CHECK_PIXEL(0, 1, 0, 0, 255);
  CHECK_PIXEL(1, 1, 255, 255, 255);
  CHECK(zero_update(idx2, NULL) == 1);
  GdiFlush();
  CHECK_PIXEL(0, 0, 255, 255, 255);
  CHECK_PIXEL(1, 0, 0, 0, 255);
  CHECK_PIXEL(0, 1, 0, 255, 0);
  CHECK_PIXEL(1, 1, 255, 0, 0);
  zero_close();

  zero_open("ZeroWingdiTestI2", 2, 2, 1, 1);
  CHECK(zero_update(idx, NULL) == 0);
  zero_close();

  // ---- Events ----
  zero_open("ZeroWingdiTestE", 2, 2, 4, 2);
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
  SendMessage(wnd, WM_MOUSEMOVE, MK_SHIFT, MAKELPARAM(10, 6));
  CHECK(event_count == 2);
  if (event_count == 2) {
    CHECK(events[0].type == MOUSE_ENTER && events[0].p1 == 0 && events[0].p2 == 0);
    CHECK(events[1].type == MOUSE_MOVE && events[1].p1 == 5 && events[1].p2 == 3);
  }
  clear_events();
  SendMessage(wnd, WM_MOUSEMOVE, 0, MAKELPARAM(4, 2));
  CHECK(event_count == 1 && events[0].type == MOUSE_MOVE &&
        events[0].p1 == 2 && events[0].p2 == 1);
  clear_events();
  SendMessage(wnd, WM_MOUSELEAVE, 0, 0);
  CHECK(event_count == 1 && events[0].type == MOUSE_LEAVE);

  clear_events();
  SendMessage(wnd, WM_RBUTTONDOWN, MK_CONTROL, MAKELPARAM(0, 0));
  CHECK(event_count == 1 && events[0].type == MOUSE_DOWN &&
        events[0].p1 == MOUSE_RIGHT && events[0].p2 == CONTROL);
  SendMessage(wnd, WM_RBUTTONUP, 0, MAKELPARAM(0, 0));
  CHECK(event_count == 2 && events[1].type == MOUSE_UP && events[1].p1 == MOUSE_RIGHT);
  SendMessage(wnd, WM_MBUTTONDOWN, 0, MAKELPARAM(0, 0));
  CHECK(event_count == 3 && events[2].type == MOUSE_DOWN && events[2].p1 == MOUSE_MIDDLE);
  SendMessage(wnd, WM_MBUTTONUP, 0, MAKELPARAM(0, 0));
  CHECK(event_count == 4 && events[3].type == MOUSE_UP && events[3].p1 == MOUSE_MIDDLE);

  clear_events();
  SendMessage(wnd, WM_SIZE, SIZE_RESTORED, MAKELPARAM(320, 240));
  CHECK(event_count == 1 && events[0].type == RESIZE &&
        events[0].p1 == 320 && events[0].p2 == 240);

  // Events posted to the queue are dispatched by zero_update.
  clear_events();
  PostMessage(wnd, WM_KEYDOWN, 'C', 0);
  CHECK(zero_update(fb4, NULL) == 1);
  CHECK(has_event(KEY_DOWN, 'C'));

  zero_events(NULL);
  clear_events();
  SendMessage(wnd, WM_KEYDOWN, 'D', 0);
  CHECK(event_count == 0);
  zero_close();
  CHECK(wnd == 0);

  TEST_SUMMARY("wingdi");
}
