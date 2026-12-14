/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* unit test: stick dominant-axis logic + input mapping (fire = X only) */
#include <stdio.h>
#include <string.h>
#include "def.h"
#include "xenon_plat.h"
bool start;
void (*gwrite)(Sint4,Sint4,Sint4,Sint4);
static xpad scripted[2];
static int calls_process[64], np; static int pushed[64], nk;
void processkey(Uint4 k){ calls_process[np++]=(int)k; }
void xk_push(int c){ pushed[nk++]=c; }
void xp_poll_pad(int i, xpad *o){ *o=scripted[i]; o->connected=1; }
void xenon_pump(void){} void xenon_menu(void){} void xp_delay_ms(int m){}
unsigned long long xp_ticks(void){return 0;}
extern void xk_poll(void);
static int fails=0;
#define CHECK(c,msg) do{ if(!(c)){printf("FAIL: %s\n",msg);fails++;} else printf("ok:   %s\n",msg);}while(0)
static int has(int*a,int n,int v){int i;for(i=0;i<n;i++)if(a[i]==v)return 1;return 0;}
int main(void){
  int l,r,u,d;
  /* stick dominant axis */
  xp_stick_dirs(0,20000,&l,&r,&u,&d);       CHECK(u&&!l&&!r&&!d,"straight up -> up");
  xp_stick_dirs(-12000,20000,&l,&r,&u,&d);  CHECK(u&&!l,"up-left, more up -> up only");
  xp_stick_dirs(-20000,12000,&l,&r,&u,&d);  CHECK(l&&!u,"up-left, more left -> left only");
  xp_stick_dirs(20000,-12000,&l,&r,&u,&d);  CHECK(r&&!d,"down-right, more right -> right only");
  xp_stick_dirs(12000,-20000,&l,&r,&u,&d);  CHECK(d&&!r,"down-right, more down -> down only");
  xp_stick_dirs(15000,15000,&l,&r,&u,&d);   CHECK(!l&&!r&&!u&&!d,"exact diagonal -> nothing");
  xp_stick_dirs(5000,0,&l,&r,&u,&d);        CHECK(!r,"inside dead zone -> nothing");
  xp_stick_dirs(9000,0,&l,&r,&u,&d);        CHECK(r,"just past 25% -> registers (was ~50% before)");
  /* A must not fire */
  memset(scripted,0,sizeof scripted); scripted[0].a=1;
  np=nk=0; xk_poll();
  CHECK(!has(calls_process,np,0x3b) && !has(pushed,nk,0x13b),"A alone: no fire make-code, no fire key pushed");
  scripted[0].a=0; np=nk=0; xk_poll();
  CHECK(!has(calls_process,np,0xbb),"A released: no fire break-code either");
  /* X fires */
  scripted[0].x=1; np=nk=0; xk_poll();
  CHECK(has(calls_process,np,0x3b) && has(pushed,nk,0x13b),"X: fire make-code + key pushed");
  scripted[0].x=0; np=nk=0; xk_poll();
  CHECK(has(calls_process,np,0xbb),"X released: fire break-code");
  /* A and X together: only one fire (X) */
  scripted[0].a=1; scripted[0].x=1; np=nk=0; xk_poll();
  CHECK(has(calls_process,np,0x3b),"A+X: still fires via X");
  printf(fails?"%d FAILED\n":"all passed\n",fails); return fails!=0;
}
