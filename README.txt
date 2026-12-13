Digger Remastered -> Xbox 360 (libxenon) port
=============================================
Base: the Windows source you supplied (winsrc.zip, GPL, A. Jenner 1998-2004).
Platform files win_*.c / win_*.h / resource / dialogs are NOT used. The core
game files are unchanged except two small patches:
  def.h     adds a XENON section (flat-file I/O, sound device 1, 512-sample buffer)
  scores.c  getinitial() calls xenon_getinitial() (d-pad letter picker)

New files
  xenon_plat.h        hardware abstraction (video present, pad, audio, timebase)
  xenon_plat_xe.c     libxenon implementation            <-- UNTESTED, see below
  xenon_plat_host.c   desktop test implementation        (tested)
  xenon_hw.c          timer, key buffer, DOS-hardware stand-ins   (tested on host)
  xenon_input.c       pad -> DOS scancodes, initials picker       (tested on host)
  xenon_vid.c         VGA/CGA drawing + palette -> ARGB           (tested on host)
  xenon_snd.c         ring buffer -> 48 kHz S16BE stereo           (runs on host)
  xenon_main.c        main(), pump
  xenon_title.c / xenon_pal.h   generated from ctitle/vtitle.bmp and win_vid.c

What was verified (desktop, Makefile.host)
  * every core file compiles; the whole program links with no missing symbols
  * game boots, shows title + high scores, starts a game on pad A, digs, scores,
    plays ~47 KB of audio into the fake device in 8 s; frames look correct

What was NOT verified (no libxenon toolchain or console available)
  * xenon_plat_xe.c: all libxenon calls are written from RetroArch's xenon360
    driver and libxenon's headers; names/signatures may need small fixes
  * timebase constant TB_HZ, audio format (assumed 48 kHz S16 big-endian), and
    the 'uda:/digger/' device path
  * 32-bit PPC behaviour (host test was 64-bit); Digger uses long for 32-bit values
  * Makefile flags

Before building
  1. Compile shaders/vs.hlsl and shaders/ps.hlsl to vs.vsu / ps.psu with
     shadercompiler (see shaders/README.txt) and put both in the project root.
     The Makefile turns them into ps.h / vs.h (needs xxd).
  2. Put an (optional) DIGGER.INI on the USB stick in uda:/digger/.
  3. make DEVKITXENON=/usr/local/xenon

Controls: D-pad/left stick move, A or X fire, Y pause, LB music, RB sound,
Start = start game, Back = exit, B = esc.  Pad 2 controls the second Digger.
Initials: up/down cycle letters, A accept, B backspace.

Xbox (Guide) button
  Opens an in-game menu: Resume / Reboot / Power off (d-pad up/down, A select,
  B or Guide = resume). This is not the console dashboard - libxenon runs
  without the Xbox OS, so there is no Guide to call. The game and its clock
  are frozen while the menu is open. Needs: controller_data_s.logo,
  xenon_smc_power_reboot(), xenon_smc_power_shutdown() (verify in your headers).

Fix: freeze after finishing a level
  The level-complete jingle (sound.c soundlevdone) loops on fillbuffer() alone,
  waiting for the sound clock, which only advances when the audio ring drains.
  newsnd.c s1fillbuffer() now calls xenon_pump() under XENON so audio, pads and
  video are serviced from any such loop.
