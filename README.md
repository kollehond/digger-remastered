# Digger Remastered for Xbox 360 (libxenon)

A port of **Digger Remastered** to the Xbox 360 using
[libxenon](https://github.com/Free60Project/libxenon) (Free60), for consoles
running homebrew code (for example via XeLL).

Status: builds with libxenon and runs on console hardware. The Xbox-button
menu, the level-complete fix and the revised controls are confirmed working on
a console. The volume sliders, "New game" and "Exit to Aurora" were added
afterwards and have been verified on a desktop test harness and with unit
tests; hardware confirmation of those is pending.

## License

This project is free software, licensed under the **GNU General Public License,
version 2 or (at your option) any later version** (GPL-2.0-or-later), the same
terms as Digger Remastered itself. The full license text is in
[`COPYING`](COPYING) and the original copyright statement is in
[`copyright.txt`](copyright.txt). Both files must stay in the repository.

> Windmill Software holds the copyright to the original Digger source code and
> binaries, and have exclusive rights to sell, license and produce the game in
> its original form.
>
> Rob Sleath has the right to use the Digger source code for development of
> other projects. Digger Remastered is such a project. It was produced without
> reference to the original Digger source by Windmill software, and without help
> from the original developers of Digger in any capacity other than historical
> advice. With the permission of Rob Sleath, Digger Remastered is Copyright (c)
> Andrew Jenner 1998-2004.

*(From `copyright.txt`, reproduced unchanged.)*

This program is distributed in the hope that it will be useful, but **WITHOUT
ANY WARRANTY**; without even the implied warranty of MERCHANTABILITY or FITNESS
FOR A PARTICULAR PURPOSE. See the GNU General Public License for details.

### Credits

- **Digger Remastered**: Copyright (c) Andrew Jenner 1998-2004.
- **Digger** (original game): Windmill Software. This port does not change
  those rights; see the notice above.
- **Xbox 360 port** (files named `xenon_*`, plus the changes listed below):
  Copyright (c) 2026 the Digger Xbox 360 port contributors. Replace this line
  with your own name or handle if you prefer; keep the Andrew Jenner credit.
- Built on **libxenon** / Free60. Check libxenon's own license for the
  requirements that apply to binaries you build against it.

### If you distribute binaries (GPL reminders, not legal advice)

- Provide the complete corresponding source, or a written offer for it
  (GPL section 3), alongside any `digger.elf32` / `.xex` you share.
- Keep `COPYING`, `copyright.txt` and all copyright headers intact.
- Mark every file you modify with a prominent notice and the date of the
  change (GPL section 2(a)), and add an entry to the **Changes** log below.
- New files should carry the same short GPL header used in the `xenon_*`
  files.

## Changes from upstream

Upstream base: the Windows source release of Digger Remastered (2004). The
Windows-only platform files (`win_*.c`, `win_*.h`, resource and dialog files)
are not used. All other game files are used as released unless listed here.

### Modified upstream files

| File | Change |
|------|--------|
| `def.h` | Added a `XENON` section: flat-file I/O, sound device 1 by default, 512-sample sound buffer, `DIGGER.INI` name, version string. |
| `scores.c` | `getinitial()` calls `xenon_getinitial()` (d-pad letter picker) under `XENON`. |
| `newsnd.c` | `s1fillbuffer()` calls `xenon_pump()` under `XENON`, so loops that wait only on `fillbuffer()` (e.g. the level-complete jingle) keep audio, pads and video serviced. It also scales each sample by the music/effects volume (`xs_scale`). |
| `sound.c` | Under `XENON`, `soundint()` records whether the current tick is music or a sound effect (`xs_src_music`) so the two can have separate volumes; the level jingle counts as music. |
| `main.c` | Under `XENON`, the title loop starts a game immediately when `xenon_newgame` is set ("New game" in the Xbox menu). (Also compiled with `-Dmain=digger_main`, see below.) |

`main.c` is compiled with `-Dmain=digger_main`; the real `main()` is in
`xenon_main.c`. `xenon_compat.h` is force-included in every file
(`-include`) and renames `readdir` and `kbhit` (to `digger_readdir`,
`digger_kbhit`) to avoid link clashes with libxenon/newlib.

### New files (this port)

| File | Purpose |
|------|---------|
| `xenon_plat.h` | Hardware abstraction (video present, pads, audio, timebase). |
| `xenon_plat_xe.c` | libxenon implementation of that layer. |
| `xenon_plat_host.c` | Desktop test implementation (frame dumps, scripted pad). |
| `xenon_hw.c` | Timer, key buffer, stand-ins for DOS hardware routines. |
| `xenon_input.c` | Pad to DOS scancodes; initials picker; Xbox button handling. Fire is X only. |
| `xenon_vid.c` | VGA/CGA drawing and palette conversion (from `win_vid.c`). |
| `xenon_snd.c` | Sound ring buffer to 48 kHz stereo output; music/effects volume, preview tone, settings persistence. |
| `xenon_menu.c` | In-game menu opened by the Xbox button (resume, new game, volume sliders, exit, power off). |
| `xenon_main.c` | Entry point and platform pump. |
| `xenon_pal.h`, `xenon_title.c` | Generated from the palettes in `win_vid.c` and the title bitmaps `ctitle.bmp` / `vtitle.bmp`. |
| `shaders/` | HLSL sources for the two display shaders. |
| `ps.psu`, `vs.vsu` | Pre-compiled pixel and vertex shaders built from `shaders/*.hlsl`. |
| `Makefile`, `Makefile.host` | libxenon build; desktop test build and `make -f Makefile.host test`. |
| `tests/` | Desktop unit tests: controller mapping, menu logic, volume scaling. |

### Change log

Add a new entry here for every release or notable change.

- **2026-12 (menu)**: Xbox menu extended with separate **Music** and **Sound**
  volume sliders (10% steps, default 50%, saved to `DIGGER.INI` as
  `MusicVolume` / `EffectsVolume` in `[Sound]`; 100% is the original level),
  **New game** (ends the current game and starts a fresh one; on the title
  screen it simply starts a game) and **Exit to Aurora** (restarts the console
  so it boots normally; see Xbox menu below). New game, Exit and Power off ask
  for a second A press. Added `tests/`.
- **2026-12 (controls)**: Analog stick now registers only its dominant axis, and its dead zone was lowered from about 50% to about 25% of travel to cut response lag. A no longer fires (X only); A still confirms in the Xbox menu and initials entry.
- **2026-12**: Initial Xbox 360 port. Added the platform layer above, the Xbox
  button menu (Resume / Reboot / Power off), the `readdir`/`kbhit` rename, and
  the fix for the freeze after completing a level.

## Building

Requirements: a working libxenon toolchain (`xenon-gcc`), `od`, and Tser's
`shadercompiler` (Windows tool; works under wine).

1. The compiled shaders `ps.psu` and `vs.vsu` are included in the repository, so
   you can skip this step. To rebuild them from `shaders/*.hlsl`, compile and
   copy the results into the project root:
   ```
   shadercompiler.exe vs.hlsl vs.vsu /vs
   shadercompiler.exe ps.hlsl ps.psu /ps
   ```
   (Flag syntax varies between versions of the tool; see `shaders/README.txt`.)
2. Build:
   ```
   make DEVKITXENON=/usr/local/xenon
   ```
   `ps.h` / `vs.h` are generated from the compiled shaders. Output:
   `digger.elf32`, to run from XeLL.
3. Optional: put `DIGGER.INI` in the data directory (default `uda:/digger/`,
   change with `make DATADIR=...`). High scores are stored there too.

Desktop test build (no console needed): `make -f Makefile.host`, then run
`/tmp/digger_host`. It dumps screenshots to `/tmp/frame*.ppm` and plays a
scripted session.

## Controls

| Input | Action |
|-------|--------|
| D-pad / left stick | Move. The stick registers only its dominant axis (e.g. up only if pushed further up than left/right); dead zone about 25% |
| X | Fire (also "any key" on menus) |
| A | Confirm in the Xbox menu and high-score initials. Does not fire |
| Y | Pause |
| LB / RB | Music / sound on-off |
| Start | Start game |
| Back | Exit (ends the game; on the title screen, quits) |
| B | Escape |
| Xbox button | Open the in-game menu |
| Pad 2 | Controls the second Digger |

High-score initials: d-pad up/down cycles letters, A accepts, B is backspace.

**Xbox menu** (Xbox button): an overlay drawn by the game, not the console
dashboard (libxenon programs run without the Xbox OS, so there is no Guide to
call). The game and its clock are frozen while it is open.

| Row | What it does |
|-----|--------------|
| Resume | Close the menu and carry on. |
| New game | Ends the current game and starts a fresh one (same 1/2-player setting). On the title screen it just starts a game. Asks for a second A press. |
| Music | Music volume, left/right in 10% steps (hold to repeat). Default 50%. |
| Sound | Sound-effects volume, same controls. Default 50%. |
| Exit to Aurora | Restarts the console so it boots normally. Asks for a second A press. |
| Power off | Shuts the console down. Asks for a second A press. |

Up/down select a row, A selects, B or the Xbox button resumes. Moving the
sliders plays a short test beep at the new level. 100% is the original
(louder) output; the sliders are saved to `DIGGER.INI` and restored next time.

**Exit to Aurora**: a libxenon program is a bare-metal ELF started from XeLL,
and Aurora is a normal Xbox program that needs the Xbox OS, so Digger cannot
launch it directly. The only way back is a console restart: it boots through
the normal chain and arrives in Aurora if Aurora is your default dashboard
(restart time is the console's usual boot time).

## Known limitations

- Some libxenon calls (`xenon_plat_xe.c`) follow libxenon's headers as best
  known; names or constants (timebase, audio format, `uda:/digger/` path) may
  need adjusting for other libxenon revisions.
- Initials entry uses the pad picker; there is no USB keyboard support.
- The core uses `long` as a 32-bit value; it builds as 32-bit PowerPC with
  `-m32`. A 64-bit build is not supported.
