#ifndef MOCK_COREGRAPHICS_H
#define MOCK_COREGRAPHICS_H
#include <stddef.h>
#include <stdint.h>
#include <stdbool.h>

typedef double CGFloat;
typedef struct { CGFloat x, y; } CGPoint;
typedef struct { CGFloat width, height; } CGSize;
typedef struct { CGPoint origin; CGSize size; } CGRect;

typedef struct CGImage *CGImageRef;
typedef struct CGColorSpace *CGColorSpaceRef;
typedef struct CGDataProvider *CGDataProviderRef;
typedef struct CGContext *CGContextRef;

typedef uint32_t CGBitmapInfo;
typedef int CGImageAlphaInfo;
typedef int CGInterpolationQuality;
typedef int CGColorRenderingIntent;

enum {
  kCGImageAlphaPremultipliedLast = 1,
  kCGBitmapByteOrder32Big = 4 << 12
};

enum {
  kCGInterpolationNone = 1
};

enum {
  kCGRenderingIntentDefault = 0
};

CGColorSpaceRef CGColorSpaceCreateDeviceRGB(void);
void CGColorSpaceRelease(CGColorSpaceRef space);
CGDataProviderRef CGDataProviderCreateWithData(
  void *info, const void *data, size_t size,
  void (*releaseData)(void *, const void *, size_t));
void CGDataProviderRelease(CGDataProviderRef provider);
CGImageRef CGImageCreate(
  size_t width, size_t height, size_t bitsPerComponent, size_t bitsPerPixel,
  size_t bytesPerRow, CGColorSpaceRef space, CGBitmapInfo bitmapInfo,
  CGDataProviderRef provider, const CGFloat *decode, int shouldInterpolate,
  CGColorRenderingIntent intent);
CGImageRef CGImageRetain(CGImageRef image);
void CGImageRelease(CGImageRef image);
void CGContextSetInterpolationQuality(CGContextRef ctx, CGInterpolationQuality quality);
void CGContextDrawImage(CGContextRef ctx, CGRect rect, CGImageRef image);

#endif
