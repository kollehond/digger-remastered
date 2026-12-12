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
