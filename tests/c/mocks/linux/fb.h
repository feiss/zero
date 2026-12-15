#ifndef MOCK_LINUX_FB_H
#define MOCK_LINUX_FB_H

struct fb_fix_screeninfo {
  char id[16];
  unsigned long smem_start;
  unsigned int smem_len;
  unsigned int type;
  unsigned int type_aux;
  unsigned int visual;
  unsigned short xpanstep;
  unsigned short ypanstep;
  unsigned short ywrapstep;
  unsigned int line_length;
};

struct fb_var_screeninfo {
  unsigned int xres;
  unsigned int yres;
  unsigned int xres_virtual;
  unsigned int yres_virtual;
  unsigned int xoffset;
  unsigned int yoffset;
  unsigned int bits_per_pixel;
};

#define FBIOGET_VSCREENINFO 0x4600
#define FBIOGET_FSCREENINFO 0x4602

#endif
