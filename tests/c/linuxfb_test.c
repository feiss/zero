#include "test_util.h"
#include "../../src/c/linuxfb/zero.h"
#include <string.h>
#include <stdarg.h>

static struct fb_var_screeninfo mock_vinfo;
static struct fb_fix_screeninfo mock_finfo;
static unsigned char mock_screen[4096];
static size_t last_mmap_size = 0;
static size_t last_munmap_size = 0;
static int mmap_calls = 0;
static int munmap_calls = 0;
static int close_calls = 0;
static char opened_device[128];

void *mock_mmap(void *addr, size_t length, int prot, int flags, int fd, long offset) {
  (void)addr; (void)prot; (void)flags; (void)fd; (void)offset;
  mmap_calls++;
  last_mmap_size = length;
  return mock_screen;
}

int mock_munmap(void *addr, size_t length) {
  munmap_calls++;
  last_munmap_size = length;
  return addr == mock_screen ? 0 : -1;
}

int mock_open(const char *path, int flags, ...) {
  (void)flags;
  strncpy(opened_device, path, sizeof(opened_device) - 1);
  opened_device[sizeof(opened_device) - 1] = 0;
  return 42;
}

int mock_close(int fd) {
  (void)fd;
  close_calls++;
  return 0;
}

int mock_ioctl(int fd, unsigned long request, ...) {
  (void)fd;
  va_list ap;
  va_start(ap, request);
  void *arg = va_arg(ap, void *);
  va_end(ap);
  if (request == FBIOGET_FSCREENINFO) {
    memcpy(arg, &mock_finfo, sizeof(mock_finfo));
    return 0;
  }
  if (request == FBIOGET_VSCREENINFO) {
    memcpy(arg, &mock_vinfo, sizeof(mock_vinfo));
    return 0;
  }
  return -1;
}

static void configure(int w, int h, int bpp, int line_length) {
  memset(&mock_vinfo, 0, sizeof(mock_vinfo));
  memset(&mock_finfo, 0, sizeof(mock_finfo));
  mock_vinfo.xres = w;
  mock_vinfo.yres = h;
  mock_vinfo.xres_virtual = w;
  mock_vinfo.yres_virtual = h;
  mock_vinfo.bits_per_pixel = bpp;
  mock_finfo.line_length = line_length;
  memset(mock_screen, 0xAA, sizeof(mock_screen));
  mmap_calls = munmap_calls = close_calls = 0;
  last_mmap_size = last_munmap_size = 0;
}

int main(void) {
  int w = 0, h = 0, d = 0, line = 0;

  // ---- 32bpp, padded row stride ----
  configure(4, 3, 32, 24);
  zero_open(NULL, &w, &h, &d, 1, &line);
  CHECK(w == 4 && h == 3 && d == 4 && line == 24);
  CHECK(strcmp(opened_device, "/dev/fb0") == 0);
  CHECK(mmap_calls == 1 && last_mmap_size == 24 * 3);

  unsigned char fb[4 * 3 * 4];
  for (int y = 0; y < 3; y++) {
    for (int x = 0; x < 4; x++) {
      unsigned char *p = fb + (y * 4 + x) * 4;
      p[0] = (unsigned char)(20 + x * 10 + y);
      p[1] = (unsigned char)(40 + x * 5 + y * 3);
      p[2] = (unsigned char)(60 + x * 2 + y * 7);
      p[3] = (unsigned char)(100 + y);
    }
  }
  CHECK(zero_update(fb, NULL) == 1);
  for (int y = 0; y < 3; y++) {
    for (int x = 0; x < 4; x++) {
      unsigned char *src = fb + (y * 4 + x) * 4;
      unsigned char *dst = mock_screen + y * 24 + x * 4;
      CHECK(dst[0] == src[2]);
      CHECK(dst[1] == src[1]);
      CHECK(dst[2] == src[0]);
      CHECK(dst[3] == 0);
    }
    for (int pad = 16; pad < 24; pad++) {
      CHECK(mock_screen[y * 24 + pad] == 0xAA);
    }
  }

  // ---- Indexed palette + palette reuse ----
  unsigned char idx[4 * 3];
  unsigned char idx2[4 * 3];
  unsigned char pal[256 * 3];
  memset(pal, 0, sizeof(pal));
  pal[0 * 3 + 0] = 255; pal[0 * 3 + 1] = 0;   pal[0 * 3 + 2] = 0;
  pal[1 * 3 + 0] = 0;   pal[1 * 3 + 1] = 255; pal[1 * 3 + 2] = 0;
  pal[2 * 3 + 0] = 0;   pal[2 * 3 + 1] = 0;   pal[2 * 3 + 2] = 255;
  for (int i = 0; i < 4 * 3; i++) {
    idx[i] = (unsigned char)(i % 3);
    idx2[i] = (unsigned char)((i + 1) % 3);
  }
  memset(mock_screen, 0xAA, sizeof(mock_screen));
  CHECK(zero_update(idx, pal) == 1);
  for (int i = 0; i < 4 * 3; i++) {
    int x = i % 4;
    int y = i / 4;
    unsigned char *dst = mock_screen + y * 24 + x * 4;
    int ci = idx[i];
    CHECK(dst[0] == pal[ci * 3 + 2]);
    CHECK(dst[1] == pal[ci * 3 + 1]);
    CHECK(dst[2] == pal[ci * 3 + 0]);
  }
  memset(mock_screen, 0xAA, sizeof(mock_screen));
  CHECK(zero_update(idx2, NULL) == 1);
  for (int i = 0; i < 4 * 3; i++) {
    int x = i % 4;
    int y = i / 4;
    unsigned char *dst = mock_screen + y * 24 + x * 4;
    int ci = idx2[i];
    CHECK(dst[0] == pal[ci * 3 + 2]);
    CHECK(dst[1] == pal[ci * 3 + 1]);
    CHECK(dst[2] == pal[ci * 3 + 0]);
  }
  zero_close();
  CHECK(munmap_calls == 1 && last_munmap_size == 24 * 3 && close_calls == 1);

  // ---- 24bpp, padded row stride ----
  configure(4, 2, 24, 16);
  zero_open("/dev/fb1", &w, &h, &d, 1, &line);
  CHECK(w == 4 && h == 2 && d == 3 && line == 16);
  CHECK(strcmp(opened_device, "/dev/fb1") == 0);
  CHECK(mmap_calls == 1 && last_mmap_size == 16 * 2);
  unsigned char fb24[4 * 2 * 4];
  for (int i = 0; i < 4 * 2; i++) {
    fb24[i * 4 + 0] = (unsigned char)(10 + i * 7);
    fb24[i * 4 + 1] = (unsigned char)(20 + i * 5);
    fb24[i * 4 + 2] = (unsigned char)(30 + i * 3);
    fb24[i * 4 + 3] = 255;
  }
  CHECK(zero_update(fb24, NULL) == 1);
  for (int y = 0; y < 2; y++) {
    for (int x = 0; x < 4; x++) {
      unsigned char *src = fb24 + (y * 4 + x) * 4;
      unsigned char *dst = mock_screen + y * 16 + x * 3;
      CHECK(dst[0] == src[2]);
      CHECK(dst[1] == src[1]);
      CHECK(dst[2] == src[0]);
    }
    for (int pad = 12; pad < 16; pad++) {
      CHECK(mock_screen[y * 16 + pad] == 0xAA);
    }
  }
  zero_close();

  // ---- 16bpp RGB565 ----
  configure(3, 2, 16, 8);
  zero_open(NULL, &w, &h, &d, 1, &line);
  CHECK(w == 3 && h == 2 && d == 2 && line == 8);
  CHECK(mmap_calls == 1 && last_mmap_size == 8 * 2);
  unsigned char fb16[3 * 2 * 4] = {
    255, 0, 0, 255,     0, 255, 0, 255,     0, 0, 255, 255,
    255, 255, 255, 255, 255, 255, 0, 255,  0, 0, 0, 255
  };
  CHECK(zero_update(fb16, NULL) == 1);
  const unsigned char expected16[6 * 2] = {
    0x00, 0xF8,  0xE0, 0x07,  0x1F, 0x00,
    0xFF, 0xFF,  0xE0, 0xFF,  0x00, 0x00
  };
  for (int y = 0; y < 2; y++) {
    for (int b = 0; b < 6; b++) {
      CHECK(mock_screen[y * 8 + b] == expected16[y * 6 + b]);
    }
    CHECK(mock_screen[y * 8 + 6] == 0xAA);
    CHECK(mock_screen[y * 8 + 7] == 0xAA);
  }
  zero_close();
  CHECK(munmap_calls == 1 && close_calls == 1);

  TEST_SUMMARY("linuxfb");
}
