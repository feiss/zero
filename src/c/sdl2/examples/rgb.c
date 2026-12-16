#include "../zero.h"

void main(void) {
  int w = 256, h = 256;
  unsigned char *fb = (unsigned char *)malloc(w * h * 3);
  for (int y = 0; y < h; y++) {
    for (int x = 0; x < w; x++) {
      unsigned char *p = fb + (y * w + x) * 3;
      p[0] = y;
      p[1] = x;
      p[2] = 255 - x;
    }
  }
  zero_open("Zero SDL2 - RGB example", w, h, 3, 2);
  while (zero_update(fb, NULL)) {}
  zero_close();
  free(fb);
}
