#pragma once

typedef void(*Zero_Handler_Func)(int type, int param1, int param2);

unsigned char *zero_open(char *title, int w, int h, int d, int s);
int zero_update(void *fb, void *pal);
void zero_close(void);
void zero_events(Zero_Handler_Func handler);

#define MAKE_RGB(r,g,b) (((r)<<16) | ((g)<<8) | (b))
#define MAKE_RGBA(r,g,b,a) (((a)<<24) | ((r)<<16) | ((g)<<8) | (b))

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

// implementation

#include<string.h>
#include<stdlib.h>
#include<X11/Xlib.h>
#include<X11/Xutil.h>
#include<sys/types.h>

static int width, height, depth, scale;
static Window wnd;
static Display *display = 0;
static XImage *bg;
static XImage *bg_scaled = 0;
static unsigned char *fb_scaled = 0;
static GC mainGC;
static Atom WM_message[2];
static Zero_Handler_Func __event_handler = 0;

static int zero_x11_modifiers(unsigned int state) {
  int mods = 0;
  if (state & ShiftMask) mods |= SHIFT;
  if (state & ControlMask) mods |= CONTROL;
  if (state & Mod1Mask) mods |= ALT;
  if (state & Mod4Mask) mods |= SUPER;
  return mods;
}

static int zero_x11_button(unsigned int button) {
  switch (button) {
    case Button1: return MOUSE_LEFT;
    case Button2: return MOUSE_MIDDLE;
    case Button3: return MOUSE_RIGHT;
    default: return -1;
  }
}

void zero_events(Zero_Handler_Func handler) {
  __event_handler = handler;
}

unsigned char *zero_open(char *title, int w, int h, int d, int s) {
  int screen;
  XVisualInfo vinfo;
  XSetWindowAttributes attr;

  if(!(display = XOpenDisplay(0))) { return 0; }
  screen = XDefaultScreen(display);

  width = w;
  height = h;
  depth = d == 1 ? 1 : 4;
  scale = s > 0 ? s : 1;

  if(!XMatchVisualInfo(display, screen, 32, TrueColor, &vinfo)) {
      if(!XMatchVisualInfo(display, screen, 24, TrueColor, &vinfo)) {
          XCloseDisplay(display);
          display = 0;
          return 0;
      }
  }
  attr.colormap = XCreateColormap(display, DefaultRootWindow(display), vinfo.visual, AllocNone);
  attr.border_pixel = 0;
  attr.background_pixel = 0x80000000;
  attr.bit_gravity = NorthWestGravity;
  attr.win_gravity = NorthWestGravity;

  wnd = XCreateWindow(
    display, DefaultRootWindow(display),
    0, 0, width * scale, height * scale, 0,
    vinfo.depth, InputOutput, vinfo.visual,
    CWColormap | CWBorderPixel | CWBackPixel | CWBitGravity | CWWinGravity, &attr);

  // Subscribe to events
  WM_message[0] = XInternAtom(display, "WM_PROTOCOLS", 1);
  WM_message[1] = XInternAtom(display, "WM_DELETE_WINDOW", 1);
  XSetWMProtocols(display, wnd, WM_message, 2);

  XFreeColormap(display, attr.colormap);
  XSelectInput(display, wnd,
    ExposureMask | KeyPressMask | KeyReleaseMask |
    ButtonPressMask | ButtonReleaseMask | PointerMotionMask |
    EnterWindowMask | LeaveWindowMask | StructureNotifyMask);
  XMapWindow(display, wnd);
  XFlush(display);
  mainGC = XCreateGC(display, wnd, 0, 0);

  unsigned char *fb = (unsigned char *)malloc(width * height * 4);
  bg = XCreateImage(display, vinfo.visual, vinfo.depth, ZPixmap, 0,
    (char *)fb, width, height, 32, width * 4);

  if (scale > 1) {
    fb_scaled = (unsigned char *)malloc(width * scale * height * scale * 4);
    bg_scaled = XCreateImage(display, vinfo.visual, vinfo.depth, ZPixmap, 0,
      (char *)fb_scaled, width * scale, height * scale, 32, width * scale * 4);
  } else {
    fb_scaled = 0;
    bg_scaled = 0;
  }

  return fb;
}


int zero_update(void *fb, void *pal) {
  if (!display || !wnd || !bg) return 0;
  if (fb && bg->data && fb != (void *)bg->data) {
    memcpy(bg->data, fb, width * height * 4);
  }

  int alive = 1;
  while (XPending(display) > 0) {
    XEvent event;
    XNextEvent(display, &event);
    switch(event.type) {
      case Expose:
        break;
      case KeyPress:
        if (__event_handler)
          __event_handler(KEY_DOWN, event.xkey.keycode, zero_x11_modifiers(event.xkey.state));
        break;
      case KeyRelease:
        if (__event_handler)
          __event_handler(KEY_UP, event.xkey.keycode, zero_x11_modifiers(event.xkey.state));
        break;
      case ButtonPress: {
        int button = zero_x11_button(event.xbutton.button);
        if (__event_handler && button >= 0)
          __event_handler(MOUSE_DOWN, button, zero_x11_modifiers(event.xbutton.state));
        break;
      }
      case ButtonRelease: {
        int button = zero_x11_button(event.xbutton.button);
        if (__event_handler && button >= 0)
          __event_handler(MOUSE_UP, button, zero_x11_modifiers(event.xbutton.state));
        break;
      }
      case MotionNotify:
        if (__event_handler)
          __event_handler(MOUSE_MOVE, event.xmotion.x / scale, event.xmotion.y / scale);
        break;
      case EnterNotify:
        if (__event_handler)
          __event_handler(MOUSE_ENTER, 0, 0);
        break;
      case LeaveNotify:
        if (__event_handler)
          __event_handler(MOUSE_LEAVE, 0, 0);
        break;
      case ConfigureNotify:
        if (__event_handler)
          __event_handler(RESIZE, event.xconfigure.width, event.xconfigure.height);
        break;
      case ClientMessage:
        if(event.xclient.message_type == WM_message[0])
          if(event.xclient.data.l[0] == (long)WM_message[1]) {
            alive = 0;
          }
        break;
      case DestroyNotify:
        alive = 0;
        break;
    }
  }

  if (!alive) return 0;

  XImage *target = bg;
  if (scale > 1 && bg_scaled && fb_scaled) {
    unsigned char *src = (unsigned char *)bg->data;
    unsigned char *dst = fb_scaled;
    int dw = width * scale;
    int dh = height * scale;
    for (int y = 0; y < dh; y++) {
      int sy = y / scale;
      for (int x = 0; x < dw; x++) {
        int sx = x / scale;
        int from = (sy * width + sx) * 4;
        int to = (y * dw + x) * 4;
        dst[to + 0] = src[from + 0];
        dst[to + 1] = src[from + 1];
        dst[to + 2] = src[from + 2];
        dst[to + 3] = src[from + 3];
      }
    }
    target = bg_scaled;
  }

  XPutImage(display, wnd, mainGC, target, 0, 0, 0, 0,
    width * scale, height * scale);
  XFlush(display);
  return 1;
}


void zero_close(void) {
  if (!display) return;
  if (mainGC) {
    XFreeGC(display, mainGC);
    mainGC = 0;
  }
  if (bg_scaled) {
    XDestroyImage(bg_scaled);
    bg_scaled = 0;
    fb_scaled = 0;
  }
  if (bg) {
    XDestroyImage(bg);
    bg = 0;
  }
  if (wnd) {
    XDestroyWindow(display, wnd);
    wnd = 0;
  }
  XCloseDisplay(display);
  display = 0;
}
