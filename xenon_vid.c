/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Digger Remastered - Xbox 360 port: video.
   Drawing routines ported from win_vid.c. The game draws into a 640x400
   8-bit indexed back buffer (each Digger pixel is doubled); xenon_pump()
   converts it through the current palette and hands it to xp_present(). */
#include <string.h>
#include "def.h"
#include "hardware.h"
#include "sprite.h"
#include "xenon_plat.h"
#include "xenon_pal.h"

extern Uint3 *ascii2vga[], *ascii2cga[], *vgatable[], *cgatable[];
extern const unsigned char vga_title_data[], cga_title_data[];
extern void (*ginit)(void), (*gpal)(Sint4), (*ginten)(Sint4), (*gclear)(void);

#define W 640
#define H 400
static unsigned char back[W * H];
static int cur_pal = 0, cur_int = 0, cga_mode = 0;
int xv_dirty = 1;

/* ARGB frame for the presenter; called from xenon_pump() */
void xv_present_if_dirty(void)
{
  static unsigned int frame[W * H];
  const unsigned int *pal;
  int i;
  if (!xv_dirty) return;
  xv_dirty = 0;
  pal = (cga_mode ? cga16_pals : vga16_pals)[cur_pal * 2 + cur_int];
  for (i = 0; i < W * H; i++) frame[i] = pal[back[i] & 15];
  xp_present(frame);
}

static void blit_title(const unsigned char *d)
{
  int i;
  for (i = 0; i < W * H / 2; i++) {
    back[i * 2]     = d[i] >> 4;
    back[i * 2 + 1] = d[i] & 15;
  }
  xv_dirty = 1;
}

void vgainit(void) { cga_mode = 0; xv_dirty = 1; }
void cgainit(void) { cga_mode = 1; xv_dirty = 1; }
void vgaclear(void) { memset(back, 0, sizeof back); xv_dirty = 1; }
void cgaclear(void) { vgaclear(); }
void vgapal(Sint4 pal) { cur_pal = pal & 1; xv_dirty = 1; }
void cgapal(Sint4 pal) { vgapal(pal); }
void vgainten(Sint4 inten) { cur_int = inten & 1; xv_dirty = 1; }
void cgainten(Sint4 inten) { vgainten(inten); }
void vgatitle(void) { blit_title(vga_title_data); }
void cgatitle(void) { blit_title(cga_title_data); }

Sint4 vgagetpix(Sint4 x, Sint4 y)
{
  Sint4 rval = 0;
  Uint4 xi, yi;
  if (x > 319 || y > 199) return 0xff;
  for (yi = 0; yi < 2; yi++)
    for (xi = 0; xi < 8; xi++)
      if (back[(y * 2 + yi) * W + x * 2 + xi]) rval |= 0x80 >> xi;
  return rval & 0xee;
}
Sint4 cgagetpix(Sint4 x, Sint4 y) { return vgagetpix(x, y); }

void vgawrite(Sint4 x, Sint4 y, Sint4 ch, Sint4 c)
{
  int yi, xi, color;
  ch -= 32;
  if (ch < 0x5f) {
    if (ascii2vga[ch]) {
      for (yi = 0; yi < 24; yi++)
        for (xi = 0; xi < 24; xi++) {
          if (xi & 1) color = ascii2vga[ch][yi * 12 + (xi >> 1)] & 0x0F;
          else        color = ascii2vga[ch][yi * 12 + (xi >> 1)] >> 4;
          if (color == 10) {
            if (c == 2) color = 12;
            else if (c == 3) color = 14;
          } else if (color == 12) {
            if (c == 1) color = 2;
            else if (c == 2) color = 4;
            else if (c == 3) color = 6;
          }
          back[(y * 2 + yi) * W + x * 2 + xi] = (unsigned char)color;
        }
    } else
      for (yi = 0; yi < 24; yi++) memset(&back[(y * 2 + yi) * W + x * 2], 0, 24);
  }
  xv_dirty = 1;
}

void cgawrite(Sint4 x, Sint4 y, Sint4 ch, Sint4 c)
{
  int yi, xi, color;
  ch -= 32;
  if (ch < 0x5f) {
    if (ascii2cga[ch]) {
      for (yi = 0; yi < 12; yi++)
        for (xi = 0; xi < 12; xi++) {
          unsigned char *d = &back[(y * 2 + yi * 2) * W + x * 2 + xi * 2];
          if (xi & 1) color = ascii2cga[ch][yi * 6 + (xi >> 1)] & 0x0F;
          else        color = ascii2cga[ch][yi * 6 + (xi >> 1)] >> 4;
          color &= c;
          d[0] = d[1] = d[W] = d[W + 1] = (unsigned char)color;
        }
    } else
      for (yi = 0; yi < 24; yi++) memset(&back[(y * 2 + yi) * W + x * 2], 0, 24);
  }
  xv_dirty = 1;
}

void vgaputim(Sint4 x, Sint4 y, Sint4 ch, Sint4 w, Sint4 h)
{
  unsigned char *src = vgatable[ch * 2], *mask = vgatable[ch * 2 + 1];
  unsigned char *dst = &back[y * 2 * W + x * 2], *end = back + W * H;
  long plane_off = (long)w * h * 2;
  int row, col, i, plane, color;
  for (row = 0; row < h * 2; row++) {
    for (col = 0; col < w; col++) {
      for (i = 0; i < 8; i++) {
        if (!((*mask) & (0x80 >> i))) {
          color = 0;
          for (plane = 0; plane < 4; plane++)
            color |= (((*(src + plane * plane_off)) << i) & 0x80) >> (4 + plane);
          if (dst < end) *dst = (unsigned char)color;
        }
        dst++;
      }
      src++; mask++;
    }
    dst += W - w * 8;
  }
  xv_dirty = 1;
}

void cgaputim(Sint4 x, Sint4 y, Sint4 ch, Sint4 w, Sint4 h)
{
  unsigned char *src = cgatable[ch * 2], *mask = cgatable[ch * 2 + 1];
  unsigned char *dst = &back[y * 2 * W + x * 2], *end = back + W * H;
  int row, col, i, color;
  for (row = 0; row < h; row++) {
    for (col = 0; col < w; col++) {
      for (i = 0; i < 4; i++) {
        if (!((*mask) & (0xC0 >> (i * 2)))) {
          color = ((*src) >> (6 - i * 2)) & 3;
          if (dst < end) dst[0] = dst[1] = dst[W] = dst[W + 1] = (unsigned char)color;
        }
        dst += 2;
      }
      src++; mask++;
    }
    dst += W * 2 - w * 8;
  }
  xv_dirty = 1;
}

void vgaputi(Sint4 x, Sint4 y, Uint3 *p, Sint4 w, Sint4 h)
{
  int i;
  for (i = 0; i < h * 2; i++)
    if (y * 2 + i < H) memcpy(&back[(y * 2 + i) * W + x * 2], p + (long)i * w * 8, (size_t)w * 8);
  xv_dirty = 1;
}
void vgageti(Sint4 x, Sint4 y, Uint3 *p, Sint4 w, Sint4 h)
{
  int i;
  for (i = 0; i < h * 2; i++)
    if (y * 2 + i < H) memcpy(p + (long)i * w * 8, &back[(y * 2 + i) * W + x * 2], (size_t)w * 8);
}
void cgaputi(Sint4 x, Sint4 y, Uint3 *p, Sint4 w, Sint4 h) { vgaputi(x, y, p, w, h); }
void cgageti(Sint4 x, Sint4 y, Uint3 *p, Sint4 w, Sint4 h) { vgageti(x, y, p, w, h); }

/* ---- helpers for the in-game menu overlay ---- */
static unsigned char saved[W * H];
void xv_save(void)    { memcpy(saved, back, sizeof back); }
void xv_restore(void) { memcpy(back, saved, sizeof back); xv_dirty = 1; }
void xv_fillrect(int x, int y, int w, int h, int color)   /* 640x400 coords */
{
  int r;
  for (r = 0; r < h; r++)
    if (y + r >= 0 && y + r < H) memset(&back[(y + r) * W + x], color, (size_t)w);
  xv_dirty = 1;
}
void xv_flush_now(void) { xv_dirty = 1; xv_present_if_dirty(); }

/* Digger text colour class (1 green, 2 red, 3 yellow) -> palette index for fills */
int xv_cidx(int c)
{
  static const int vga[4] = {0, 10, 12, 14};
  return cga_mode ? (c & 3) : vga[c & 3];
}
