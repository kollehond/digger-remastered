/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Unit test: volume scaling, preview tone and INI persistence (xenon_snd.c). */
#include <stdio.h>
#include <string.h>
#include "def.h"
#include "device.h"
#include "xenon_plat.h"
samp *buffer; Uint4 firsts, last, size;
static char ini[512]; static int ini_music=-1, ini_sound=-1;
Sint5 GetINIInt(char*s,char*k,Sint5 d,char*f){ if(!strcmp(k,"MusicVolume")) return ini_music<0?d:ini_music;
                                               if(!strcmp(k,"EffectsVolume")) return ini_sound<0?d:ini_sound; return d; }
void WriteINIInt(char*s,char*k,Sint5 v,char*f){ if(!strcmp(k,"MusicVolume")) ini_music=(int)v; else ini_sound=(int)v; }
static unsigned char sub[65536]; static int subn;
void xp_audio_init(void){} int xp_audio_unplayed(void){ return subn; }
void xp_audio_submit(const void*d,int b){ memcpy(sub+subn,d,b); subn+=b; }
extern int xs_src_music; extern bool setsounddevice(int,int,int,Uint4,Uint4); extern bool initsounddevice(void);
static int fails;
#define CHECK(c,m) do{ if(!(c)){printf("FAIL: %s\n",m);fails++;} else printf("ok:   %s\n",m);}while(0)
int main(void){
  int m, s;
  setsounddevice(0,0,0,22050,512); initsounddevice();
  CHECK(xs_get_music()==50 && xs_get_sound()==50,"defaults are 50% / 50% when no INI entry exists");
  xs_src_music=1; CHECK(xs_scale(255)==191 && xs_scale(0)==64 && xs_scale(128)==128,"50% music: square wave 0/255 -> 64/191, centre unchanged");
  xs_src_music=0; xs_set_sound(100); CHECK(xs_scale(255)==255 && xs_scale(0)==0,"100% = original level (unchanged)");
  xs_set_sound(0);  CHECK(xs_scale(255)==128 && xs_scale(0)==128,"0% = silence (flat at centre)");
  xs_set_music(80); xs_set_sound(20); xs_src_music=1; m=xs_scale(255); xs_src_music=0; s=xs_scale(255);
  CHECK(m==229 && s==153,"music and effects scale independently (80% vs 20%)");
  xs_set_music(250); xs_set_sound(-5); CHECK(xs_get_music()==100 && xs_get_sound()==0,"out-of-range values are clamped");
  xs_set_music(70); xs_set_sound(40); xs_save_volumes();
  CHECK(ini_music==70 && ini_sound==40,"volumes written to the INI");
  xs_set_music(50); xs_set_sound(50); setsounddevice(0,0,0,22050,512);
  CHECK(xs_get_music()==70 && xs_get_sound()==40,"volumes restored from the INI at start-up");
  /* preview tone */
  subn=0; xs_set_music(50); xs_preview(1);
  { int k; for(k=0;k<12 && subn<4096;k++) xs_silence(); }
  { int i, mx=0; for(i=0;i+1<subn;i+=4){ int v=(short)((sub[i]<<8)|sub[i+1]); if(v>mx) mx=v; }
    CHECK(subn>0 && mx==(127*50/100)<<7,"preview tone peaks at the same level the game output would use at 50%"); }
  printf(fails?"%d FAILED\n":"all passed\n",fails); return fails!=0;
}
