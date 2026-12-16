#ifndef MOCK_FOUNDATION_H
#define MOCK_FOUNDATION_H
#include <CoreGraphics/CoreGraphics.h>

typedef long NSInteger;
typedef unsigned long NSUInteger;
typedef signed char BOOL;
#ifndef YES
#define YES ((BOOL)1)
#define NO ((BOOL)0)
#endif
#ifndef nil
#define nil ((id)0)
#endif

@protocol NSObject
@end

typedef CGRect NSRect;
typedef CGPoint NSPoint;
typedef CGSize NSSize;

static inline NSRect NSMakeRect(CGFloat x, CGFloat y, CGFloat w, CGFloat h) {
  NSRect r = { { x, y }, { w, h } };
  return r;
}

__attribute__((objc_root_class))
@interface NSObject <NSObject>
+ (instancetype)alloc;
- (instancetype)init;
@end

@interface NSString : NSObject
+ (instancetype)stringWithUTF8String:(const char *)str;
@end

@interface NSDate : NSObject
+ (instancetype)distantPast;
@end

@interface NSNotification : NSObject
@end

#endif
