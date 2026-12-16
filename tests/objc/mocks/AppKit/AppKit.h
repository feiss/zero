#ifndef MOCK_APPKIT_H
#define MOCK_APPKIT_H
#import <Foundation/Foundation.h>

typedef NSUInteger NSEventModifierFlags;
typedef NSUInteger NSEventMask;
typedef NSUInteger NSWindowStyleMask;
typedef NSUInteger NSTrackingAreaOptions;
typedef NSUInteger NSBackingStoreType;
typedef NSInteger NSApplicationActivationPolicy;
typedef NSString *NSRunLoopMode;

enum {
  NSEventMaskAny = 0xFFFFFFFF
};

enum {
  NSEventModifierFlagShift = 1 << 17,
  NSEventModifierFlagControl = 1 << 18,
  NSEventModifierFlagOption = 1 << 19,
  NSEventModifierFlagCommand = 1 << 20
};

enum {
  NSWindowStyleMaskTitled = 1 << 0,
  NSWindowStyleMaskClosable = 1 << 1,
  NSWindowStyleMaskMiniaturizable = 1 << 2
};

enum {
  NSBackingStoreBuffered = 2
};

enum {
  NSApplicationActivationPolicyRegular = 0
};

enum {
  NSTrackingMouseEnteredAndExited = 1 << 0,
  NSTrackingMouseMoved = 1 << 1,
  NSTrackingActiveInKeyWindow = 1 << 5,
  NSTrackingInVisibleRect = 1 << 9
};

extern NSString *const NSDefaultRunLoopMode;

@class NSWindow;

@interface NSResponder : NSObject
@end

@interface NSEvent : NSObject
- (NSPoint)locationInWindow;
- (NSEventModifierFlags)modifierFlags;
- (unsigned short)keyCode;
@end

@interface NSTrackingArea : NSObject
- (instancetype)initWithRect:(NSRect)rect
                     options:(NSTrackingAreaOptions)options
                       owner:(id)owner
                    userInfo:(id)userInfo;
@end

@interface NSGraphicsContext : NSObject
+ (NSGraphicsContext *)currentContext;
- (CGContextRef)CGContext;
@end

@protocol NSWindowDelegate <NSObject>
@optional
- (void)windowDidResize:(NSNotification *)notification;
- (void)windowWillClose:(NSNotification *)notification;
@end

@interface NSView : NSResponder
- (instancetype)initWithFrame:(NSRect)frame;
- (NSRect)bounds;
- (void)setNeedsDisplay:(BOOL)flag;
- (void)display;
- (void)updateTrackingAreas;
- (void)addTrackingArea:(NSTrackingArea *)area;
- (void)removeTrackingArea:(NSTrackingArea *)area;
- (NSPoint)convertPoint:(NSPoint)point fromView:(NSView *)view;
- (BOOL)acceptsFirstResponder;
@end

@interface NSWindow : NSResponder
- (instancetype)initWithContentRect:(NSRect)rect
                          styleMask:(NSWindowStyleMask)style
                            backing:(NSBackingStoreType)backing
                              defer:(BOOL)defer;
- (void)setTitle:(NSString *)title;
- (void)setReleasedWhenClosed:(BOOL)flag;
- (void)setContentView:(NSView *)view;
- (void)setDelegate:(id)delegate;
- (void)setAcceptsMouseMovedEvents:(BOOL)flag;
- (void)center;
- (void)makeKeyAndOrderFront:(id)sender;
- (void)makeFirstResponder:(id)responder;
- (void)close;
@end

@interface NSApplication : NSResponder
+ (NSApplication *)sharedApplication;
- (void)setActivationPolicy:(NSApplicationActivationPolicy)policy;
- (void)finishLaunching;
- (BOOL)activateIgnoringOtherApps:(BOOL)flag;
- (NSEvent *)nextEventMatchingMask:(NSEventMask)mask
                         untilDate:(NSDate *)date
                            inMode:(NSRunLoopMode)mode
                           dequeue:(BOOL)dequeue;
- (void)sendEvent:(NSEvent *)event;
- (void)updateWindows;
@end

#endif
