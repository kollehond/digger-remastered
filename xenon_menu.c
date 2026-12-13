/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Digger Remastered - Xbox 360 port: in-game menu opened by the Xbox (Guide)
   button. This is NOT the console dashboard (libxenon runs without the Xbox
   OS); it is a small overlay drawn with Digger's own font. The game is frozen
   while it is open and Digger's clock is held so nothing jumps on resume. */
#include <string.h>
#include "def.h"
#include "xenon_plat.h"

extern void (*gwrite)(Sint4 x, Sint4 y, Sint4 ch, Sint4 c);
extern void xv_save(void), xv_restore(void), xv_flush_now(void);
extern void xv_fillrect(int x, int y, int w, int h, int color);
extern void xs_silence(void);

static void text(int x, int y, const char *s, int c)
{
  for (; *s; s++, x += 12) gwrite(x, y, *s, c);
}

static void draw(int sel)
{
  static const char *items[3] = {"RESUME", "REBOOT", "POWER OFF"};
  int i;
  xv_fillrect(144, 80, 352, 240, 2);          /* border */
  xv_fillrect(150, 86, 340, 228, 0);          /* panel  */
  text(106, 52, "XBOX MENU", 3);
  for (i = 0; i < 3; i++)
    text(160 - (int)strlen(items[i]) * 6, 88 + i * 20, items[i], i == sel ? 3 : 1);
  xv_flush_now();
}

void xenon_menu(void)
{
  unsigned long long t0 = xp_ticks();
  unsigned long long guard_until = t0 + xp_tb_hz() * 4 / 10;   /* 400 ms */
  int sel = 0, done = 0, action = 0;
  /* Last REAL reading per pad. A poll with no new data must not count as
     "buttons released" (that made the menu close itself). */
  xpad last[2];
  /* armed[]: a button only acts after it has been seen released */
  int armed[5] = {0, 0, 0, 0, 0};            /* up down a b guide */
  int prev[5]  = {0, 0, 0, 0, 0};
  int i;
  memset(last, 0, sizeof last);
  xv_save();
  while (!done) {
    int cur[5] = {0, 0, 0, 0, 0};
    for (i = 0; i < 2; i++) {
      xpad p;
      xp_poll_pad(i, &p);
      if (p.connected) last[i] = p;
      cur[0] |= last[i].up;   cur[1] |= last[i].down;
      cur[2] |= last[i].a;    cur[3] |= last[i].b;
      cur[4] |= last[i].guide;
    }
    for (i = 0; i < 5; i++) if (!cur[i]) armed[i] = 1;     /* seen released */
#define PRESSED(k) (cur[k] && !prev[k] && armed[k])
    if (PRESSED(0)) sel = (sel + 2) % 3;
    if (PRESSED(1)) sel = (sel + 1) % 3;
    if (PRESSED(2)) { action = sel; done = 1; }
    if ((PRESSED(3) || PRESSED(4)) && xp_ticks() > guard_until) { action = 0; done = 1; }
    for (i = 0; i < 5; i++) prev[i] = cur[i];
    draw(sel);
    xs_silence();
    xp_delay_ms(16);
  }
  if (action == 1) xp_reboot();
  if (action == 2) xp_shutdown();
  xv_restore();
  xv_flush_now();
  xk_flush();
  xenon_clock_skip(xp_ticks() - t0);
}
