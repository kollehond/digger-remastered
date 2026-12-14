/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* Unit test: Xbox menu logic (xenon_menu.c) with a scripted pad and stubs. */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "def.h"
#include "xenon_plat.h"

/* --- stubs for everything the menu calls --- */
static void gw(Sint4 x,Sint4 y,Sint4 c,Sint4 col){}
void (*gwrite)(Sint4,Sint4,Sint4,Sint4)=gw;
bool escape, started;
static int music = 50, sound = 50, saves = 0, previews = 0, last_prev_music = -1;
int  xs_get_music(void){return music;}  int xs_get_sound(void){return sound;}
void xs_set_music(int v){music=v;}      void xs_set_sound(int v){sound=v;}
void xs_preview(int m){previews++; last_prev_music=m;}
void xs_save_volumes(void){saves++;}    void xs_silence(void){}
void xv_save(void){} void xv_restore(void){} void xv_flush_now(void){}
void xv_fillrect(int x,int y,int w,int h,int c){} int xv_cidx(int c){return c;}
void xk_flush(void){} void xenon_clock_skip(unsigned long long t){}
static unsigned long long tk; static int rebooted, shut;
static jmp_buf out;
unsigned long long xp_ticks(void){return tk;}
unsigned long long xp_tb_hz(void){return 60*1000;}   /* 1 tick = 1/60000 s; 1 frame = 1000 ticks */
void xp_delay_ms(int m){}
void xp_reboot(void){rebooted=1; longjmp(out,1);}
void xp_shutdown(void){shut=1; longjmp(out,1);}

/* --- scripted pad: one entry per menu iteration --- */
enum {UP=1,DOWN=2,LEFT=4,RIGHT=8,A=16,B=32,GUIDE=64};
static int script[2000], n, pos;
static void idle(int k){while(k--)script[n++]=0;}
static void press(int b){script[n++]=b; idle(2);}
static void hold(int b,int frames){while(frames--)script[n++]=b; idle(2);}
static int calls;
void xp_poll_pad(int i, xpad *o){
  int s = pos<n ? script[pos] : B;     /* after the script: close */
  memset(o,0,sizeof *o); o->connected=1;
  if(i==0){ o->up=!!(s&UP);o->down=!!(s&DOWN);o->left=!!(s&LEFT);o->right=!!(s&RIGHT);
            o->a=!!(s&A);o->b=!!(s&B);o->guide=!!(s&GUIDE);
            tk += 1000; calls++; }
  else pos++;
}
extern void xenon_menu(void); extern int xenon_newgame;
static int fails;
#define CHECK(c,m) do{ if(!(c)){printf("FAIL: %s\n",m);fails++;} else printf("ok:   %s\n",m);}while(0)
static void run(void){
  pos=0; tk=0; calls=0; rebooted=shut=0; xenon_newgame=0; escape=0; saves=0; previews=0;
  if(!setjmp(out)) xenon_menu();
}
static void reset(void){ n=0; music=sound=50; idle(30); }   /* 30 frames: past the 400 ms guard */

int main(void){
  /* 1. sliders: step 10, clamp, preview, save once */
  reset(); press(DOWN);press(DOWN); press(RIGHT);press(RIGHT);press(RIGHT);   /* NEW, MUSIC; 50->80 */
  press(DOWN); press(LEFT);press(LEFT);                                       /* SOUND 50->30 */
  press(B); run();
  CHECK(music==80,"music 50 -> 80 with three right presses");
  CHECK(sound==30,"sound 50 -> 30 with two left presses");
  CHECK(previews==5 && last_prev_music==0,"preview tone played on every change");
  CHECK(saves==1,"volumes saved once when the menu closes");
  CHECK(!xenon_newgame && !rebooted && !shut,"closing with B does nothing destructive");

  reset(); press(DOWN);press(DOWN); music=100; press(RIGHT); press(B); run();
  CHECK(music==100 && previews==0,"music clamps at 100 (no change, no preview)");
  reset(); press(DOWN);press(DOWN); music=0; press(LEFT); press(B); run();
  CHECK(music==0 && saves==0,"music clamps at 0; nothing saved when unchanged");

  /* 2. auto-repeat while held: 0.35 s first delay, then every 0.1 s (frame = 1/60 s) */
  reset(); music=0; press(DOWN);press(DOWN); music=0; hold(RIGHT,60); press(B); run();
  CHECK(music>=50 && music<=100,"holding right repeats (music 0 -> 50+ in about a second)");

  /* 3. NEW GAME needs two A presses; behaviour in-game vs on title */
  reset(); started=1; press(DOWN); press(A); press(B); run();
  CHECK(!xenon_newgame && !escape,"one A shows the prompt; B then resumes without new game");
  reset(); started=1; press(DOWN); press(A); press(UP); press(A); press(B); run();
  CHECK(!xenon_newgame && !escape,"moving away cancels the prompt (A on RESUME just resumes)");
  reset(); started=1; press(DOWN); press(A); press(A); run();
  CHECK(xenon_newgame==1 && escape!=0,"in game: second A ends the game (escape) and requests a new one");
  reset(); started=0; press(DOWN); press(A); press(A); run();
  CHECK(xenon_newgame==1 && escape==0,"on title: new game requested WITHOUT escape (escape would quit)");

  /* 4. exit / power need confirmation; volumes saved first */
  reset(); press(DOWN);press(DOWN);press(DOWN);press(DOWN); press(A); run();
  CHECK(!rebooted,"EXIT TO AURORA: first A only asks");
  reset(); press(DOWN);press(DOWN);press(DOWN);press(DOWN); press(A); press(A); run();
  CHECK(rebooted && !shut,"EXIT TO AURORA: second A restarts the console");
  reset(); press(UP); press(A); press(A); run();
  CHECK(shut && !rebooted,"POWER OFF is the row above RESUME (wraps), second A powers off");
  reset(); press(DOWN);press(DOWN); press(LEFT); press(DOWN);press(DOWN); press(A);press(A); run();
  CHECK(rebooted && saves==1,"settings changed then exit: volumes were saved before restart");

  /* 5. close guard: B/Guide in the first 400 ms are ignored; Guide closes after */
  n=0; idle(3); script[n++]=B; idle(2); script[n++]=0;   /* early B at frame ~3 (< 24 frames) */
  idle(3); press(DOWN); press(B);                        /* later B at about frame 10: still guarded */
  idle(30); press(GUIDE); run();
  CHECK(calls>30,"early B/Guide presses are ignored for the first 400 ms");

  /* 6. A held when the menu opens does not trigger anything */
  n=0; hold(A,5); idle(30); press(B); run();
  CHECK(!xenon_newgame && !rebooted,"button held at open (A) is ignored until released");

  printf(fails?"%d FAILED\n":"all passed\n",fails); return fails!=0;
}
