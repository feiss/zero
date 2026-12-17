#include "../zero.hpp"

int main() {
  const int w = 320;
  const int h = 200;
  static unsigned char fb[w * h * 3];
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      int i = (y * w + x) * 3;
      fb[i + 0] = (unsigned char)(x * 255 / (w - 1));
      fb[i + 1] = (unsigned char)(y * 255 / (h - 1));
      fb[i + 2] = 64;
    }
  }
  zero_open("gradient.png", w, h, 3, 1);
  zero_update(fb);
  zero_close();
  return 0;
}
