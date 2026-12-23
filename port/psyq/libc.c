/* C20H25N3O: the C library's functions the port can't take from the
   host's: rand() and srand() are the PlayStation BIOS's (A0:0x2F, A0:0x30),
   whose sequence the game's randomness is.  The documented generator: a
   32-bit linear congruential one, x = x * 0x41C64E6D + 0x3039, the result
   bits 16-30 of the new x.  The rest of LIBC (memcpy, strcmp, printf, ...)
   is the host's. */
#include <stdarg.h>

#include "common.h"
#include "psyq/libc.h"
#include "port.h"

/* the seed before the first srand (this value is not checked against a
   BIOS; N2O doesn't call srand) */
static u32 bios_seed = 0x24040001;

s32 rand(void) {
    s32 r;

    bios_seed = bios_seed * 0x41C64E6D + 0x3039;
    r = (s32) ((bios_seed >> 16) & 0x7FFF);
    return r;
}

void srand(u32 seed) {
    bios_seed = seed;
}

/* (for what must put it back) */
u32 port_rand_seed(void) {
    return bios_seed;
}

/* The host's sprintf, but for a conversion's `l`: the game's long is the
   PlayStation's, 32 bits, so it is left out of the format. */
s32 port_sprintf(char *buf, const char *fmt, ...) {
    char host[256];
    size_t n = 0;
    int in = 0, c;
    va_list ap;
    s32 r;

    for (; (c = *fmt) != 0 && n < sizeof(host) - 1; fmt++) {
        if (!in) {
            in = c == '%';
        } else if (c == 'l') {
            continue;
        } else if (strchr("-+ #0123456789.*h", c) == NULL) {
            in = 0;
        }
        host[n++] = (char) c;
    }
    host[n] = 0;
    va_start(ap, fmt);
    r = vsprintf(buf, host, ap);
    va_end(ap);
    return r;
}
