#pragma once
// Windows OpenGL 1.1 implementation (WGL, no external dependencies)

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
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <GL/gl.h>
#include <stdlib.h>
#include <string.h>

#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE 0x812F
#endif

static HDC hdc;
static int width, height, depth, scale;
static HWND wnd;
static WNDCLASS wc;
static HGLRC hrc;
static GLuint gl_texture;
static void *active_pal = 0;
static unsigned char *converted_fb = 0;
static Zero_Handler_Func __event_handler = 0;
static int mouse_inside = 0;

static int zero_modifiers(WPARAM wParam, int is_mouse)
{
  int mods = 0;
  if (is_mouse) {
    if (wParam & MK_SHIFT) mods |= SHIFT;
    if (wParam & MK_CONTROL) mods |= CONTROL;
  } else {
    if (GetKeyState(VK_SHIFT) & 0x8000) mods |= SHIFT;
    if (GetKeyState(VK_CONTROL) & 0x8000) mods |= CONTROL;
  }
  if (GetKeyState(VK_MENU) & 0x8000) mods |= ALT;
  if ((GetKeyState(VK_LWIN) | GetKeyState(VK_RWIN)) & 0x8000) mods |= SUPER;
  return mods;
}

static void zero_mouse_event(int type, int button, WPARAM wParam)
{
  if (__event_handler) {
    __event_handler(type, button, zero_modifiers(wParam, 1));
  }
}

static LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
  int result = 0;
  switch (message)
  {
    case WM_PAINT:
      ValidateRect(hWnd, NULL);
      break;
    case WM_KEYDOWN:
    case WM_KEYUP:
      if (__event_handler) {
        __event_handler(message == WM_KEYDOWN ? KEY_DOWN : KEY_UP,
          (int)wParam, zero_modifiers(0, 0));
      }
      break;
    case WM_LBUTTONDOWN:
      zero_mouse_event(MOUSE_DOWN, MOUSE_LEFT, wParam);
      break;
    case WM_LBUTTONUP:
      zero_mouse_event(MOUSE_UP, MOUSE_LEFT, wParam);
      break;
    case WM_RBUTTONDOWN:
      zero_mouse_event(MOUSE_DOWN, MOUSE_RIGHT, wParam);
      break;
    case WM_RBUTTONUP:
      zero_mouse_event(MOUSE_UP, MOUSE_RIGHT, wParam);
      break;
    case WM_MBUTTONDOWN:
      zero_mouse_event(MOUSE_DOWN, MOUSE_MIDDLE, wParam);
      break;
    case WM_MBUTTONUP:
      zero_mouse_event(MOUSE_UP, MOUSE_MIDDLE, wParam);
      break;
    case WM_MOUSEMOVE:
      if (__event_handler) {
        if (!mouse_inside) {
          mouse_inside = 1;
          __event_handler(MOUSE_ENTER, 0, 0);
        }
        TRACKMOUSEEVENT tme;
        tme.cbSize = sizeof(tme);
        tme.dwFlags = TME_LEAVE;
        tme.hwndTrack = hWnd;
        tme.dwHoverTime = HOVER_DEFAULT;
        TrackMouseEvent(&tme);
        int s = scale > 0 ? scale : 1;
        int x = (short)LOWORD(lParam) / s;
        int y = (short)HIWORD(lParam) / s;
        __event_handler(MOUSE_MOVE, x, y);
      }
      break;
    case WM_MOUSELEAVE:
      if (__event_handler && mouse_inside) {
        mouse_inside = 0;
        __event_handler(MOUSE_LEAVE, 0, 0);
      }
      break;
    case WM_SIZE:
      if (__event_handler && wParam != SIZE_MINIMIZED) {
        __event_handler(RESIZE, LOWORD(lParam), HIWORD(lParam));
      }
      break;
    case WM_CLOSE:
      zero_close();
      ExitProcess(0);
      break;
    default:
      result = DefWindowProc(hWnd, message, wParam, lParam);
      break;
  }
  return result;
}

void zero_open(char *title, int w, int h, int d, int s)
{
  RECT rect;
  if (wnd) zero_close();

  width = w;
  height = h;
  depth = d == 1 ? 1 : (d == 3 ? 3 : 4);
  scale = s > 0 ? s : 1;
  active_pal = 0;
  mouse_inside = 0;

  wc.style = CS_OWNDC | CS_VREDRAW | CS_HREDRAW;
  wc.lpfnWndProc = WndProc;
  wc.cbClsExtra = 0;
  wc.cbWndExtra = 0;
  wc.hInstance = 0;
  wc.hIcon = NULL;
  wc.hCursor = LoadCursor(0, IDC_ARROW);
  wc.hbrBackground = NULL;
  wc.lpszMenuName = NULL;
  wc.lpszClassName = title;
  RegisterClass(&wc);

  rect.left = 0;
  rect.top = 0;
  rect.right = width * scale;
  rect.bottom = height * scale;
  AdjustWindowRect(&rect, WS_POPUP|WS_SYSMENU|WS_CAPTION, 0);
  rect.right -= rect.left;
  rect.bottom -= rect.top;

  int posx = (GetSystemMetrics(SM_CXSCREEN) - rect.right) >> 1;
  int posy = (GetSystemMetrics(SM_CYSCREEN) - rect.bottom) >> 1;

  wnd = CreateWindowEx(0, title, title,
    WS_OVERLAPPEDWINDOW & ~WS_MAXIMIZEBOX & ~WS_THICKFRAME,
    posx, posy, rect.right, rect.bottom, 0, 0, 0, 0);
  ShowWindow(wnd, SW_NORMAL);
  hdc = GetDC(wnd);

  PIXELFORMATDESCRIPTOR pfd;
  memset(&pfd, 0, sizeof(pfd));
  pfd.nSize = sizeof(pfd);
  pfd.nVersion = 1;
  pfd.dwFlags = PFD_DRAW_TO_WINDOW | PFD_SUPPORT_OPENGL | PFD_DOUBLEBUFFER;
  pfd.iPixelType = PFD_TYPE_RGBA;
  pfd.cColorBits = 32;
  pfd.cDepthBits = 16;
  int format = ChoosePixelFormat(hdc, &pfd);
  SetPixelFormat(hdc, format, &pfd);
  hrc = wglCreateContext(hdc);
  wglMakeCurrent(hdc, hrc);

  glPixelStorei(GL_UNPACK_ALIGNMENT, 1);
  glGenTextures(1, &gl_texture);
  glBindTexture(GL_TEXTURE_2D, gl_texture);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  glDisable(GL_DEPTH_TEST);

  converted_fb = (unsigned char *)malloc(width * height * 4);
}

int zero_update(void *fb, void *pal)
{
  MSG message;
  if (!wnd || !converted_fb) return 0;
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

  glViewport(0, 0, width * scale, height * scale);
  glMatrixMode(GL_PROJECTION);
  glLoadIdentity();
  glOrtho(0.0, 1.0, 0.0, 1.0, -1.0, 1.0);
  glMatrixMode(GL_MODELVIEW);
  glLoadIdentity();
  glClear(GL_COLOR_BUFFER_BIT);
  glEnable(GL_TEXTURE_2D);
  glBindTexture(GL_TEXTURE_2D, gl_texture);
  glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0,
    GL_RGBA, GL_UNSIGNED_BYTE, converted_fb);

  glBegin(GL_TRIANGLE_STRIP);
  glTexCoord2f(0.0f, 0.0f); glVertex2f(0.0f, 1.0f);
  glTexCoord2f(1.0f, 0.0f); glVertex2f(1.0f, 1.0f);
  glTexCoord2f(0.0f, 1.0f); glVertex2f(0.0f, 0.0f);
  glTexCoord2f(1.0f, 1.0f); glVertex2f(1.0f, 0.0f);
  glEnd();
  glFinish();
  SwapBuffers(hdc);

  while (PeekMessage(&message, wnd, 0, 0, PM_REMOVE))
  {
    TranslateMessage(&message);
    DispatchMessage(&message);
  }
  Sleep(0);
  return 1;
}

void zero_events(Zero_Handler_Func handler)
{
  __event_handler = handler;
}

void zero_close(void)
{
  if (hrc) {
    if (gl_texture) {
      glDeleteTextures(1, &gl_texture);
      gl_texture = 0;
    }
    wglMakeCurrent(NULL, NULL);
    wglDeleteContext(hrc);
    hrc = 0;
  }
  if (wnd) {
    if (hdc) {
      ReleaseDC(wnd, hdc);
      hdc = 0;
    }
    DestroyWindow(wnd);
    wnd = 0;
  }
  if (converted_fb) {
    free(converted_fb);
    converted_fb = 0;
  }
  active_pal = 0;
  mouse_inside = 0;
}
