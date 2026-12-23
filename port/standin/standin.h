/* C20H25N3O: in place of the game's three programs until their C is linked:
   three small ones of the port's own, written as the game's are, which call
   what the game calls (the test `programs`; docs/PORT.md, "The three
   programs").  Each has a main(), a printf() and a `runs` of its own, whose
   names are the same in all three. */
#ifndef STANDIN_H
#define STANDIN_H

#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libcard.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "psyq/libsnd.h"
#include "psyq/libtap.h"
#include "psyq_more.h"
#include "port.h"
#include "programs.h"

/* what the programs leave each other, where the game's have theirs */
typedef struct Shared {
    s32 rounds, from_new, from_n2o;
} Shared;
#define SHARED ((Shared *) port_ram(0x80010000))

#endif /* STANDIN_H */
