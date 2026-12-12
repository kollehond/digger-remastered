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
void xk_flush(void);
void xk_release_all(void);
void xenon_clock_skip(unsigned long long ticks);
void xenon_menu(void);
#endif
