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
#include "ini.h"
#include "xenon_plat.h"

#define OUT_HZ    48000
#define CHUNK_FR  512                 /* frames per submit */
#define TARGET_B  (CHUNK_FR * 4 * 3)  /* keep ~32 ms queued */

/* ---- volume ----
   Gain is applied where samples are produced (newsnd.c s1fillbuffer), per
   source: music or sound effect (classified in sound.c soundint). Default
   50%; 100% is the original, louder output. Stored in DIGGER.INI. */
int xs_src_music = 1;
static int vol_music = 50, vol_sound = 50;
static int vol_clamp(int v) { return v < 0 ? 0 : (v > 100 ? 100 : v); }
int  xs_get_music(void) { return vol_music; }
int  xs_get_sound(void) { return vol_sound; }
void xs_set_music(int p) { vol_music = vol_clamp(p); }
void xs_set_sound(int p) { vol_sound = vol_clamp(p); }
unsigned char xs_scale(unsigned char s)
{
  int pct = xs_src_music ? vol_music : vol_sound;
  if (pct >= 100) return s;
  return (unsigned char)(128 + (((int)s - 128) * pct) / 100);
}
static void vol_load(void)
{
  vol_music = vol_clamp((int)GetINIInt(INI_SOUND_SETTINGS, "MusicVolume", 50, ININAME));
  vol_sound = vol_clamp((int)GetINIInt(INI_SOUND_SETTINGS, "EffectsVolume", 50, ININAME));
}
void xs_save_volumes(void)
{
  WriteINIInt(INI_SOUND_SETTINGS, "MusicVolume", vol_music, ININAME);
  WriteINIInt(INI_SOUND_SETTINGS, "EffectsVolume", vol_sound, ININAME);
}

/* short square-wave beep so slider changes can be heard while the game is frozen */
static int pv_left = 0, pv_amp = 0;
static unsigned pv_phase = 0, pv_step = 0;
void xs_preview(int music)
{
  int pct = music ? vol_music : vol_sound;
  pv_amp = ((127 * pct) / 100) << 7;               /* same scale as game output */
  pv_step = (unsigned)(((unsigned long long)(music ? 523 : 988) << 16) / 48000);
  pv_phase = 0;
  pv_left = 48000 * 12 / 100;                      /* 120 ms */
}

static Uint4 srate = 22050;
static int on = 0;
static unsigned frac = 0;
static short last_s = 0;

bool setsounddevice(int base, int irq, int dma, Uint4 samprate, Uint4 bufsize)
{
  (void)base; (void)irq; (void)dma; (void)bufsize;
  srate = samprate;
  vol_load();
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

/* Keep the output fed while the game is frozen (menu): silence, or the
   volume preview tone if one was requested. */
void xs_silence(void)
{
  static unsigned char out[CHUNK_FR * 4];
  int guard = 8;
  if (!on) return;
  while (guard-- && xp_audio_unplayed() < TARGET_B) {
    int i;
    for (i = 0; i < CHUNK_FR; i++) {
      short v = 0;
      if (pv_left > 0) {
        pv_phase += pv_step;
        v = (short)((pv_phase & 0x8000) ? pv_amp : -pv_amp);
        pv_left--;
      }
      out[i * 4 + 0] = out[i * 4 + 2] = (unsigned char)((v >> 8) & 0xff);
      out[i * 4 + 1] = out[i * 4 + 3] = (unsigned char)(v & 0xff);
    }
    xp_audio_submit(out, sizeof out);
  }
}
