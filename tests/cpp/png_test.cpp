#include "../c/test_util.h"
#include "../../src/cpp/png/zero.hpp"

int main() {
  CHECK(MAKE_RGB(0x12, 0x34, 0x56) != 0);
  CHECK(MAKE_RGBA(0x12, 0x34, 0x56, 0x78) != 0);

  unsigned char fb_rgb[2 * 2 * 3] = {
    255, 0, 0,    0, 255, 0,
    0, 0, 255,    10, 20, 30
  };
  zero_open("cpp_png_rgb.png", 2, 2, 3, 2);
  CHECK(zero_update(fb_rgb) == 1);

  unsigned char fb_rgba[2 * 2 * 4] = {
    100, 0, 0, 255,   0, 100, 0, 128,
    0, 0, 100, 64,    10, 20, 30, 200
  };
  zero_open("cpp_png_rgba.png", 2, 2, 4, 1);
  CHECK(zero_update(fb_rgba) == 1);

  unsigned char pal[256 * 3];
  memset(pal, 0, sizeof(pal));
  pal[0 * 3 + 0] = 255; pal[0 * 3 + 1] = 0;   pal[0 * 3 + 2] = 0;
  pal[1 * 3 + 0] = 0;   pal[1 * 3 + 1] = 255; pal[1 * 3 + 2] = 0;
  pal[2 * 3 + 0] = 0;   pal[2 * 3 + 1] = 0;   pal[2 * 3 + 2] = 255;
  pal[3 * 3 + 0] = 10;  pal[3 * 3 + 1] = 20;  pal[3 * 3 + 2] = 30;
  unsigned char idx[4] = { 0, 1, 2, 3 };
  unsigned char idx2[4] = { 3, 2, 1, 0 };
  zero_open("cpp_png_indexed.png", 2, 2, 1, 1);
  CHECK(zero_update(idx) == 0);
  CHECK(zero_update(idx, pal) == 1);
  CHECK(zero_update(idx2) == 1);

  zero_open("cpp_png_guard.png", 2, 2, 1, 1);
  CHECK(zero_update(idx) == 0);

  TEST_SUMMARY("cpp");
}
