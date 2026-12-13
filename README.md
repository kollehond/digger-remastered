# Digger Remastered for Xbox 360 (libxenon)

A port of **Digger Remastered** to the Xbox 360 using
[libxenon](https://github.com/Free60Project/libxenon) (Free60), for consoles
running homebrew code (for example via XeLL).

Status: builds with libxenon and has been reported running on console hardware.
The Xbox-button menu and the level-complete fix were verified on a desktop test
harness; hardware confirmation of those two is pending.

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
  Copyright (c) 2026 kolle_hond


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
| `newsnd.c` | `s1fillbuffer()` calls `xenon_pump()` under `XENON`, so loops that wait only on `fillbuffer()` (e.g. the level-complete jingle) keep audio, pads and video serviced. |

`main.c` is unmodified but is compiled with `-Dmain=digger_main`; the real
`main()` is in `xenon_main.c`. `xenon_compat.h` is force-included in every file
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
| `xenon_snd.c` | Sound ring buffer to 48 kHz stereo output. |
| `xenon_menu.c` | In-game menu opened by the Xbox button. |
| `xenon_main.c` | Entry point and platform pump. |
| `xenon_pal.h`, `xenon_title.c` | Generated from the palettes in `win_vid.c` and the title bitmaps `ctitle.bmp` / `vtitle.bmp`. |
| `shaders/` | HLSL sources for the two display shaders. |
| `Makefile`, `Makefile.host` | libxenon build; desktop test build. |

### Change log

Add a new entry here for every release or notable change.

- **2026-12 (controls)**: Analog stick now registers only its dominant axis, and its dead zone was lowered from about 50% to about 25% of travel to cut response lag. A no longer fires (X only); A still confirms in the Xbox menu and initials entry.
- **2026-12**: Initial Xbox 360 port. Added the platform layer above, the Xbox
  button menu (Resume / Reboot / Power off), the `readdir`/`kbhit` rename, and
  the fix for the freeze after completing a level.

## Building

Requirements: a working libxenon toolchain (`xenon-gcc`), `od`, and Tser's
`shadercompiler` (Windows tool; works under wine).

1. Compile the shaders and copy the results into the project root:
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
| Back | Exit |
| B | Escape |
| Xbox button | Open the in-game menu |
| Pad 2 | Controls the second Digger |

High-score initials: d-pad up/down cycles letters, A accepts, B is backspace.

**Xbox menu**: Resume / Reboot / Power off (up/down, A to select, B or the Xbox
button to resume). This is an overlay drawn by the game, not the console
dashboard: libxenon programs run without the Xbox OS, so there is no Guide to
call. Reboot restarts the console.

## Known limitations

- Some libxenon calls (`xenon_plat_xe.c`) follow libxenon's headers as best
  known; names or constants (timebase, audio format, `uda:/digger/` path) may
  need adjusting for other libxenon revisions.
- Initials entry uses the pad picker; there is no USB keyboard support.
- The core uses `long` as a 32-bit value; it builds as 32-bit PowerPC with
  `-m32`. A 64-bit build is not supported.
