#pragma once
// ZERO C++ SDL2 backend - single header, requires SDL2 development libraries.

#ifndef SDL_MAIN_HANDLED
#define SDL_MAIN_HANDLED
#endif

#if defined(__has_include)
#if __has_include(<SDL2/SDL.h>)
#include <SDL2/SDL.h>
#else
#include <SDL.h>
#endif
#else
#include <SDL.h>
#endif

#include <cstring>
#include <vector>

#define MAKE_RGB(r,g,b) (((r)) | ((g)<<8) | ((b)<<16))
#define MAKE_RGBA(r,g,b,a) (((r)) | ((g)<<8) | ((b)<<16) | ((a)<<24))

enum Zero_Event_Types {
  RESIZE = 1,
  KEY_DOWN,
  KEY_UP,
  MOUSE_DOWN,
  MOUSE_UP,
  MOUSE_MOVE,
  MOUSE_ENTER,
  MOUSE_LEAVE
};

enum Zero_Key_Modifiers {
  SHIFT = 1,
  CONTROL = 2,
  ALT = 4,
  SUPER = 8
};

enum Zero_Mouse_Buttons {
  MOUSE_LEFT = 0,
  MOUSE_RIGHT = 1,
  MOUSE_MIDDLE = 2
};

typedef void(*Zero_Handler_Func)(int type, int param1, int param2);

#ifndef SDL_PIXELFORMAT_RGBA32
#define SDL_PIXELFORMAT_RGBA32 SDL_PIXELFORMAT_ABGR8888
#endif

inline void zero_open(const char *title, int w, int h, int d, int s);
inline int zero_update(const void *fb, const void *pal = nullptr);
inline void zero_events(Zero_Handler_Func handler);
inline void zero_close();

namespace zero_sdl_detail {

struct State {
  SDL_Window *window = nullptr;
  SDL_Renderer *renderer = nullptr;
  SDL_Texture *texture = nullptr;
  int width = 1;
  int height = 1;
  int depth = 3;
  int scale = 1;
  std::vector<unsigned char> converted;
  std::vector<unsigned char> palette;
  Zero_Handler_Func handler = nullptr;
};

inline State& state() {
  static State s;
  return s;
}

inline int modifiers(int mod) {
  int out = 0;
  if (mod & KMOD_SHIFT) out |= SHIFT;
  if (mod & KMOD_CTRL) out |= CONTROL;
  if (mod & KMOD_ALT) out |= ALT;
  if (mod & KMOD_GUI) out |= SUPER;
  return out;
}

inline int button(Uint8 b) {
  switch (b) {
    case SDL_BUTTON_LEFT: return MOUSE_LEFT;
    case SDL_BUTTON_RIGHT: return MOUSE_RIGHT;
    case SDL_BUTTON_MIDDLE: return MOUSE_MIDDLE;
    default: return -1;
  }
}

inline void destroy(State& st) {
  if (st.texture) {
    SDL_DestroyTexture(st.texture);
    st.texture = nullptr;
  }
  if (st.renderer) {
    SDL_DestroyRenderer(st.renderer);
    st.renderer = nullptr;
  }
  if (st.window) {
    SDL_DestroyWindow(st.window);
    st.window = nullptr;
  }
  SDL_Quit();
  st.converted.clear();
  st.palette.clear();
}

} // namespace zero_sdl_detail

inline void zero_open(const char *title, int w, int h, int d, int s) {
  auto& st = zero_sdl_detail::state();
  if (st.window) zero_close();

  st.width = w > 0 ? w : 1;
  st.height = h > 0 ? h : 1;
  st.depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
  st.scale = s > 0 ? s : 1;
  st.palette.clear();

  if (SDL_Init(SDL_INIT_VIDEO) != 0) return;
  st.window = SDL_CreateWindow(title,
    SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
    st.width * st.scale, st.height * st.scale, SDL_WINDOW_SHOWN);
  if (!st.window) return;
  st.renderer = SDL_CreateRenderer(st.window, -1, SDL_RENDERER_ACCELERATED);
  if (!st.renderer) st.renderer = SDL_CreateRenderer(st.window, -1, 0);
  if (!st.renderer) return;
  st.texture = SDL_CreateTexture(st.renderer, SDL_PIXELFORMAT_RGBA32,
    SDL_TEXTUREACCESS_STREAMING, st.width, st.height);
  if (!st.texture) return;
  SDL_SetTextureBlendMode(st.texture, SDL_BLENDMODE_NONE);
  st.converted.assign((size_t)st.width * st.height * 4, 0);
}

inline int zero_update(const void *fb, const void *pal) {
  auto& st = zero_sdl_detail::state();
  if (!st.window || !st.renderer || !st.texture || st.converted.empty()) return 0;

  if (pal) {
    st.palette.resize(256 * 3);
    std::memcpy(st.palette.data(), pal, 256 * 3);
  }
  if (st.depth == 1 && st.palette.size() < 256 * 3) return 0;

  const unsigned char *in = (const unsigned char *)fb;
  unsigned char *out = st.converted.data();
  int pixels = st.width * st.height;
  if (st.depth == 1) {
    for (int i = 0; i < pixels; i++) {
      unsigned char idx = in[i];
      out[i * 4 + 0] = st.palette[idx * 3 + 0];
      out[i * 4 + 1] = st.palette[idx * 3 + 1];
      out[i * 4 + 2] = st.palette[idx * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else if (st.depth == 3) {
    for (int i = 0; i < pixels; i++) {
      out[i * 4 + 0] = in[i * 3 + 0];
      out[i * 4 + 1] = in[i * 3 + 1];
      out[i * 4 + 2] = in[i * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else {
    std::memcpy(out, in, (size_t)pixels * 4);
  }

  SDL_UpdateTexture(st.texture, nullptr, st.converted.data(), st.width * 4);
  SDL_RenderClear(st.renderer);
  SDL_Rect dst = { 0, 0, st.width * st.scale, st.height * st.scale };
  SDL_RenderCopy(st.renderer, st.texture, nullptr, &dst);
  SDL_RenderPresent(st.renderer);

  int alive = 1;
  SDL_Event event;
  while (SDL_PollEvent(&event)) {
    switch (event.type) {
      case SDL_QUIT:
        alive = 0;
        break;
      case SDL_KEYDOWN:
      case SDL_KEYUP:
        if (st.handler) {
          st.handler(event.type == SDL_KEYDOWN ? KEY_DOWN : KEY_UP,
            (int)event.key.keysym.sym,
            zero_sdl_detail::modifiers(event.key.keysym.mod));
        }
        break;
      case SDL_MOUSEBUTTONDOWN:
      case SDL_MOUSEBUTTONUP: {
        int b = zero_sdl_detail::button(event.button.button);
        if (st.handler && b >= 0) {
          st.handler(event.type == SDL_MOUSEBUTTONDOWN ? MOUSE_DOWN : MOUSE_UP,
            b, zero_sdl_detail::modifiers(SDL_GetModState()));
        }
        break;
      }
      case SDL_MOUSEMOTION:
        if (st.handler) {
          st.handler(MOUSE_MOVE,
            event.motion.x / st.scale, event.motion.y / st.scale);
        }
        break;
      case SDL_WINDOWEVENT:
        if (!st.handler) break;
        if (event.window.event == SDL_WINDOWEVENT_ENTER) {
          st.handler(MOUSE_ENTER, 0, 0);
        } else if (event.window.event == SDL_WINDOWEVENT_LEAVE) {
          st.handler(MOUSE_LEAVE, 0, 0);
        } else if (event.window.event == SDL_WINDOWEVENT_RESIZED ||
                   event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) {
          st.handler(RESIZE, event.window.data1, event.window.data2);
        }
        break;
      default:
        break;
    }
  }
  return alive;
}

inline void zero_events(Zero_Handler_Func handler) {
  zero_sdl_detail::state().handler = handler;
}

inline void zero_close() {
  auto& st = zero_sdl_detail::state();
  zero_sdl_detail::destroy(st);
  st.handler = nullptr;
}
