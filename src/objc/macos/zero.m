// ZERO macOS backend - single-file Objective-C / Cocoa implementation.
// Build with: clang -fobjc-arc -framework Cocoa zero.m your_app.m -o your_app

#import <Foundation/Foundation.h>
#import <AppKit/AppKit.h>
#import <CoreGraphics/CoreGraphics.h>
#include <stdlib.h>
#include <string.h>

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

typedef void(*Zero_Handler_Func)(int type, int param1, int param2);

void zero_open(const char *title, int w, int h, int d, int s);
int zero_update(void *fb, void *pal);
void zero_events(Zero_Handler_Func handler);
void zero_close(void);

static int gWidth = 0;
static int gHeight = 0;
static int gDepth = 0;
static int gScale = 1;
static unsigned char *gRGBA = NULL;
static unsigned char *gPalette = NULL;
static int gHasPalette = 0;
static int gClosed = 0;
static Zero_Handler_Func gHandler = NULL;
static NSWindow *gWindow = nil;
static id gView = nil;

static void zero_emit(int type, int param1, int param2) {
  if (gHandler) gHandler(type, param1, param2);
}

static int zero_modifiers(NSEventModifierFlags flags) {
  int mods = 0;
  if (flags & NSEventModifierFlagShift) mods |= SHIFT;
  if (flags & NSEventModifierFlagControl) mods |= CONTROL;
  if (flags & NSEventModifierFlagOption) mods |= ALT;
  if (flags & NSEventModifierFlagCommand) mods |= SUPER;
  return mods;
}

@interface ZeroView : NSView <NSWindowDelegate>
{
  CGImageRef _image;
  NSTrackingArea *_trackingArea;
}
@property(nonatomic) int fbWidth;
@property(nonatomic) int fbHeight;
@property(nonatomic) int fbScale;
- (void)setCGImage:(CGImageRef)image;
@end

@implementation ZeroView

- (BOOL)acceptsFirstResponder {
  return YES;
}

- (void)dealloc {
  if (_image) {
    CGImageRelease(_image);
    _image = NULL;
  }
}

- (void)setCGImage:(CGImageRef)image {
  if (_image) {
    CGImageRelease(_image);
    _image = NULL;
  }
  if (image) _image = CGImageRetain(image);
  [self setNeedsDisplay:YES];
}

- (void)updateTrackingAreas {
  [super updateTrackingAreas];
  if (_trackingArea) {
    [self removeTrackingArea:_trackingArea];
    _trackingArea = nil;
  }
  NSTrackingAreaOptions options =
    NSTrackingMouseEnteredAndExited | NSTrackingMouseMoved |
    NSTrackingActiveInKeyWindow | NSTrackingInVisibleRect;
  _trackingArea = [[NSTrackingArea alloc] initWithRect:[self bounds]
                                               options:options
                                                 owner:self
                                              userInfo:nil];
  [self addTrackingArea:_trackingArea];
}

- (void)drawRect:(NSRect)dirtyRect {
  (void)dirtyRect;
  if (!_image) return;
  CGContextRef ctx = [[NSGraphicsContext currentContext] CGContext];
  CGContextSetInterpolationQuality(ctx, kCGInterpolationNone);
  CGContextDrawImage(ctx, [self bounds], _image);
}

- (void)emitMouseMove:(NSEvent *)event {
  NSPoint p = [self convertPoint:[event locationInWindow] fromView:nil];
  int s = self.fbScale > 0 ? self.fbScale : 1;
  int x = (int)(p.x / s);
  int y = (int)(([self bounds].size.height - p.y) / s);
  if (x < 0) x = 0;
  if (y < 0) y = 0;
  if (x >= self.fbWidth) x = self.fbWidth - 1;
  if (y >= self.fbHeight) y = self.fbHeight - 1;
  zero_emit(MOUSE_MOVE, x, y);
}

- (void)mouseDown:(NSEvent *)event {
  zero_emit(MOUSE_DOWN, MOUSE_LEFT, zero_modifiers([event modifierFlags]));
}

- (void)mouseUp:(NSEvent *)event {
  zero_emit(MOUSE_UP, MOUSE_LEFT, zero_modifiers([event modifierFlags]));
}

- (void)rightMouseDown:(NSEvent *)event {
  zero_emit(MOUSE_DOWN, MOUSE_RIGHT, zero_modifiers([event modifierFlags]));
}

- (void)rightMouseUp:(NSEvent *)event {
  zero_emit(MOUSE_UP, MOUSE_RIGHT, zero_modifiers([event modifierFlags]));
}

- (void)otherMouseDown:(NSEvent *)event {
  zero_emit(MOUSE_DOWN, MOUSE_MIDDLE, zero_modifiers([event modifierFlags]));
}

- (void)otherMouseUp:(NSEvent *)event {
  zero_emit(MOUSE_UP, MOUSE_MIDDLE, zero_modifiers([event modifierFlags]));
}

- (void)mouseMoved:(NSEvent *)event {
  [self emitMouseMove:event];
}

- (void)mouseDragged:(NSEvent *)event {
  [self emitMouseMove:event];
}

- (void)mouseEntered:(NSEvent *)event {
  (void)event;
  zero_emit(MOUSE_ENTER, 0, 0);
}

- (void)mouseExited:(NSEvent *)event {
  (void)event;
  zero_emit(MOUSE_LEAVE, 0, 0);
}

- (void)keyDown:(NSEvent *)event {
  zero_emit(KEY_DOWN, (int)[event keyCode], zero_modifiers([event modifierFlags]));
}

- (void)keyUp:(NSEvent *)event {
  zero_emit(KEY_UP, (int)[event keyCode], zero_modifiers([event modifierFlags]));
}

- (void)windowDidResize:(NSNotification *)notification {
  (void)notification;
  zero_emit(RESIZE, (int)[self bounds].size.width, (int)[self bounds].size.height);
}

- (void)windowWillClose:(NSNotification *)notification {
  (void)notification;
  gClosed = 1;
}

@end

static CGImageRef zero_create_image(void) {
  CGColorSpaceRef colorSpace = CGColorSpaceCreateDeviceRGB();
  if (!colorSpace) return NULL;
  CGDataProviderRef provider = CGDataProviderCreateWithData(
    NULL, gRGBA, (size_t)gWidth * gHeight * 4, NULL);
  if (!provider) {
    CGColorSpaceRelease(colorSpace);
    return NULL;
  }
  CGImageRef image = CGImageCreate(
    (size_t)gWidth, (size_t)gHeight, 8, 32, (size_t)gWidth * 4,
    colorSpace,
    (CGBitmapInfo)(kCGImageAlphaPremultipliedLast | kCGBitmapByteOrder32Big),
    provider, NULL, false, kCGRenderingIntentDefault);
  CGDataProviderRelease(provider);
  CGColorSpaceRelease(colorSpace);
  return image;
}

void zero_open(const char *title, int w, int h, int d, int s) {
  if (gWindow) zero_close();

  gWidth = w > 0 ? w : 1;
  gHeight = h > 0 ? h : 1;
  gDepth = d == 1 ? 1 : (d == 3 ? 3 : 4);
  gScale = s > 0 ? s : 1;
  gClosed = 0;
  gHasPalette = 0;
  if (gPalette) {
    free(gPalette);
    gPalette = NULL;
  }
  gRGBA = (unsigned char *)malloc((size_t)gWidth * gHeight * 4);

  NSApplication *app = [NSApplication sharedApplication];
  [app setActivationPolicy:NSApplicationActivationPolicyRegular];
  static int launched = 0;
  if (!launched) {
    launched = 1;
    [app finishLaunching];
  }

  NSRect rect = NSMakeRect(0, 0, gWidth * gScale, gHeight * gScale);
  NSWindowStyleMask style =
    NSWindowStyleMaskTitled | NSWindowStyleMaskClosable | NSWindowStyleMaskMiniaturizable;
  gWindow = [[NSWindow alloc] initWithContentRect:rect
                                        styleMask:style
                                          backing:NSBackingStoreBuffered
                                            defer:NO];
  NSString *windowTitle = title ? [NSString stringWithUTF8String:title] : @"Zero";
  [gWindow setTitle:windowTitle];
  [gWindow setReleasedWhenClosed:NO];

  ZeroView *view = [[ZeroView alloc] initWithFrame:rect];
  view.fbWidth = gWidth;
  view.fbHeight = gHeight;
  view.fbScale = gScale;
  [gWindow setContentView:view];
  [gWindow setDelegate:view];
  [gWindow setAcceptsMouseMovedEvents:YES];
  [gWindow center];
  [gWindow makeKeyAndOrderFront:nil];
  [gWindow makeFirstResponder:view];
  gView = view;
  [app activateIgnoringOtherApps:YES];
}

int zero_update(void *fb, void *pal) {
  if (!gWindow || gClosed || !gRGBA) return 0;

  if (gDepth == 1) {
    if (pal) {
      if (!gPalette) gPalette = (unsigned char *)malloc(256 * 3);
      memcpy(gPalette, pal, 256 * 3);
      gHasPalette = 1;
    }
    if (!gHasPalette) return 0;
  }

  unsigned char *in = (unsigned char *)fb;
  unsigned char *out = gRGBA;
  int pixels = gWidth * gHeight;
  if (gDepth == 1) {
    for (int i = 0; i < pixels; i++) {
      unsigned char idx = in[i];
      out[i * 4 + 0] = gPalette[idx * 3 + 0];
      out[i * 4 + 1] = gPalette[idx * 3 + 1];
      out[i * 4 + 2] = gPalette[idx * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else if (gDepth == 3) {
    for (int i = 0; i < pixels; i++) {
      out[i * 4 + 0] = in[i * 3 + 0];
      out[i * 4 + 1] = in[i * 3 + 1];
      out[i * 4 + 2] = in[i * 3 + 2];
      out[i * 4 + 3] = 255;
    }
  } else {
    for (int i = 0; i < pixels; i++) {
      unsigned int a = in[i * 4 + 3];
      out[i * 4 + 0] = (unsigned char)((in[i * 4 + 0] * a + 127) / 255);
      out[i * 4 + 1] = (unsigned char)((in[i * 4 + 1] * a + 127) / 255);
      out[i * 4 + 2] = (unsigned char)((in[i * 4 + 2] * a + 127) / 255);
      out[i * 4 + 3] = (unsigned char)a;
    }
  }

  CGImageRef image = zero_create_image();
  if (!image) return 0;
  ZeroView *view = (ZeroView *)gView;
  [view setCGImage:image];
  CGImageRelease(image);
  [view setNeedsDisplay:YES];
  [view display];

  NSApplication *app = [NSApplication sharedApplication];
  for (;;) {
    NSEvent *event = [app nextEventMatchingMask:NSEventMaskAny
                                      untilDate:[NSDate distantPast]
                                         inMode:NSDefaultRunLoopMode
                                        dequeue:YES];
    if (!event) break;
    [app sendEvent:event];
  }
  [app updateWindows];
  return gClosed ? 0 : 1;
}

void zero_events(Zero_Handler_Func handler) {
  gHandler = handler;
}

void zero_close(void) {
  if (gWindow) {
    [gWindow setDelegate:nil];
    [gWindow close];
    gWindow = nil;
  }
  gView = nil;
  if (gRGBA) {
    free(gRGBA);
    gRGBA = NULL;
  }
  if (gPalette) {
    free(gPalette);
    gPalette = NULL;
  }
  gHasPalette = 0;
  gClosed = 0;
  gHandler = NULL;
}
