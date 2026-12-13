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

void xp_poll_pad(int idx, xpad *o)
{
  double s = (now_ns() - t0) / 1e9;
  *o = (xpad){0};
  if (idx != 0) return;
  o->connected = 1;
  if (s > 3.0 && s < 3.4) o->guide = 1;      /* long press */
  if (s > 2.9 && s < 3.6 && (polls & 1)) { *o = (xpad){0}; polls++; return; }  /* "no new data" */
  if (s > 2.0 && s < 2.3) o->start = 1;                 /* start game from title */
  if (s > 4.0 && s < 5.5) o->right = 1;             /* dig right */
  if (s > 5.5 && s < 6.5) o->down = 1;
  if (s > 12.0 && s < 12.1) o->guide = 1;  /* open menu */
  if (s > 3.8 && s < 3.9) o->a = 1;                 /* menu: Resume */
  if (s > 12.3 && s < 12.4) o->down = 1;              /* menu: move to Reboot */
  if (s > 12.6 && s < 12.7) o->a = 1;                 /* menu: select Reboot */
  polls++;
}

extern void soundlevdone(void);
void xp_present(const unsigned int *argb)
{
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
  static const double shots[] = {1.0, 3.5, 4.8, 12.5};
  double s = (now_ns() - t0) / 1e9;
  static int shot = 0;
  nframes++;
  if (shot < 4 && s >= shots[shot]) {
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
  if (s > 14.0) {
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
void xp_reboot(void)   { printf("host: REBOOT requested (%d frames)\n", nframes); exit(0); }
void xp_shutdown(void) { printf("host: SHUTDOWN requested\n"); exit(0); }
