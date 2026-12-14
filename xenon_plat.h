/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Digger Remastered - Xbox 360 (libxenon) port
   Thin hardware abstraction used by the xenon_*.c platform files.
   Two implementations: xenon_plat_xe.c (libxenon) and xenon_plat_host.c
   (desktop test harness). */
#ifndef XENON_PLAT_H
#define XENON_PLAT_H

typedef struct {
  int connected;
  int left, right, up, down;      /* d-pad OR left stick, already merged */
  int a, b, x, y, lb, rb, start, back;
  int guide;                      /* Xbox / Guide button */
} xpad;

/* Analog stick -> direction. Only the dominant axis registers: e.g. "up" only
   counts if the stick is further up than it is left or right. Exactly equal
   axes register nothing. Dead zone is about 25% of full travel (+/-32767). */
#define XP_STICK_DEADZONE 8000
static inline int xp_iabs(int v) { return v < 0 ? -v : v; }
static inline void xp_stick_dirs(int x, int y, int *l, int *r, int *u, int *d)
{
  int ax = xp_iabs(x), ay = xp_iabs(y);
  *l = *r = *u = *d = 0;
  if (ax > ay) {
    if (x >  XP_STICK_DEADZONE) *r = 1;
    else if (x < -XP_STICK_DEADZONE) *l = 1;
  } else if (ay > ax) {
    if (y >  XP_STICK_DEADZONE) *u = 1;
    else if (y < -XP_STICK_DEADZONE) *d = 1;
  }
}

void xp_init(void);
unsigned long long xp_ticks(void);           /* free-running timebase */
unsigned long long xp_tb_hz(void);
void xp_delay_ms(int ms);
void xp_poll_pad(int idx, xpad *out);        /* idx 0 or 1 */
void xp_present(const unsigned int *argb);   /* 640x400 ARGB, row major */
void xp_audio_init(void);
int  xp_audio_unplayed(void);                /* bytes still queued */
void xp_audio_submit(const void *data, int bytes);  /* 48kHz S16 stereo BE */
void xp_quit(void);
void xp_reboot(void);      /* restart the console (does not return) */
void xp_shutdown(void);    /* power off (does not return) */

/* shared platform entry points (xenon_hw.c) */
void xenon_pump(void);
void xk_push(int code);

/* volume control (xenon_snd.c); percentages 0..100, 100 = full original level */
extern int xs_src_music;                 /* 1 = music tick, 0 = sound effect tick */
int  xs_get_music(void);
int  xs_get_sound(void);
void xs_set_music(int pct);
void xs_set_sound(int pct);
unsigned char xs_scale(unsigned char s); /* apply gain for the current source */
void xs_preview(int music);              /* short test tone at the current level */
void xs_save_volumes(void);              /* persist to DIGGER.INI */
void xs_silence(void);
void xk_flush(void);
void xk_release_all(void);
void xenon_clock_skip(unsigned long long ticks);
void xenon_menu(void);
#endif
