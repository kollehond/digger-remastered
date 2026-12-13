/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Digger Remastered - Xbox 360 port: sound output.
   The core synthesises 8-bit unsigned mono into a circular buffer
   (buffer/firsts/last/size, see newsnd.c). firsts is the play cursor.
   Here we act as the "sound card": consume samples from that ring,
   resample to 48 kHz, convert to S16 stereo big-endian and queue them. */
#include <string.h>
#include "def.h"
#include "device.h"
#include "xenon_plat.h"

#define OUT_HZ    48000
#define CHUNK_FR  512                 /* frames per submit */
#define TARGET_B  (CHUNK_FR * 4 * 3)  /* keep ~32 ms queued */

static Uint4 srate = 22050;
static int on = 0;
static unsigned frac = 0;
static short last_s = 0;

bool setsounddevice(int base, int irq, int dma, Uint4 samprate, Uint4 bufsize)
{
  (void)base; (void)irq; (void)dma; (void)bufsize;
  srate = samprate;
  xp_audio_init();
  return TRUE;
}
bool initsounddevice(void) { frac = 0; on = 1; return TRUE; }
void killsounddevice(void) { on = 0; }

static void gen_chunk(void)
{
  static unsigned char out[CHUNK_FR * 4];
  unsigned step = (unsigned)(((unsigned long long)srate << 16) / OUT_HZ);
  int i;
  for (i = 0; i < CHUNK_FR; i++) {
    unsigned n;
    short s;
    frac += step;
    n = frac >> 16; frac &= 0xffff;
    while (n--) {
      Uint4 valid = (Uint4)((last - firsts) & (size - 1));
      if (valid == 0) valid = size;         /* equal cursors = ring is full */
      if (valid > 1) {
        last_s = (short)(((int)buffer[firsts] - 128) << 7);   /* half scale: headroom */
        firsts = (Uint4)((firsts + 1) & (size - 1));
      }                                      /* else underrun: hold last sample */
    }
    s = last_s;
    out[i * 4 + 0] = out[i * 4 + 2] = (unsigned char)((s >> 8) & 0xff);   /* big endian */
    out[i * 4 + 1] = out[i * 4 + 3] = (unsigned char)(s & 0xff);
  }
  xp_audio_submit(out, sizeof out);
}

void xs_pump(void)
{
  int guard = 8;
  if (!on || buffer == NULL) return;
  while (guard-- && xp_audio_unplayed() < TARGET_B) gen_chunk();
}

/* Keep the output fed with silence while the game is frozen (menu). */
void xs_silence(void)
{
  static unsigned char z[CHUNK_FR * 4];
  int guard = 8;
  if (!on) return;
  while (guard-- && xp_audio_unplayed() < TARGET_B) xp_audio_submit(z, sizeof z);
}
