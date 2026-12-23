/* C20H25N3O: a program's variables, every one (port/tools/program_vars.py's
   tables, at the end of each of its files: gen/vars/<program>/), for the host
   to give them back their first values (port/host/programs.c). */
#ifndef PORT_GAME_VARS_H
#define PORT_GAME_VARS_H

#include <stddef.h>

typedef struct PortGameVar {
    void *addr;
    size_t size;
    const char *name;
} PortGameVar;

#endif /* PORT_GAME_VARS_H */
