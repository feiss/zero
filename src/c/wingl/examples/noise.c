#include "../zero.h"

unsigned char fb[320 * 200 * 4];

void main(void) {
  zero_open("Zero wingl - Noise example", 320, 200, 4, 2);
  while (1) {
    for (int i = 0; i < 320 * 200 * 4; i++) {
      fb[i] = rand() % 256;
    }
    zero_update(fb, NULL);
  }
}
