/* C20H25N3O: the data of the game's programs that is no C (port/tools/
   program_data.py's gen/program_data.c; port/host/program_data.c). */
#ifndef PORT_PROGRAM_DATA_H
#define PORT_PROGRAM_DATA_H

#include "common.h"

typedef struct PortProgramData {
    const char *file; /* the program on the disc; NULL: SYSTEM.CNF's */
    u32 addr;         /* where it is when that is loaded */
    u32 *data;        /* the array the C declares */
    u32 size;
} PortProgramData;

/* (data NULL at the end) */
extern const PortProgramData port_program_data[];

#endif /* PORT_PROGRAM_DATA_H */
