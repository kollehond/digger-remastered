/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Digger Remastered - Xbox 360 port: controller -> synthetic DOS scancodes.
   The core's non-Windows path expects make/break scancodes through
   processkey() plus ASCII-ish codes through getkey(); we generate both. */
#include <stdlib.h>
#include "def.h"
#include "input.h"
#include "xenon_plat.h"

extern void processkey(Uint4 key);
extern bool start;

/* {make, break, press-code pushed to the key buffer} per direction/fire */
typedef struct { int make, brk, ext; } kmap;
static const kmap p1map[5] = {   /* right up left down fire */
  {0x4d,0xcd,0x14d},{0x48,0xc8,0x148},{0x4b,0xcb,0x14b},{0x50,0xd0,0x150},{0x3b,0xbb,0x13b}};
static const kmap p2map[5] = {
  {31,159,83},{17,145,87},{30,158,65},{44,172,90},{15,143,9}};

static int prev[2][5];
static int prevbtn[2][6];       /* y back lb rb start b */
static unsigned xk_edges;       /* bit0 up,1 down,2 A,3 B  (for initials picker) */

void xk_release_all(void)
{
  int p, i;
  for (p = 0; p < 2; p++) {
    const kmap *m = p ? p2map : p1map;
    for (i = 0; i < 5; i++) {
      if (prev[p][i]) processkey((Uint4)m[i].brk);
      prev[p][i] = 0;
    }
  }
  for (p = 0; p < 6; p++) prevbtn[0][p] = 0;
  xk_edges = 0;
}

unsigned xk_take_edges(void) { unsigned e = xk_edges; xk_edges = 0; return e; }

void xk_poll(void)
{
  int p, i;
  for (p = 0; p < 2; p++) {
    xpad pd;
    int cur[5], btn[6];
    const kmap *m = p ? p2map : p1map;
    xp_poll_pad(p, &pd);
    if (!pd.connected) continue;
    {
      static int pguide[2];
      if (pd.guide && !pguide[p]) {
        pguide[p] = 1;
        xenon_menu();
        xk_release_all();
        return;
      }
      pguide[p] = pd.guide;
    }
    cur[0] = pd.right; cur[1] = pd.up; cur[2] = pd.left; cur[3] = pd.down;
    cur[4] = pd.x;              /* fire = X only (A is menu/confirm) */
    for (i = 0; i < 5; i++) {
      if (cur[i] && !prev[p][i]) { processkey((Uint4)m[i].make); xk_push(m[i].ext); }
      if (!cur[i] && prev[p][i])   processkey((Uint4)m[i].brk);
      prev[p][i] = cur[i];
    }
    /* player-1 pad also drives menu actions */
    if (p == 0) {
      static int pu, pdn, pa, pb;
      if (pd.up   && !pu)  xk_edges |= 1;
      if (pd.down && !pdn) xk_edges |= 2;
      if (pd.a    && !pa)  xk_edges |= 4;
      if (pd.b    && !pb)  xk_edges |= 8;
      pu = pd.up; pdn = pd.down; pa = pd.a; pb = pd.b;
    }
    btn[0] = pd.y; btn[1] = pd.back; btn[2] = pd.lb; btn[3] = pd.rb;
    btn[4] = pd.start; btn[5] = pd.b;
    if (p == 0) {
      static const int code[6] = {32 /*pause*/, 324 /*exit*/, 321 /*music*/,
                                  323 /*sound*/, 13 /*start*/, 27 /*esc*/};
      for (i = 0; i < 6; i++) {
        if (btn[i] && !prevbtn[0][i]) xk_push(code[i]);
        prevbtn[0][i] = btn[i];
      }
    }
  }
}

/* Initials entry without a keyboard: d-pad up/down cycles, A accepts, B = backspace.
   Called from scores.c getinitial() when built with XENON. */
extern void (*gwrite)(Sint4 x,Sint4 y,Sint4 ch,Sint4 c);
Sint4 xenon_getinitial(Sint4 x, Sint4 y)
{
  static const char set[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.";
  int idx = 0, n = (int)sizeof(set) - 1;
  unsigned e;
  xk_take_edges();
  for (;;) {
    gwrite(x, y, set[idx], 3);
    for (;;) {
      xenon_pump();
      e = xk_take_edges();
      if (e) break;
      xp_delay_ms(5);
    }
    if (e & 1) idx = (idx + n - 1) % n;
    if (e & 2) idx = (idx + 1) % n;
    if (e & 4) return set[idx];
    if (e & 8) return 8;
  }
}
