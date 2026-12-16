#ifndef MOCK_SDL2_SDL_H
#define MOCK_SDL2_SDL_H

typedef unsigned char Uint8;
typedef unsigned short Uint16;
typedef unsigned int Uint32;
typedef int Sint32;

typedef struct SDL_Window { int dummy; } SDL_Window;
typedef struct SDL_Renderer { int dummy; } SDL_Renderer;
typedef struct SDL_Texture { int dummy; } SDL_Texture;

typedef struct { int x, y, w, h; } SDL_Rect;
typedef struct { int sym; int mod; } SDL_Keysym;

typedef struct SDL_Event {
  Uint32 type;
  struct { SDL_Keysym keysym; } key;
  struct { Uint8 button; } button;
  struct { Sint32 x, y; } motion;
  struct { Uint8 event; Sint32 data1, data2; } window;
} SDL_Event;

#define SDL_INIT_VIDEO 0x20
#define SDL_WINDOWPOS_CENTERED 0x2FFF0000
#define SDL_WINDOW_SHOWN 0x4
#define SDL_RENDERER_ACCELERATED 0x2
#define SDL_TEXTUREACCESS_STREAMING 1
#define SDL_PIXELFORMAT_RGBA32 1
#define SDL_PIXELFORMAT_ABGR8888 2
#define SDL_BLENDMODE_NONE 0

#define SDL_QUIT 0x100
#define SDL_WINDOWEVENT 0x200
#define SDL_KEYDOWN 0x300
#define SDL_KEYUP 0x301
#define SDL_MOUSEMOTION 0x400
#define SDL_MOUSEBUTTONDOWN 0x401
#define SDL_MOUSEBUTTONUP 0x402

#define SDL_WINDOWEVENT_ENTER 1
#define SDL_WINDOWEVENT_LEAVE 2
#define SDL_WINDOWEVENT_RESIZED 3
#define SDL_WINDOWEVENT_SIZE_CHANGED 4

#define SDL_BUTTON_LEFT 1
#define SDL_BUTTON_MIDDLE 2
#define SDL_BUTTON_RIGHT 3

#define KMOD_SHIFT 0x0003
#define KMOD_CTRL 0x00C0
#define KMOD_ALT 0x0300
#define KMOD_GUI 0x0C00

int SDL_Init(Uint32 flags);
void SDL_Quit(void);
SDL_Window *SDL_CreateWindow(const char *title, int x, int y, int w, int h, Uint32 flags);
void SDL_DestroyWindow(SDL_Window *window);
SDL_Renderer *SDL_CreateRenderer(SDL_Window *window, int index, Uint32 flags);
void SDL_DestroyRenderer(SDL_Renderer *renderer);
SDL_Texture *SDL_CreateTexture(SDL_Renderer *renderer, Uint32 format, int access, int w, int h);
void SDL_DestroyTexture(SDL_Texture *texture);
int SDL_SetTextureBlendMode(SDL_Texture *texture, int blendMode);
int SDL_UpdateTexture(SDL_Texture *texture, const SDL_Rect *rect, const void *pixels, int pitch);
int SDL_RenderClear(SDL_Renderer *renderer);
int SDL_RenderCopy(SDL_Renderer *renderer, SDL_Texture *texture, const SDL_Rect *srcrect, const SDL_Rect *dstrect);
void SDL_RenderPresent(SDL_Renderer *renderer);
int SDL_PollEvent(SDL_Event *event);
int SDL_GetModState(void);

#endif
