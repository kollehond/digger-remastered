/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* In-game menu opened by the Xbox (Guide) button. NOT the console dashboard
   (libxenon runs without the Xbox OS): a small overlay drawn with Digger's
   own font. The game and its clock are frozen while it is open.

     RESUME / NEW GAME / MUSIC volume / SOUND volume / EXIT TO AURORA / POWER OFF

   Up/down select, left/right change a slider, A selects, B or the Xbox
   button resumes. NEW GAME, EXIT and POWER OFF ask you to press A a second time. */
#include <stdio.h>
#include <string.h>
#include "def.h"
#include "xenon_plat.h"

extern void (*gwrite)(Sint4 x, Sint4 y, Sint4 ch, Sint4 c);
extern void xv_save(void), xv_restore(void), xv_flush_now(void);
extern void xv_fillrect(int x, int y, int w, int h, int color);
extern int  xv_cidx(int c);
extern bool escape;
extern bool started;                 /* TRUE while a game is running, FALSE on the title */

int xenon_newgame = 0;               /* read by the title loop in main.c */

enum { R_RESUME, R_NEW, R_MUSIC, R_SOUND, R_EXIT, R_POWER, R_COUNT };
static const char *label[R_COUNT] =
  {"RESUME", "NEW GAME", "MUSIC", "SOUND", "EXIT TO AURORA", "POWER OFF"};

#define ROW_Y(i) (60 + (i) * 20)     /* 320x200 coordinates; glyphs are 12 high */

static void text(int x, int y, const char *s, int c)
{
  for (; *s; s++, x += 12) gwrite(x, y, *s, c);
}

static void slider(int row, int pct, int col)
{
  int k, n = pct / 10, c = xv_cidx(col);
  char num[8];
  for (k = 0; k < 10; k++) {
    int x = 236 + k * 20, y = ROW_Y(row) * 2 + 4;        /* 640x400 coordinates */
    xv_fillrect(x, y, 16, 16, c);
    if (k >= n) xv_fillrect(x + 3, y + 3, 10, 10, 0);    /* hollow = empty */
  }
  sprintf(num, "%d", pct);
  text(226, ROW_Y(row), "   ", 0);
  text(226, ROW_Y(row), num, col);
}

static void draw(int sel, int confirm)
{
  int i;
  xv_fillrect(80, 56, 480, 320, xv_cidx(2));              /* border */
  xv_fillrect(86, 62, 468, 308, 0);                       /* panel  */
  text(106, 36, "XBOX MENU", 3);
  for (i = 0; i < R_COUNT; i++) {
    int col = (i == sel) ? 3 : 1;
    if (i == R_MUSIC)      { text(52, ROW_Y(i), label[i], col); slider(i, xs_get_music(), col); }
    else if (i == R_SOUND) { text(52, ROW_Y(i), label[i], col); slider(i, xs_get_sound(), col); }
    else if (i == confirm) { const char *t = "PRESS A AGAIN"; text(160 - (int)strlen(t) * 6, ROW_Y(i), t, 2); }
    else                   text(160 - (int)strlen(label[i]) * 6, ROW_Y(i), label[i], col);
  }
  xv_flush_now();
}

void xenon_menu(void)
{
  unsigned long long hz = xp_tb_hz();
  unsigned long long t0 = xp_ticks();
  unsigned long long guard_until = t0 + hz * 4 / 10;      /* ignore close buttons 400 ms */
  unsigned long long rep_next = 0;
  int sel = R_RESUME, confirm = -1, done = 0, action = -1, changed = 0, prevx = 0;
  xpad last[2];            /* last REAL reading per pad: "no new data" is not "released" */
  int armed[7] = {0}, prev[7] = {0};   /* up down left right a b guide */
  int i;
  memset(last, 0, sizeof last);
  xv_save();
  while (!done) {
    int cur[7] = {0}, dx;
    unsigned long long now;
    for (i = 0; i < 2; i++) {
      xpad p;
      xp_poll_pad(i, &p);
      if (p.connected) last[i] = p;
      cur[0] |= last[i].up;   cur[1] |= last[i].down;
      cur[2] |= last[i].left; cur[3] |= last[i].right;
      cur[4] |= last[i].a;    cur[5] |= last[i].b;
      cur[6] |= last[i].guide;
    }
    now = xp_ticks();
    for (i = 0; i < 7; i++) if (!cur[i]) armed[i] = 1;    /* act only after seen released */
#define PRESSED(k) (cur[k] && !prev[k] && armed[k])
    if (PRESSED(0)) { sel = (sel + R_COUNT - 1) % R_COUNT; confirm = -1; }
    if (PRESSED(1)) { sel = (sel + 1) % R_COUNT;           confirm = -1; }

    /* sliders: left/right, with auto-repeat while held */
    dx = (cur[3] && armed[3] ? 1 : 0) - (cur[2] && armed[2] ? 1 : 0);
    if ((sel == R_MUSIC || sel == R_SOUND) && dx) {
      int fire = 0;
      if (dx != prevx)            { fire = 1; rep_next = now + hz * 35 / 100; }
      else if (now >= rep_next)   { fire = 1; rep_next = now + hz / 10; }
      if (fire) {
        int music = (sel == R_MUSIC);
        int v = (music ? xs_get_music() : xs_get_sound()) + dx * 10;
        if (v < 0) v = 0; if (v > 100) v = 100;
        if (v != (music ? xs_get_music() : xs_get_sound())) {
          if (music) xs_set_music(v); else xs_set_sound(v);
          changed = 1;
          xs_preview(music);
        }
      }
    }
    prevx = dx;

    if (PRESSED(4)) {                                       /* A */
      if (sel == R_RESUME) { action = R_RESUME; done = 1; }
      else if (sel == R_NEW || sel == R_EXIT || sel == R_POWER) {
        if (confirm == sel) { action = sel; done = 1; }
        else confirm = sel;                                 /* ask first */
      }
    }
    if ((PRESSED(5) || PRESSED(6)) && now > guard_until) { action = R_RESUME; done = 1; }
    for (i = 0; i < 7; i++) prev[i] = cur[i];
    draw(sel, confirm);
    xs_silence();
    xp_delay_ms(16);
  }
  if (changed) xs_save_volumes();
  if (action == R_EXIT)  xp_reboot();                       /* see README: boots the dashboard */
  if (action == R_POWER) xp_shutdown();
  if (action == R_NEW) {
    xenon_newgame = 1;                                      /* title loop starts a fresh game */
    if (started) escape = TRUE;                             /* end the running game, as Back does */
  }
  xv_restore();
  xv_flush_now();
  xk_flush();
  xenon_clock_skip(xp_ticks() - t0);
}
