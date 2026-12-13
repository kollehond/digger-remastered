/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Digger Remastered - Xbox 360 port: entry point and the pump that glues
   video, controllers and audio into the core's polling loops. */
#include <stdlib.h>
#include <unistd.h>
#include "xenon_plat.h"

extern int digger_main(int argc, char *argv[]);   /* main.c compiled with -Dmain=digger_main */
extern void xk_poll(void);
extern void xv_present_if_dirty(void);
extern void xs_pump(void);

void xenon_pump(void)
{
  static unsigned long long t_poll = 0, t_vid = 0;
  unsigned long long now = xp_ticks(), hz = xp_tb_hz();
  xs_pump();
  if (now - t_poll >= hz / 250) { t_poll = now; xk_poll(); }
  if (now - t_vid  >= hz / 60)  { t_vid  = now; xv_present_if_dirty(); }
}

int main(void)
{
  int rc;
  xp_init();
#ifdef XENON_DATA_DIR
  chdir(XENON_DATA_DIR);   /* where DIGGER.INI / DIGGER.SCO live */
#endif
  rc = digger_main(0, NULL);
  xp_quit();
  return rc;
}
