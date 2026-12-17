#include "test_util.h"
#include "../../src/cpp/sdl2/zero.hpp"
#include <string.h>

static struct {
  int init_calls, quit_calls;
  int create_window_calls, destroy_window_calls;
  int window_w, window_h;
  int create_renderer_calls, destroy_renderer_calls;
  int renderer_flags;
  int create_texture_calls, destroy_texture_calls;
  Uint32 texture_format;
  int texture_access, texture_w, texture_h;
  int blend_mode;
  int update_calls;
  unsigned char uploaded[4 * 3 * 4];
  int uploaded_pitch;
  int clear_calls, copy_calls, present_calls;
  SDL_Rect copy_dst;
  int poll_calls;
  int mod_state;
  int texture_destroyed, renderer_destroyed, window_destroyed;
} mock;

static SDL_Window window_stub;
static SDL_Renderer renderer_stub;
static SDL_Texture texture_stub;
static SDL_Event queue[32];
static int qhead = 0, qtail = 0;

static void reset_mock(void) {
  memset(&mock, 0, sizeof(mock));
  qhead = qtail = 0;
}

static void push_event(SDL_Event ev) {
  queue[qtail++] = ev;
}

int SDL_Init(Uint32 flags) { (void)flags; mock.init_calls++; return 0; }
void SDL_Quit(void) { mock.quit_calls++; }
SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags) {
  (void)title; (void)x; (void)y; (void)flags;
  mock.create_window_calls++;
  mock.window_w = w;
  mock.window_h = h;
  return &window_stub;
}
void SDL_DestroyWindow(SDL_Window *window) {
  (void)window; mock.destroy_window_calls++; mock.window_destroyed++;
}
SDL_Renderer *SDL_CreateRenderer(SDL_Window *window, int index, Uint32 flags) {
  (void)window; (void)index;
  mock.create_renderer_calls++;
  mock.renderer_flags = (int)flags;
  return &renderer_stub;
}
void SDL_DestroyRenderer(SDL_Renderer *renderer) {
  (void)renderer; mock.destroy_renderer_calls++; mock.renderer_destroyed++;
}
SDL_Texture *SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format, int access, int w, int h) {
  (void)renderer;
  mock.create_texture_calls++;
  mock.texture_format = format;
  mock.texture_access = access;
  mock.texture_w = w;
  mock.texture_h = h;
  return &texture_stub;
}
void SDL_DestroyTexture(SDL_Texture *texture) {
  (void)texture; mock.destroy_texture_calls++; mock.texture_destroyed++;
}
int SDL_SetTextureBlendMode(SDL_Texture *texture, int blendMode) {
  (void)texture; mock.blend_mode = blendMode; return 0;
}
int SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch) {
  (void)texture; (void)rect;
  mock.update_calls++;
  mock.uploaded_pitch = pitch;
  memset(mock.uploaded, 0, sizeof(mock.uploaded));
  int n = pitch * mock.texture_h;
  if (n > (int)sizeof(mock.uploaded)) n = (int)sizeof(mock.uploaded);
  memcpy(mock.uploaded, pixels, n);
  return 0;
}
int SDL_RenderClear(SDL_Renderer *renderer) { (void)renderer; mock.clear_calls++; return 0; }
int SDL_RenderCopy(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *srcrect, const SDL_Rect *dstrect) {
  (void)renderer; (void)texture; (void)srcrect;
  mock.copy_calls++;
  mock.copy_dst = *dstrect;
  return 0;
}
void SDL_RenderPresent(SDL_Renderer *renderer) { (void)renderer; mock.present_calls++; }
int SDL_PollEvent(SDL_Event *event) {
  mock.poll_calls++;
  if (qhead >= qtail) return 0;
  *event = queue[qhead++];
  return 1;
}
int SDL_GetModState(void) { return mock.mod_state; }

typedef struct { int type, p1, p2; } RecordedEvent;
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

int main(void) {
  // ---- RGB rendering test ----
  reset_mock();
  zero_open("SDL test", 2, 2, 3, 2);
  CHECK(mock.init_calls == 1);
  CHECK(mock.window_w == 4 && mock.window_h == 4);
  CHECK(mock.create_renderer_calls == 1);
  CHECK(mock.create_texture_calls == 1);
  CHECK(mock.texture_w == 2 && mock.texture_h == 2);
  CHECK(mock.texture_access == SDL_TEXTUREACCESS_STREAMING);
  CHECK(mock.texture_format == SDL_PIXELFORMAT_RGBA32);
  CHECK(mock.blend_mode == SDL_BLENDMODE_NONE);

  unsigned char fb_rgb[2 * 2 * 3] = {
    255, 0, 0,     0, 255, 0,
    0, 0, 255,     10, 20, 30
  };
  CHECK(zero_update(fb_rgb, NULL) == 1);
  CHECK(mock.update_calls == 1 && mock.uploaded_pitch == 8);
  CHECK(mock.uploaded[0] == 255 && mock.uploaded[1] == 0 && mock.uploaded[2] == 0 && mock.uploaded[3] == 255);
  CHECK(mock.uploaded[4] == 0 && mock.uploaded[5] == 255 && mock.uploaded[6] == 0 && mock.uploaded[7] == 255);
  CHECK(mock.uploaded[8] == 0 && mock.uploaded[9] == 0 && mock.uploaded[10] == 255 && mock.uploaded[11] == 255);
  CHECK(mock.uploaded[12] == 10 && mock.uploaded[13] == 20 && mock.uploaded[14] == 30 && mock.uploaded[15] == 255);
  CHECK(mock.clear_calls == 1 && mock.copy_calls == 1 && mock.present_calls == 1);
  CHECK(mock.copy_dst.x == 0 && mock.copy_dst.y == 0 && mock.copy_dst.w == 4 && mock.copy_dst.h == 4);
  zero_close();
  CHECK(mock.destroy_texture_calls == 1 && mock.destroy_renderer_calls == 1 &&
        mock.destroy_window_calls == 1 && mock.quit_calls == 1);

  // ---- RGBA rendering test ----
  reset_mock();
  zero_open("SDL rgba", 2, 2, 4, 1);
  unsigned char fb_rgba[16] = {
    100, 0, 0, 255,     0, 100, 0, 128,
    0, 0, 100, 64,      10, 20, 30, 200
  };
  CHECK(zero_update(fb_rgba, NULL) == 1);
  CHECK(mock.uploaded[0] == 100 && mock.uploaded[3] == 255);
  CHECK(mock.uploaded[4] == 0 && mock.uploaded[5] == 100 && mock.uploaded[6] == 0 && mock.uploaded[7] == 128);
  zero_close();

  // ---- Indexed rendering + palette reuse ----
  reset_mock();
  zero_open("SDL indexed", 2, 2, 1, 1);
  unsigned char idx[4] = { 0, 1, 2, 3 };
  unsigned char idx2[4] = { 3, 2, 1, 0 };
  unsigned char pal[256 * 3];
  memset(pal, 0, sizeof(pal));
  pal[0 * 3 + 0] = 255; pal[0 * 3 + 1] = 0;   pal[0 * 3 + 2] = 0;
  pal[1 * 3 + 0] = 0;   pal[1 * 3 + 1] = 255; pal[1 * 3 + 2] = 0;
  pal[2 * 3 + 0] = 0;   pal[2 * 3 + 1] = 0;   pal[2 * 3 + 2] = 255;
  pal[3 * 3 + 0] = 10;  pal[3 * 3 + 1] = 20;  pal[3 * 3 + 2] = 30;
  CHECK(zero_update(idx, pal) == 1);
  CHECK(mock.uploaded[0] == 255 && mock.uploaded[1] == 0 && mock.uploaded[2] == 0 && mock.uploaded[3] == 255);
  CHECK(mock.uploaded[12] == 10 && mock.uploaded[13] == 20 && mock.uploaded[14] == 30 && mock.uploaded[15] == 255);
  CHECK(zero_update(idx2, NULL) == 1);
  CHECK(mock.uploaded[0] == 10 && mock.uploaded[1] == 20 && mock.uploaded[2] == 30);
  CHECK(mock.uploaded[12] == 255 && mock.uploaded[13] == 0 && mock.uploaded[14] == 0);
  zero_close();

  reset_mock();
  zero_open("SDL indexed guard", 2, 2, 1, 1);
  CHECK(zero_update(idx, NULL) == 0);
  CHECK(mock.update_calls == 0 && mock.present_calls == 0);
  zero_close();

  // ---- Events ----
  reset_mock();
  zero_open("SDL events", 2, 2, 4, 2);
  event_count = 0;
  zero_events(handler);

  SDL_Event ev;
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = 97; ev.key.keysym.mod = KMOD_SHIFT | KMOD_CTRL;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_KEYUP; ev.key.keysym.sym = 98; ev.key.keysym.mod = KMOD_ALT | KMOD_GUI;
  push_event(ev);
  mock.mod_state = KMOD_CTRL;
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_MOUSEBUTTONDOWN; ev.button.button = SDL_BUTTON_LEFT;
  push_event(ev);
  CHECK(zero_update(fb_rgba, NULL) == 1);
  CHECK(event_count == 3);
  if (event_count == 3) {
    CHECK(events[0].type == KEY_DOWN && events[0].p1 == 97 && events[0].p2 == (SHIFT | CONTROL));
    CHECK(events[1].type == KEY_UP && events[1].p1 == 98 && events[1].p2 == (ALT | SUPER));
    CHECK(events[2].type == MOUSE_DOWN && events[2].p1 == MOUSE_LEFT && events[2].p2 == CONTROL);
  }

  event_count = 0;
  mock.mod_state = 0;
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_MOUSEBUTTONUP; ev.button.button = SDL_BUTTON_RIGHT;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_MOUSEBUTTONDOWN; ev.button.button = SDL_BUTTON_MIDDLE;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_MOUSEMOTION; ev.motion.x = 10; ev.motion.y = 6;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_WINDOWEVENT; ev.window.event = SDL_WINDOWEVENT_ENTER;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_WINDOWEVENT; ev.window.event = SDL_WINDOWEVENT_LEAVE;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_WINDOWEVENT; ev.window.event = SDL_WINDOWEVENT_RESIZED;
  ev.window.data1 = 320; ev.window.data2 = 240;
  push_event(ev);

  CHECK(zero_update(fb_rgba, NULL) == 1);
  CHECK(event_count == 6);
  if (event_count == 6) {
    CHECK(events[0].type == MOUSE_UP && events[0].p1 == MOUSE_RIGHT && events[0].p2 == 0);
    CHECK(events[1].type == MOUSE_DOWN && events[1].p1 == MOUSE_MIDDLE && events[1].p2 == 0);
    CHECK(events[2].type == MOUSE_MOVE && events[2].p1 == 5 && events[2].p2 == 3);
    CHECK(events[3].type == MOUSE_ENTER && events[3].p1 == 0 && events[3].p2 == 0);
    CHECK(events[4].type == MOUSE_LEAVE && events[4].p1 == 0 && events[4].p2 == 0);
    CHECK(events[5].type == RESIZE && events[5].p1 == 320 && events[5].p2 == 240);
  }

  event_count = 0;
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_QUIT;
  push_event(ev);
  CHECK(zero_update(fb_rgba, NULL) == 0);
  zero_events(NULL);
  event_count = 0;
  memset(&ev, 0, sizeof(ev));
  ev.type = SDL_KEYDOWN; ev.key.keysym.sym = 120;
  push_event(ev);
  CHECK(zero_update(fb_rgba, NULL) == 1);
  CHECK(event_count == 0);
  zero_close();

  TEST_SUMMARY("sdl2");
}
