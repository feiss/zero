#include "test_util.h"
#include "../../src/c/linuxx11/zero.h"
#include <string.h>
#include <stdlib.h>

static Visual mock_visual;
static XEvent event_queue[32];
static int event_head = 0;
static int event_tail = 0;

static int window_width = 0;
static int window_height = 0;
static long select_input_mask = 0;
static int destroy_window_calls = 0;
static int close_display_calls = 0;
static int free_gc_calls = 0;
static int destroy_image_calls = 0;
static int select_input_calls = 0;
static int wm_protocols_calls = 0;

static XImage *created_images[8];
static int created_count = 0;

static struct {
  int calls;
  XImage *image;
  int src_x, src_y, dest_x, dest_y;
  unsigned int width, height;
} put_rec;

static void reset_mock(void) {
  event_head = event_tail = 0;
  window_width = window_height = 0;
  select_input_mask = 0;
  destroy_window_calls = close_display_calls = free_gc_calls = 0;
  destroy_image_calls = select_input_calls = wm_protocols_calls = 0;
  memset(created_images, 0, sizeof(created_images));
  created_count = 0;
  memset(&put_rec, 0, sizeof(put_rec));
}

static void push_event(XEvent ev) {
  event_queue[event_tail++] = ev;
}

Display *XOpenDisplay(const char *display_name) {
  (void)display_name;
  return (Display *)1;
}
int XDefaultScreen(Display *display) { (void)display; return 0; }
Bool XMatchVisualInfo(Display *display, int screen, int depth, int class,
                      XVisualInfo *visual_info) {
  (void)display; (void)screen; (void)class;
  visual_info->visual = &mock_visual;
  visual_info->depth = depth;
  visual_info->screen = 0;
  return 1;
}
Colormap XCreateColormap(Display *display, Window root, Visual *visual, int alloc) {
  (void)display; (void)root; (void)visual; (void)alloc;
  return 1;
}
Window XCreateWindow(Display *display, Window parent,
                     int x, int y, unsigned int width, unsigned int height,
                     unsigned int border_width, int depth, unsigned int class,
                     Visual *visual, unsigned long valuemask,
                     XSetWindowAttributes *attributes) {
  (void)display; (void)parent; (void)x; (void)y; (void)border_width;
  (void)depth; (void)class; (void)visual; (void)valuemask; (void)attributes;
  window_width = (int)width;
  window_height = (int)height;
  return 100;
}
Atom XInternAtom(Display *display, const char *atom_name, Bool only_if_exists) {
  (void)display; (void)only_if_exists;
  if (strcmp(atom_name, "WM_PROTOCOLS") == 0) return 2;
  if (strcmp(atom_name, "WM_DELETE_WINDOW") == 0) return 3;
  return 4;
}
int XSetWMProtocols(Display *display, Window w, Atom *protocols, int count) {
  (void)display; (void)w; (void)protocols; (void)count;
  wm_protocols_calls++;
  return 1;
}
int XFreeColormap(Display *display, Colormap colormap) {
  (void)display; (void)colormap; return 0;
}
int XSelectInput(Display *display, Window w, long event_mask) {
  (void)display; (void)w;
  select_input_calls++;
  select_input_mask = event_mask;
  return 0;
}
int XMapWindow(Display *display, Window w) { (void)display; (void)w; return 0; }
int XFlush(Display *display) { (void)display; return 0; }
GC XCreateGC(Display *display, Drawable d, unsigned long valuemask, void *values) {
  (void)display; (void)d; (void)valuemask; (void)values;
  return (GC)(size_t)1;
}
int XFreeGC(Display *display, GC gc) {
  (void)display; (void)gc;
  free_gc_calls++;
  return 0;
}
XImage *XCreateImage(Display *display, Visual *visual, unsigned int depth,
                     int format, int offset, char *data, unsigned int width,
                     unsigned int height, int bitmap_pad, int bytes_per_line) {
  (void)display; (void)offset; (void)bitmap_pad;
  XImage *img = (XImage *)calloc(1, sizeof(XImage));
  img->width = (int)width;
  img->height = (int)height;
  img->format = format;
  img->data = data;
  img->depth = (int)depth;
  img->bytes_per_line = bytes_per_line;
  img->bits_per_pixel = 32;
  img->visual = visual;
  if (created_count < 8) created_images[created_count++] = img;
  return img;
}
int XDestroyImage(XImage *ximage) {
  destroy_image_calls++;
  if (ximage) {
    free(ximage->data);
    free(ximage);
  }
  return 0;
}
int XPending(Display *display) { (void)display; return event_tail - event_head; }
int XNextEvent(Display *display, XEvent *event) {
  (void)display;
  if (event_head >= event_tail) return -1;
  *event = event_queue[event_head++];
  return 0;
}
int XPutImage(Display *display, Drawable d, GC gc, XImage *image,
              int src_x, int src_y, int dest_x, int dest_y,
              unsigned int width, unsigned int height) {
  (void)display; (void)d; (void)gc;
  put_rec.calls++;
  put_rec.image = image;
  put_rec.src_x = src_x;
  put_rec.src_y = src_y;
  put_rec.dest_x = dest_x;
  put_rec.dest_y = dest_y;
  put_rec.width = width;
  put_rec.height = height;
  return 0;
}
int XDestroyWindow(Display *display, Window w) {
  (void)display; (void)w;
  destroy_window_calls++;
  return 0;
}
int XCloseDisplay(Display *display) {
  (void)display;
  close_display_calls++;
  return 0;
}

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

int main(void) {
  reset_mock();
  event_count = 0;

  // ---- Rendering, scale 1 ----
  unsigned char *fb = zero_open("x11test", 2, 2, 4, 1);
  CHECK(fb != 0);
  CHECK(window_width == 2 && window_height == 2);
  CHECK(wm_protocols_calls == 1);
  CHECK(select_input_calls == 1);
  CHECK((select_input_mask & KeyReleaseMask) != 0);
  CHECK((select_input_mask & ButtonReleaseMask) != 0);
  CHECK((select_input_mask & PointerMotionMask) != 0);
  CHECK((select_input_mask & EnterWindowMask) != 0);
  CHECK((select_input_mask & LeaveWindowMask) != 0);
  CHECK((select_input_mask & StructureNotifyMask) != 0);
  CHECK(created_count == 1);
  CHECK(created_images[0]->width == 2 && created_images[0]->height == 2);
  CHECK(created_images[0]->data == (char *)fb);

  unsigned int *pixels = (unsigned int *)fb;
  pixels[0] = MAKE_RGBA(255, 0, 0, 255);
  pixels[1] = MAKE_RGBA(0, 255, 0, 255);
  pixels[2] = MAKE_RGBA(0, 0, 255, 255);
  pixels[3] = MAKE_RGBA(255, 255, 255, 128);

  CHECK(zero_update(fb, NULL) == 1);
  CHECK(put_rec.calls == 1);
  CHECK(put_rec.image == created_images[0]);
  CHECK(put_rec.src_x == 0 && put_rec.src_y == 0);
  CHECK(put_rec.dest_x == 0 && put_rec.dest_y == 0);
  CHECK(put_rec.width == 2 && put_rec.height == 2);
  unsigned char *put_data = (unsigned char *)put_rec.image->data;
  CHECK(put_data[0] == 0 && put_data[1] == 0 && put_data[2] == 255 && put_data[3] == 255);

  // ---- Events ----
  zero_events(handler);
  clear_events();

  XEvent ev;
  memset(&ev, 0, sizeof(ev));
  ev.type = KeyPress; ev.xkey.keycode = 65; ev.xkey.state = ShiftMask | ControlMask;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = KeyRelease; ev.xkey.keycode = 66; ev.xkey.state = Mod1Mask | Mod4Mask;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = ButtonPress; ev.xbutton.button = Button1; ev.xbutton.state = ControlMask;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = ButtonRelease; ev.xbutton.button = Button3; ev.xbutton.state = ShiftMask;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = ButtonPress; ev.xbutton.button = Button2; ev.xbutton.state = 0;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = MotionNotify; ev.xmotion.x = 10; ev.xmotion.y = 6;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = EnterNotify;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = LeaveNotify;
  push_event(ev);
  memset(&ev, 0, sizeof(ev));
  ev.type = ConfigureNotify; ev.xconfigure.width = 320; ev.xconfigure.height = 240;
  push_event(ev);

  CHECK(zero_update(fb, NULL) == 1);
  CHECK(put_rec.calls == 2);
  CHECK(event_count == 9);
  if (event_count == 9) {
    CHECK(events[0].type == KEY_DOWN && events[0].p1 == 65 && events[0].p2 == (SHIFT | CONTROL));
    CHECK(events[1].type == KEY_UP && events[1].p1 == 66 && events[1].p2 == (ALT | SUPER));
    CHECK(events[2].type == MOUSE_DOWN && events[2].p1 == MOUSE_LEFT && events[2].p2 == CONTROL);
    CHECK(events[3].type == MOUSE_UP && events[3].p1 == MOUSE_RIGHT && events[3].p2 == SHIFT);
    CHECK(events[4].type == MOUSE_DOWN && events[4].p1 == MOUSE_MIDDLE && events[4].p2 == 0);
    CHECK(events[5].type == MOUSE_MOVE && events[5].p1 == 10 && events[5].p2 == 6);
    CHECK(events[6].type == MOUSE_ENTER && events[6].p1 == 0 && events[6].p2 == 0);
    CHECK(events[7].type == MOUSE_LEAVE && events[7].p1 == 0 && events[7].p2 == 0);
    CHECK(events[8].type == RESIZE && events[8].p1 == 320 && events[8].p2 == 240);
  }

  // ---- Client message asks the main loop to stop ----
  memset(&ev, 0, sizeof(ev));
  ev.type = ClientMessage;
  ev.xclient.message_type = 2;
  ev.xclient.data.l[0] = 3;
  push_event(ev);
  CHECK(zero_update(fb, NULL) == 0);
  CHECK(put_rec.calls == 2);

  zero_events(NULL);
  zero_close();
  CHECK(free_gc_calls == 1);
  CHECK(destroy_image_calls == 1);
  CHECK(destroy_window_calls == 1);
  CHECK(close_display_calls == 1);

  // ---- Rendering with scale 2 + scaled mouse coordinates ----
  reset_mock();
  event_count = 0;
  fb = zero_open("x11scale", 2, 2, 4, 2);
  CHECK(fb != 0);
  CHECK(window_width == 4 && window_height == 4);
  CHECK(created_count == 2);
  CHECK(created_images[0]->width == 2 && created_images[0]->height == 2);
  CHECK(created_images[1]->width == 4 && created_images[1]->height == 4);
  CHECK(created_images[1]->bytes_per_line == 16);

  pixels = (unsigned int *)fb;
  pixels[0] = MAKE_RGBA(255, 0, 0, 255);
  pixels[1] = MAKE_RGBA(0, 255, 0, 255);
  pixels[2] = MAKE_RGBA(0, 0, 255, 255);
  pixels[3] = MAKE_RGBA(255, 255, 255, 255);
  CHECK(zero_update(fb, NULL) == 1);
  CHECK(put_rec.image == created_images[1]);
  CHECK(put_rec.width == 4 && put_rec.height == 4);
  CHECK(put_rec.dest_x == 0 && put_rec.dest_y == 0);
  unsigned char *scaled = (unsigned char *)put_rec.image->data;
  unsigned char *source = (unsigned char *)fb;
  for (int y = 0; y < 4; y++) {
    for (int x = 0; x < 4; x++) {
      int from = ((y / 2) * 2 + (x / 2)) * 4;
      int to = (y * 4 + x) * 4;
      for (int k = 0; k < 4; k++) {
        CHECK(scaled[to + k] == source[from + k]);
      }
    }
  }

  zero_events(handler);
  memset(&ev, 0, sizeof(ev));
  ev.type = MotionNotify; ev.xmotion.x = 10; ev.xmotion.y = 6;
  push_event(ev);
  CHECK(zero_update(fb, NULL) == 1);
  CHECK(event_count == 1);
  if (event_count == 1) {
    CHECK(events[0].type == MOUSE_MOVE && events[0].p1 == 5 && events[0].p2 == 3);
  }
  zero_close();
  CHECK(destroy_image_calls == 2);

  TEST_SUMMARY("linuxx11");
}
