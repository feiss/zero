// ZERO Objective-C SDL2 backend - single file, requires SDL2 development libraries.

typedef void(*Zero_Handler_Func)(int type, int param1, int param2);

void zero_open(char *title, int w, int h, int d, int s);
int zero_update(void *fb, void *pal);
void zero_close(void);
void zero_events(Zero_Handler_Func handler);

#define MAKE_RGB(r,g,b) (((r)) | ((g)<<8) | ((b)<<16))
#define MAKE_RGBA(r,g,b,a) (((r)) | ((g)<<8) | ((b)<<16) | ((a)<<24))

enum {
  RESIZE = 1,
  KEY_DOWN,
  KEY_UP,
  MOUSE_DOWN,
  MOUSE_UP,
  MOUSE_MOVE,
  MOUSE_ENTER,
  MOUSE_LEAVE
} Zero_Event_Types;

enum {
  SHIFT = 1,
  CONTROL = 2,
  ALT = 4,
  SUPER = 8
} Zero_Key_Modifier;

enum {
  MOUSE_LEFT = 0,
  MOUSE_RIGHT,
  MOUSE_MIDDLE
} Zero_Mouse_Button;

// IMPLEMENTATION

#if defined(__has_include)
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#else
#include <SDL.h>
#endif

#include <stdlib.h>
#include <string.h>

#ifndef SDL_PIXELFORMAT_RGBA32
#define SDL_PIXELFORMAT_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif

static SDL_Window *zero_window = 0;
static SDL_Renderer *zero_renderer = 0;
static SDL_Texture *zero_texture = 0;
static int width, height, depth, scale;
static void *active_pal = 0;
static unsigned char *converted_fb = 0;
static Zero_Handler_Func __event_handler = 0;

static int zero_sdl_modifiers(int mod)
{
  int mods = 0;
  if (mod & KMOD_SHIFT) mods |= SHIFT;
  if (mod & KMOD_CTRL) mods |= CONTROL;
  if (mod & KMOD_ALT) mods |= ALT;
  if (mod & KMOD_GUI) mods |= SUPER;
  return mods;
}

static int zero_sdl_button(Uint8 button)
{
  switch (button) {
    case SDL_BUTTON_LEFT: return MOUSE_LEFT;
    case SDL_BUTTON_RIGHT: return MOUSE_RIGHT;
    case SDL_BUTTON_MIDDLE: return MOUSE_MIDDLE;
    default: return -1;
  }
}

void zero_open(char *title, int w, int h, int d, int s)
{
  if (zero_window) zero_close();

  width = w;
  height = h;
  depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
  scale = s > 0 ? s : 1;
  active_pal = 0;

  if (SDL_Init(SDL_INIT_VIDEO) != 0) return;

  zero_window = SDL_CreateWindow(title,
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    width * scale, height * scale, SDL_WINDOW_SHOWN);
  if (!zero_window) return;

  zero_renderer = SDL_CreateRenderer(zero_window, -1, SDL_RENDERER_ACCELERATED);
  if (!zero_renderer) zero_renderer = SDL_CreateRenderer(zero_window, -1, 0);
  if (!zero_renderer) return;

  zero_texture = SDL_CreateTexture(zero_renderer, SDL_PIXELFORMAT_RGBA32,
    SDL_TEXTUREACCESS_STREAMING, width, height);
  if (!zero_texture) return;

  SDL_SetTextureBlendMode(zero_texture, SDL_BLENDMODE_NONE);
  converted_fb = (unsigned char *)malloc(width * height * 4);
}

int zero_update(void *fb, void *pal)
{
  if (!zero_window || !zero_renderer || !zero_texture || !converted_fb) return 0;

  active_pal = pal ? pal : active_pal;
  unsigned char *in = (unsigned char *)fb;
  unsigned char *out = converted_fb;
  int pixels = width * height;

  if (depth == 1) {
    if (!active_pal) return 0;
    unsigned char *palette = (unsigned char *)active_pal;
    for (int i = 0; i < pixels; i++) {
      unsigned char idx = in[i];
      out[i * 4 + 0] = palette[idx * 3 + 0];
      out[i * 4 + 1] = palette[idx * 3 + 1];
      out[i * 4 + 2] = palette[idx * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else if (depth == 3) {
    for (int i = 0; i < pixels; i++) {
      out[i * 4 + 0] = in[i * 3 + 0];
      out[i * 4 + 1] = in[i * 3 + 1];
      out[i * 4 + 2] = in[i * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else {
    for (int i = 0; i < pixels; i++) {
      out[i * 4 + 0] = in[i * 4 + 0];
      out[i * 4 + 1] = in[i * 4 + 1];
      out[i * 4 + 2] = in[i * 4 + 2];
      out[i * 4 + 3] = in[i * 4 + 3];
    }
  }

  SDL_UpdateTexture(zero_texture, NULL, converted_fb, width * 4);
  SDL_RenderClear(zero_renderer);
  SDL_Rect dst;
  dst.x = 0;
  dst.y = 0;
  dst.w = width * scale;
  dst.h = height * scale;
  SDL_RenderCopy(zero_renderer, zero_texture, NULL, &dst);
  SDL_RenderPresent(zero_renderer);

  int alive = 1;
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
      case SDL_QUIT:
        alive = 0;
        break;
      case SDL_KEYDOWN:
      case SDL_KEYUP:
        if (__event_handler) {
          __event_handler(event.type == SDL_KEYDOWN ? KEY_DOWN : KEY_UP,
            (int)event.key.keysym.sym,
            zero_sdl_modifiers(event.key.keysym.mod));
        }
        break;
      case SDL_MOUSEBUTTONDOWN:
      case SDL_MOUSEBUTTONUP: {
        int button = zero_sdl_button(event.button.button);
        if (__event_handler && button >= 0) {
          __event_handler(event.type == SDL_MOUSEBUTTONDOWN ? MOUSE_DOWN : MOUSE_UP,
            button, zero_sdl_modifiers(SDL_GetModState()));
        }
        break;
      }
      case SDL_MOUSEMOTION:
        if (__event_handler) {
          __event_handler(MOUSE_MOVE,
            event.motion.x / scale, event.motion.y / scale);
        }
        break;
      case SDL_WINDOWEVENT:
        if (!__event_handler) break;
        if (event.window.event == SDL_WINDOWEVENT_ENTER) {
          __event_handler(MOUSE_ENTER, 0, 0);
        } else if (event.window.event == SDL_WINDOWEVENT_LEAVE) {
          __event_handler(MOUSE_LEAVE, 0, 0);
        } else if (event.window.event == SDL_WINDOWEVENT_RESIZED ||
                   event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
          __event_handler(RESIZE, event.window.data1, event.window.data2);
        }
        break;
      default:
        break;
    }
  }
  return alive;
}

void zero_events(Zero_Handler_Func handler)
{
  __event_handler = handler;
}

void zero_close(void)
{
  if (zero_texture) {
    SDL_DestroyTexture(zero_texture);
    zero_texture = 0;
  }
  if (zero_renderer) {
    SDL_DestroyRenderer(zero_renderer);
    zero_renderer = 0;
  }
  if (zero_window) {
    SDL_DestroyWindow(zero_window);
    zero_window = 0;
  }
  SDL_Quit();
  if (converted_fb) {
    free(converted_fb);
    converted_fb = 0;
  }
  active_pal = 0;
}
