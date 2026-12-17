// Minimal mock SDL2 implementation for tests (matches real SDL2 ABI).
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

#ifdef _WIN32
#define EXPORT __declspec(dllexport)
#else
#define EXPORT
#endif

typedef uint8_t Uint8;
typedef uint16_t Uint16;
typedef uint32_t Uint32;
typedef int32_t Sint32;

typedef struct SDL_Rect { int x, y, w, h; } SDL_Rect;

typedef struct SDL_Keysym {
  int scancode;
  int sym;
  Uint16 mod;
  Uint32 unused;
} SDL_Keysym;

typedef union SDL_Event {
  Uint32 type;
  struct {
    Uint32 type, timestamp, windowID;
    Uint8 state, repeat, padding2, padding3;
    SDL_Keysym keysym;
  } key;
  struct {
    Uint32 type, timestamp, windowID, which;
    Uint8 button, state, clicks, padding1;
    Sint32 x, y;
  } button;
  struct {
    Uint32 type, timestamp, windowID, which, state;
    Sint32 x, y, xrel, yrel;
  } motion;
  struct {
    Uint32 type, timestamp, windowID;
    Uint8 event, padding1, padding2, padding3;
    Sint32 data1, data2;
  } window;
  Uint8 padding[56];
} SDL_Event;

static int dummy_window[4];
static int dummy_renderer[4];
static int dummy_texture[4];

static int init_calls, quit_calls;
static int create_window_calls, destroy_window_calls, window_w, window_h;
static int create_renderer_calls, destroy_renderer_calls;
static int create_texture_calls, destroy_texture_calls;
static Uint32 texture_format;
static int texture_access, texture_w, texture_h;
static int blend_mode;
static int update_calls, update_pitch;
static unsigned char uploaded[4096];
static int clear_calls, copy_calls, present_calls;
static SDL_Rect copy_dst;
static int mod_state;
static SDL_Event events[64];
static int qhead, qtail;

EXPORT int SDL_Init(Uint32 flags) { (void)flags; init_calls++; return 0; }
EXPORT void SDL_Quit(void) { quit_calls++; }
EXPORT void *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags) {
  (void)title; (void)x; (void)y; (void)flags;
  create_window_calls++; window_w = w; window_h = h;
  return &dummy_window;
}
EXPORT void SDL_DestroyWindow(void *window) { (void)window; destroy_window_calls++; }
EXPORT void *SDL_CreateRenderer(void *window, int index, Uint32 flags) {
  (void)window; (void)index; (void)flags;
  create_renderer_calls++;
  return &dummy_renderer;
}
EXPORT void SDL_DestroyRenderer(void *renderer) { (void)renderer; destroy_renderer_calls++; }
EXPORT void *SDL_CreateTexture(void *renderer, Uint32 format, int access, int w, int h) {
  (void)renderer;
  create_texture_calls++; texture_format = format; texture_access = access;
  texture_w = w; texture_h = h;
  return &dummy_texture;
}
EXPORT void SDL_DestroyTexture(void *texture) { (void)texture; destroy_texture_calls++; }
EXPORT int SDL_SetTextureBlendMode(void *texture, int mode) {
  (void)texture; blend_mode = mode; return 0;
}
EXPORT int SDL_UpdateTexture(void *texture, const SDL_Rect *rect, const void *pixels, int pitch) {
  (void)texture; (void)rect;
  update_calls++; update_pitch = pitch;
  memset(uploaded, 0, sizeof(uploaded));
  int n = pitch * texture_h;
  if (n > (int)sizeof(uploaded)) n = (int)sizeof(uploaded);
  if (pixels && n > 0) memcpy(uploaded, pixels, (size_t)n);
  return 0;
}
EXPORT int SDL_RenderClear(void *renderer) { (void)renderer; clear_calls++; return 0; }
EXPORT int SDL_RenderCopy(void *renderer, void *texture, const SDL_Rect *src, const SDL_Rect *dst) {
  (void)renderer; (void)texture; (void)src;
  copy_calls++; if (dst) copy_dst = *dst;
  return 0;
}
EXPORT void SDL_RenderPresent(void *renderer) { (void)renderer; present_calls++; }
EXPORT int SDL_PollEvent(SDL_Event *event) {
  if (qhead >= qtail) return 0;
  if (event) *event = events[qhead++];
  return 1;
}
EXPORT int SDL_GetModState(void) { return mod_state; }

// ---- test helpers ----
EXPORT void mock_reset(void) {
  init_calls = quit_calls = 0;
  create_window_calls = destroy_window_calls = window_w = window_h = 0;
  create_renderer_calls = destroy_renderer_calls = 0;
  create_texture_calls = destroy_texture_calls = 0;
  texture_format = 0; texture_access = texture_w = texture_h = 0;
  blend_mode = 0; update_calls = update_pitch = 0;
  memset(uploaded, 0, sizeof(uploaded));
  clear_calls = copy_calls = present_calls = 0;
  memset(&copy_dst, 0, sizeof(copy_dst));
  mod_state = 0;
  qhead = qtail = 0;
}

EXPORT void mock_push_key(Uint32 type, int sym, int mod) {
  SDL_Event e; memset(&e, 0, sizeof(e));
  e.type = type; e.key.keysym.sym = sym; e.key.keysym.mod = (Uint16)mod;
  if (qtail < 64) events[qtail++] = e;
}
EXPORT void mock_push_button(Uint32 type, int button) {
  SDL_Event e; memset(&e, 0, sizeof(e));
  e.type = type; e.button.button = (Uint8)button;
  if (qtail < 64) events[qtail++] = e;
}
EXPORT void mock_push_motion(int x, int y) {
  SDL_Event e; memset(&e, 0, sizeof(e));
  e.type = 0x400; e.motion.x = x; e.motion.y = y;
  if (qtail < 64) events[qtail++] = e;
}
EXPORT void mock_push_window(int event, int data1, int data2) {
  SDL_Event e; memset(&e, 0, sizeof(e));
  e.type = 0x200; e.window.event = (Uint8)event; e.window.data1 = data1; e.window.data2 = data2;
  if (qtail < 64) events[qtail++] = e;
}
EXPORT void mock_push_quit(void) {
  SDL_Event e; memset(&e, 0, sizeof(e));
  e.type = 0x100;
  if (qtail < 64) events[qtail++] = e;
}
EXPORT void mock_set_mod_state(int state) { mod_state = state; }
EXPORT void mock_get_uploaded(unsigned char *out) { memcpy(out, uploaded, sizeof(uploaded)); }
EXPORT int mock_get_update_pitch(void) { return update_pitch; }
EXPORT void mock_get_dst_rect(int *out) {
  out[0] = copy_dst.x; out[1] = copy_dst.y; out[2] = copy_dst.w; out[3] = copy_dst.h;
}
EXPORT void mock_get_int_state(int *out) {
  // 0 init, 1 quit, 2 window_calls, 3 destroy_window, 4 win_w, 5 win_h,
  // 6 create_renderer, 7 destroy_renderer, 8 create_texture, 9 destroy_texture,
  // 10 texture_format, 11 texture_access, 12 texture_w, 13 texture_h,
  // 14 blend_mode, 15 update_calls, 16 clear, 17 copy, 18 present
  out[0] = init_calls; out[1] = quit_calls;
  out[2] = create_window_calls; out[3] = destroy_window_calls;
  out[4] = window_w; out[5] = window_h;
  out[6] = create_renderer_calls; out[7] = destroy_renderer_calls;
  out[8] = create_texture_calls; out[9] = destroy_texture_calls;
  out[10] = (int)texture_format; out[11] = texture_access;
  out[12] = texture_w; out[13] = texture_h; out[14] = blend_mode;
  out[15] = update_calls; out[16] = clear_calls;
  out[17] = copy_calls; out[18] = present_calls;
}
