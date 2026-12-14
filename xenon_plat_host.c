/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Desktop test harness for the Xbox 360 port: no display, no audio device.
   Dumps frames to PPM and drives a scripted "controller" so the whole
   game loop can be exercised off-console. Build with Makefile.host. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <unistd.h>
#include "xenon_plat.h"

static unsigned long long t0;
static int nframes = 0, polls = 0, audio_bytes = 0, audio_q = 0;
static unsigned long long audio_t = 0;

static unsigned long long now_ns(void)
{
  struct timespec ts; clock_gettime(CLOCK_MONOTONIC, &ts);
  return (unsigned long long)ts.tv_sec * 1000000000ull + ts.tv_nsec;
}
unsigned long long xp_ticks(void) { return (now_ns() - t0) / 20; }   /* 50 MHz */
unsigned long long xp_tb_hz(void) { return 50000000ull; }
void xp_delay_ms(int ms) { usleep(ms * 1000); }
void xp_init(void) { t0 = now_ns(); }

/* scripted pad: t in seconds, pulse = 0.1 s press */
static int pulse(double s, double t) { return s > t && s < t + 0.1; }
void xp_poll_pad(int idx, xpad *o)
{
  double s = (now_ns() - t0) / 1e9;
  *o = (xpad){0};
  if (idx != 0) return;
  o->connected = 1;
  if (s > 3.0 && s < 3.4) o->guide = 1;                 /* long press */
  if (s > 2.9 && s < 3.6 && (polls & 1)) { *o = (xpad){0}; polls++; return; }  /* "no new data" */
  if (pulse(s, 2.0)) o->start = 1;                       /* start game */
  if (s > 4.0 && s < 5.5) o->right = 1;                  /* dig right */
  if (s > 5.5 && s < 6.5) o->down = 1;
  if (pulse(s, 3.8)) o->a = 1;                           /* menu #1: Resume */
  /* menu #2 (7.0): sliders, then NEW GAME with confirm */
  if (pulse(s, 7.0)) o->guide = 1;
  if (pulse(s, 7.6) || pulse(s, 7.8)) o->down = 1;       /* NEW GAME, MUSIC */
  if (pulse(s, 8.0) || pulse(s, 8.3)) o->right = 1;      /* music 50 -> 70 */
  if (pulse(s, 8.6)) o->down = 1;                        /* SOUND */
  if (pulse(s, 8.8)) o->left = 1;                        /* sound 50 -> 40 */
  if (pulse(s, 9.4) || pulse(s, 9.6)) o->up = 1;         /* back to NEW GAME */
  if (pulse(s, 9.8)) o->a = 1;                           /* ask "SURE?" */
  if (pulse(s, 10.4)) o->a = 1;                          /* confirm: new game */
  /* menu #3 (13.0): EXIT TO AURORA with confirm */
  if (pulse(s, 13.0)) o->guide = 1;
  if (pulse(s, 13.7) || pulse(s, 13.9) || pulse(s, 14.1) || pulse(s, 14.3)) o->down = 1;
  if (pulse(s, 14.6) || pulse(s, 14.9)) o->a = 1;
  polls++;
}

/* host-only: count game starts (linker --wrap) to prove "New game" restarts */
extern void __real_initlives(void);
static int game_starts = 0;
void __wrap_initlives(void) { game_starts++; __real_initlives(); }
/* host-only: classify produced samples by source (linker --wrap) */
extern unsigned char __real_xs_scale(unsigned char s);
extern int xs_src_music;
static long snd_music_active = 0, snd_fx_active = 0, snd_total = 0;
unsigned char __wrap_xs_scale(unsigned char s)
{
  snd_total++;
  if (s != 0 && s != 128) { if (xs_src_music) snd_music_active++; else snd_fx_active++; }
  return __real_xs_scale(s);
}
extern void soundlevdone(void);
extern void soundemerald(int n);
extern void soundfire(int n);
void xp_present(const unsigned int *argb)
{
  static int fx_tested = 0;
  if (!fx_tested && (now_ns() - t0) / 1e9 > 1.5) {   /* trigger real effects through the game's own routines */
    fx_tested = 1; soundemerald(0); soundfire(0);
  }
  static int levdone_tested = 0;
  extern short timerclock;
  static double lt = 0; static int lc = 0;
  { double s = (now_ns() - t0) / 1e9;
    if (s - lt >= 1.0 && s < 5.0) { printf("host: t=%.1fs timerclock=%d (+%d)\n", s, timerclock, timerclock - lc); lt = s; lc = timerclock; } }
  if (!levdone_tested && (now_ns() - t0) / 1e9 > 5.0) {
    levdone_tested = 1;
    printf("host: calling soundlevdone()...\n"); fflush(stdout);
    { double a = (now_ns() - t0) / 1e9; soundlevdone(); printf("host: jingle took %.2fs\n", (now_ns() - t0) / 1e9 - a); }
    printf("host: soundlevdone() returned\n"); fflush(stdout);
  }
  static const double shots[] = {1.0, 3.5, 6.0, 9.2, 10.1, 12.5};
  double s = (now_ns() - t0) / 1e9;
  static int shot = 0;
  nframes++;
  if (shot < 6 && s >= shots[shot]) {
    char name[64]; FILE *f; int i;
    sprintf(name, "/tmp/frame%d.ppm", shot++);
    f = fopen(name, "wb");
    fprintf(f, "P6\n640 400\n255\n");
    for (i = 0; i < 640 * 400; i++) {
      unsigned c = argb[i];
      fputc((c >> 16) & 255, f); fputc((c >> 8) & 255, f); fputc(c & 255, f);
    }
    fclose(f);
  }
  if (s > 17.0) {
    printf("host: %d frames presented, %d pad polls, %d audio bytes queued\n",
           nframes, polls, audio_bytes);
    exit(0);
  }
}

/* fake audio device that drains at 48 kHz * 4 bytes/s */
void xp_audio_init(void) { audio_t = now_ns(); }
int xp_audio_unplayed(void)
{
  unsigned long long n = now_ns();
  long drained = (long)((n - audio_t) * 192 / 1000000);   /* 192000 B/s, ns resolution */
  if (drained > 0) {                  /* keep the remainder until it is >= 1 byte */
    audio_t = n;
    audio_q -= (int)drained; if (audio_q < 0) audio_q = 0;
  }
  return audio_q;
}
void xp_audio_submit(const void *d, int b) { (void)d; audio_q += b; audio_bytes += b; }
void xp_quit(void) { }
void xp_reboot(void)   { printf("host: samples=%ld audible-as-music=%ld audible-as-effect=%ld\n", snd_total, snd_music_active, snd_fx_active);
  printf("host: REBOOT requested (%d frames, %d game starts)\n", nframes, game_starts); exit(0); }
void xp_shutdown(void) { printf("host: SHUTDOWN requested\n"); exit(0); }
