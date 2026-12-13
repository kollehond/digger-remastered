/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Digger Remastered - Xbox 360 port: timing, keyboard buffer, DOS-hardware
   stand-ins. Replaces what dospc.asm / win_sys.c provided. */
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "def.h"
#include "hardware.h"
#include "xenon_plat.h"

/* ---------- time ----------
   The core wants a 1,193,181 Hz free-running counter (PC timer rate). */
static unsigned long long clock_skip = 0;
void xenon_clock_skip(unsigned long long t) { clock_skip += t; }

Uint5 gethrt(void)
{
  unsigned long long t = xp_ticks() - clock_skip;
  unsigned long long hz = xp_tb_hz();
  unsigned long long sec = t / hz, rem = t % hz;
  return (Uint5)(sec * 1193181ull + (rem * 1193181ull) / hz);
}
Sint5 getlrt(void) { return (Sint5)gethrt(); }
Sint5 getkips(void) { return 0; }
void  inittimer(void) { }
void  olddelay(Sint4 t) { (void)t; }

/* ---------- keyboard buffer (ASCII-ish codes, as getkey() would return) ---------- */
#define KQ 64
static int kq[KQ], kqh = 0, kqt = 0;
void xk_push(int code)
{
  int n = (kqt + 1) % KQ;
  if (n != kqh) { kq[kqt] = code; kqt = n; }
}
void xk_flush(void) { kqh = kqt = 0; }
bool kbhit(void) { xenon_pump(); return kqh != kqt; }
Sint4 getkey(void)
{
  for (;;) {
    xenon_pump();
    if (kqh != kqt) { int c = kq[kqh]; kqh = (kqh + 1) % KQ; return (Sint4)c; }
    xp_delay_ms(1);
  }
}
void initkeyb(void) { kqh = kqt = 0; }
void restorekeyb(void) { }

/* ---------- screen / misc hooks the core calls ---------- */
void gretrace(void) { xenon_pump(); }
void graphicsoff(void) { }
void do_windows_events(void) { xenon_pump(); }
int  ChangeCoopLevel(void) { return 0; }

/* ---------- PC-speaker (device 0) stand-ins: never used, device 1 is forced ---------- */
void s0initint8(void) { }
void s0restoreint8(void) { }
void s0soundoff(void) { }
void s0setspkrt2(void) { }
void s0settimer0(Uint4 t) { (void)t; }
void s0timer0(Uint4 t) { (void)t; }
void s0settimer2(Uint4 t) { (void)t; }
void s0timer2(Uint4 t) { (void)t; }
void s0soundkillglob(void) { }
/* interrupt install/remove: sound is driven from the main loop instead */
void s1initint8(void) { }
void s1restoreint8(void) { }

char *strupr(char *s)
{
  char *p;
  for (p = s; *p; p++) *p = (char)toupper((unsigned char)*p);
  return s;
}
