#include "test_util.h"
#include <string.h>
#include "../../src/c/png/zero.h"

int main(void) {
  unsigned int c = MAKE_RGBA(0x12, 0x34, 0x56, 0x78);
  CHECK(GET_RED(c) == 0x12);
  CHECK(GET_GREEN(c) == 0x34);
  CHECK(GET_BLUE(c) == 0x56);
  CHECK(GET_ALPHA(c) == 0x78);

  unsigned int rgb = MAKE_RGB(0x12, 0x34, 0x56);
  CHECK(GET_RED(rgb) == 0x12);
  CHECK(GET_GREEN(rgb) == 0x34);
  CHECK(GET_BLUE(rgb) == 0x56);

  // A very long title must be truncated, not overflow `filename`.
  char long_title[1500];
  memset(long_title, 'A', sizeof(long_title) - 1);
  long_title[sizeof(long_title) - 1] = 0;
  zero_open(long_title, 1, 1, 3, 1);
  CHECK(strlen(filename) == sizeof(filename) - 1);
  CHECK(filename[sizeof(filename) - 1] == 0);

  // RGB output, scaled 2x.
  unsigned char fb_rgb[2 * 2 * 3] = {
    255, 0, 0,     0, 255, 0,
    0, 0, 255,     10, 20, 30
  };
  zero_open("png_rgb.png", 2, 2, 3, 2);
  CHECK(zero_update(fb_rgb, NULL) == 1);

  // RGBA output.
  unsigned char fb_rgba[2 * 2 * 4] = {
    100, 0, 0, 255,     0, 100, 0, 128,
    0, 0, 100, 64,      10, 20, 30, 200
  };
  zero_open("png_rgba.png", 2, 2, 4, 1);
  CHECK(zero_update(fb_rgba, NULL) == 1);

  // Indexed mode with no palette must fail safely instead of reading OOB.
  unsigned char idx[4] = { 0, 1, 2, 3 };
  zero_open("png_indexed.png", 2, 2, 1, 1);
  CHECK(zero_update(idx, NULL) == 0);

  // Indexed mode with palette, then palette reuse when NULL is passed.
  unsigned char pal[256 * 3];
  memset(pal, 0, sizeof(pal));
  pal[0 * 3 + 0] = 255; pal[0 * 3 + 1] = 0;   pal[0 * 3 + 2] = 0;
  pal[1 * 3 + 0] = 0;   pal[1 * 3 + 1] = 255; pal[1 * 3 + 2] = 0;
  pal[2 * 3 + 0] = 0;   pal[2 * 3 + 1] = 0;   pal[2 * 3 + 2] = 255;
  pal[3 * 3 + 0] = 10;  pal[3 * 3 + 1] = 20;  pal[3 * 3 + 2] = 30;
  CHECK(zero_update(idx, pal) == 1);
  unsigned char idx2[4] = { 3, 2, 1, 0 };
  CHECK(zero_update(idx2, NULL) == 1);

  // Opening a new output must reset the cached palette.
  zero_open("png_indexed_guard.png", 2, 2, 1, 1);
  CHECK(zero_update(idx, NULL) == 0);

  TEST_SUMMARY("png");
}
