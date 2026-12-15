#ifndef MOCK_X11_XLIB_H
#define MOCK_X11_XLIB_H
#include <stddef.h>

typedef unsigned long XID;
typedef XID Window;
typedef XID Drawable;
typedef XID Colormap;
typedef XID Atom;
typedef XID Pixmap;
typedef XID Font;
typedef unsigned long KeySym;
typedef unsigned char KeyCode;
typedef int Bool;

typedef struct _XDisplay Display;
typedef struct _XGC *GC;
typedef struct _XVisual { int dummy; } Visual;

typedef struct {
  int type;
} XAnyEvent;

typedef struct {
  int type;
  Window window;
  unsigned int state;
  unsigned int keycode;
  int x;
  int y;
} XKeyEvent;

typedef struct {
  int type;
  Window window;
  unsigned int state;
  unsigned int button;
  int x;
  int y;
} XButtonEvent;

typedef struct {
  int type;
  Window window;
  unsigned int state;
  int x;
  int y;
} XMotionEvent;

typedef struct {
  int type;
  Window window;
  int x;
  int y;
} XCrossingEvent;

typedef struct {
  int type;
  Window window;
  int width;
  int height;
} XConfigureEvent;

typedef struct {
  int type;
  Window window;
} XExposeEvent;

typedef struct {
  int type;
  Window window;
  Atom message_type;
  union {
    long l[5];
  } data;
} XClientMessageEvent;

typedef union _XEvent {
  int type;
  XAnyEvent xany;
  XKeyEvent xkey;
  XButtonEvent xbutton;
  XMotionEvent xmotion;
  XCrossingEvent xcrossing;
  XConfigureEvent xconfigure;
  XExposeEvent xexpose;
  XClientMessageEvent xclient;
} XEvent;

typedef struct {
  Visual *visual;
  int depth;
  int screen;
} XVisualInfo;

typedef struct {
  Colormap colormap;
  unsigned long border_pixel;
  unsigned long background_pixel;
  int bit_gravity;
  int win_gravity;
} XSetWindowAttributes;

typedef struct _XImage {
  int width;
  int height;
  int xoffset;
  int yoffset;
  int format;
  char *data;
  int byte_order;
  int bitmap_unit;
  int bitmap_bit_order;
  int bitmap_pad;
  int depth;
  int bytes_per_line;
  int bits_per_pixel;
  Visual *visual;
} XImage;

#define TrueColor 4
#define InputOutput 1
#define ZPixmap 2
#define CopyFromParent 0
#define AllocNone 0
#define NorthWestGravity 1

#define CWBackPixel (1L<<1)
#define CWBorderPixel (1L<<3)
#define CWBitGravity (1L<<4)
#define CWWinGravity (1L<<5)
#define CWColormap (1L<<13)

#define KeyPressMask (1L<<0)
#define KeyReleaseMask (1L<<1)
#define ButtonPressMask (1L<<2)
#define ButtonReleaseMask (1L<<3)
#define EnterWindowMask (1L<<4)
#define LeaveWindowMask (1L<<5)
#define PointerMotionMask (1L<<6)
#define ExposureMask (1L<<15)
#define StructureNotifyMask (1L<<17)

#define KeyPress 2
#define KeyRelease 3
#define ButtonPress 4
#define ButtonRelease 5
#define MotionNotify 6
#define EnterNotify 7
#define LeaveNotify 8
#define Expose 12
#define DestroyNotify 17
#define ConfigureNotify 22
#define ClientMessage 33

#define ShiftMask (1<<0)
#define ControlMask (1<<2)
#define Mod1Mask (1<<3)
#define Mod4Mask (1<<6)

#define Button1 1
#define Button2 2
#define Button3 3

#define DefaultRootWindow(dpy) ((Window)1)

Display *XOpenDisplay(const char *display_name);
int XDefaultScreen(Display *display);
Bool XMatchVisualInfo(Display *display, int screen, int depth, int class,
                      XVisualInfo *visual_info);
Colormap XCreateColormap(Display *display, Window root, Visual *visual, int alloc);
Window XCreateWindow(Display *display, Window parent,
                     int x, int y, unsigned int width, unsigned int height,
                     unsigned int border_width, int depth, unsigned int class,
                     Visual *visual, unsigned long valuemask,
                     XSetWindowAttributes *attributes);
Atom XInternAtom(Display *display, const char *atom_name, Bool only_if_exists);
int XSetWMProtocols(Display *display, Window w, Atom *protocols, int count);
int XFreeColormap(Display *display, Colormap colormap);
int XSelectInput(Display *display, Window w, long event_mask);
int XMapWindow(Display *display, Window w);
int XFlush(Display *display);
GC XCreateGC(Display *display, Drawable d, unsigned long valuemask, void *values);
int XFreeGC(Display *display, GC gc);
XImage *XCreateImage(Display *display, Visual *visual, unsigned int depth,
                     int format, int offset, char *data, unsigned int width,
                     unsigned int height, int bitmap_pad, int bytes_per_line);
int XDestroyImage(XImage *ximage);
int XPending(Display *display);
int XNextEvent(Display *display, XEvent *event);
int XPutImage(Display *display, Drawable d, GC gc, XImage *image,
              int src_x, int src_y, int dest_x, int dest_y,
              unsigned int width, unsigned int height);
int XDestroyWindow(Display *display, Window w);
int XCloseDisplay(Display *display);

#endif
