#pragma once

void zero_open(char *device, int *w, int *h, int *d, int s, int *line);
int  zero_update(void *fb, void *pal);
void zero_close(void);

#define MAKE_RGB(r,g,b) (((b)<<16) | ((g)<<8) | (r))
#define MAKE_RGBA(r,g,b,a) (((a)<<24) | ((b)<<16) | ((g)<<8) | (r))

// implementation
// from https://stackoverflow.com/questions/4996777/paint-pixels-to-screen-via-linux-framebuffer?noredirect=1

#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <fcntl.h>
#include <linux/fb.h>
#include <sys/mman.h>
#include <sys/ioctl.h>

static int width, height, depth, scale;
static void *active_pal = 0;
static int fbfd = -1;
static long int screensize = 0;
static int line_length = 0;
static char *fbp = 0;
static struct fb_var_screeninfo vinfo;
static struct fb_fix_screeninfo finfo;


void zero_open(char *device, int *w, int *h, int *d, int s, int *line) {

    fbfd = open(device ? device : "/dev/fb0", O_RDWR);
    if (fbfd == -1) { perror("Error: cannot open framebuffer device"); exit(1); }

    if (ioctl(fbfd, FBIOGET_FSCREENINFO, &finfo) == -1) {
        perror("Error reading fixed information");
        exit(2);
    }

    if (ioctl(fbfd, FBIOGET_VSCREENINFO, &vinfo) == -1) {
        perror("Error reading variable information");
        exit(3);
    }

    width = *w = vinfo.xres_virtual;
    height = *h = vinfo.yres_virtual;
    depth = *d = vinfo.bits_per_pixel / 8;
    line_length = finfo.line_length;
    *line = line_length;
    scale = s <= 0 ? 1 : s;
    active_pal = 0;

    screensize = (long int)line_length * height;

    fbp = (char *)mmap(0, screensize, PROT_READ | PROT_WRITE, MAP_SHARED, fbfd, 0);
    if (fbp == MAP_FAILED) {
        perror("Error: failed to map framebuffer device to memory");
        exit(4);
    }
}


int zero_update(void *fb, void *pal) {
  int bpp = vinfo.bits_per_pixel;
  if (!fbp) return 0;
  if (bpp != 32 && bpp != 24 && bpp != 16) return 0;

  active_pal = pal ? pal : active_pal;
  unsigned char *palette = (unsigned char *)active_pal;
  unsigned char *userfb = (unsigned char *)fb;
  int bytes = bpp / 8;

  for (int y = 0; y < height; y++) {
    unsigned char *line = (unsigned char *)fbp +
      (vinfo.yoffset + y) * line_length +
      vinfo.xoffset * bytes;

    for (int x = 0; x < width; x++) {
      unsigned char r, g, b;
      if (palette) {
        unsigned char idx = userfb[y * width + x];
        r = palette[idx * 3 + 0];
        g = palette[idx * 3 + 1];
        b = palette[idx * 3 + 2];
      } else {
        unsigned char *p = userfb + (y * width + x) * 4;
        r = p[0];
        g = p[1];
        b = p[2];
      }

      if (bpp == 32) {
        line[x * 4 + 0] = b;
        line[x * 4 + 1] = g;
        line[x * 4 + 2] = r;
        line[x * 4 + 3] = 0;
      } else if (bpp == 24) {
        line[x * 3 + 0] = b;
        line[x * 3 + 1] = g;
        line[x * 3 + 2] = r;
      } else {
        unsigned short pixel =
          (unsigned short)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
        line[x * 2 + 0] = (unsigned char)(pixel & 0xFF);
        line[x * 2 + 1] = (unsigned char)((pixel >> 8) & 0xFF);
      }
    }
  }
  return 1;
}

void zero_close(void){
  if (fbp) {
    munmap(fbp, screensize);
    fbp = 0;
  }
  if (fbfd >= 0) {
    close(fbfd);
    fbfd = -1;
  }
  active_pal = 0;
}
