/* C20H25N3O: the game's three programs in one (port/host/programs.c;
   docs/PORT.md, "The three programs"). */
#ifndef PORT_PROGRAMS_H
#define PORT_PROGRAMS_H

#include "common.h"
#include "game_vars.h"

/* The PlayStation's 2 MB of RAM, for the little of it the game's C names by
   where it is rather than by a variable: what the programs leave each other
   from 0x80010000 on (it outlives them), and the memory boot reads a
   program's file into.  The three programs' code and variables aren't in it:
   they are the host's. */
void *port_ram(u32 addr);

typedef struct PortProgram {
    s32 standins;                    /* one of the tests' three (port/standin/), not of the game's */
    const char *name;                /* "boot", "new", "n2o" */
    const char *file;                /* its executable on the disc ("\\NEW.EXE;1"); NULL: SYSTEM.CNF's */
    s32 (*start)(s32 argc, char **argv);
    const PortGameVar *const *vars;  /* its files' tables, NULL at the end */
} PortProgram;

/* (gen/programs.c) */
extern const PortProgram port_programs[];
extern const int port_programs_count;

#endif /* PORT_PROGRAMS_H */
