/* Digger Remastered - Xbox 360 (libxenon) port
   Copyright (c) 2026 the Digger Xbox 360 port contributors
   Based on Digger Remastered, Copyright (c) Andrew Jenner 1998-2004.

   This program is free software; you can redistribute it and/or modify it
   under the terms of the GNU General Public License as published by the
   Free Software Foundation; either version 2 of the License, or (at your
   option) any later version. It is distributed WITHOUT ANY WARRANTY; see
   the GNU General Public License (COPYING) for details. */

/* force-included (-include) into every Digger source file on XENON */
#ifndef XENON_COMPAT_H
#define XENON_COMPAT_H
#include <strings.h>
#define stricmp  strcasecmp
#define strnicmp strncasecmp
char *strupr(char *s);

/* Digger's own functions whose names collide with symbols in libxenon/newlib
   (readdir: filesystem API; kbhit: UART console). Renamed on our side only. */
#define readdir digger_readdir
#define kbhit   digger_kbhit
#endif
