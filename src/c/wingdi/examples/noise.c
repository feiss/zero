#define FPS_COUNTER
#include "../zero.h"

unsigned char fb[256 * 256 * 3];

static int noise;
static int carry;
static int seed = 0x12345;

void main(void) {

  zero_open("Zero wingdi - Noise example", 256, 256, 3, 2);

  unsigned char *p;
  int i;
  while(1) {
    p = fb;
    for(i = 0; i < 256 * 256; i++) {
      noise = seed;
      noise >>= 3;
      noise ^= seed;
      carry = noise & 1;
      noise >>= 1;
      seed >>= 1;
      seed |= (carry << 30);
      noise &= 0xFF;

      p[0] = noise;
      p[1] = noise;
      p[2] = noise;
      p += 3;
    }
    zero_update(fb, NULL);
  }
}

