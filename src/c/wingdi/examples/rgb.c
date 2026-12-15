#include "../zero.h"


unsigned char fb[256 * 256 * 3];

void main(void) {
  unsigned char *p = fb;

  for(int y = 0; y < 256; y++) {
    for(int x = 0; x < 256; x++) {
      p[0] = y;
      p[1] = x;
      p[2] = 255 - x;
      p += 3;
    }
  }

  zero_open("Zero wingdi - RGB example", 256, 256, 3, 2);

  while(1) {
    zero_update(fb, NULL);
  }
}
