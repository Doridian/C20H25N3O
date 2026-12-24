/* C20H25N3O: the game's three programs, linked into this one (docs/PORT.md,
   "The three programs").  boot runs first and always; it reads NEW.EXE or
   N2O.EXE from the disc and Exec()s it, which returns when that program's
   main does.

   On the PlayStation a program starts from its file, its data as it was
   built and its .bss zeros (crt0).  Here its variables are the host's, so
   what each one holds is kept as this program starts and given back before
   each of its runs. */
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "port_intro.h"
#include "programs.h"
#include "game/shared.h"
#include "psyq/libapi.h"
#include "psyq/libetc.h"

void *port_ram(u32 addr) {
    return RAM_PTR(void, addr);
}

int host_standins;
int host_test_ending;

/* each program's variables as they were built */
static char **first;

static void keep(void) {
    const PortGameVar *const *t;
    const PortGameVar *v;
    int i;

    first = calloc((size_t) port_programs_count, sizeof(*first));
    for (i = 0; first && i < port_programs_count; i++) {
        size_t n = 0;
        char *p;

        for (t = port_programs[i].vars; *t; t++) {
            for (v = *t; v->addr; v++) {
                n += v->size;
            }
        }
        p = first[i] = malloc(n + 1);
        if (!p) {
            break;
        }
        for (t = port_programs[i].vars; *t; t++) {
            for (v = *t; v->addr; v++) {
                memcpy(p, v->addr, v->size);
                p += v->size;
            }
        }
        port_log("%s: %zu bytes of variables\n", port_programs[i].name, n);
    }
    if (!first || i < port_programs_count) {
        port_fatal("out of memory\n");
    }
}

static s32 run(int which, s32 argc, char **argv) {
    const PortProgram *prog = &port_programs[which];
    const PortGameVar *const *t;
    const PortGameVar *v;
    const char *p = first[which];
    s32 r;

    for (t = prog->vars; *t; t++) {
        for (v = *t; v->addr; v++) {
            memcpy(v->addr, p, v->size);
            p += v->size;
        }
    }
    /* (LIBETC is linked into each program: a new one's has no callbacks) */
    StopCallback();
    port_rand_start();
    host_input_program();
    port_log("frame %u: %s starts\n", port_vblanks, prog->name);
#ifdef PORT_TIMING
    if (strcmp(prog->name, "n2o") == 0) {
        host_timing_start();
        host_spulog_program();
        host_state_start();
    }
#endif
    if (host_test_ending && strcmp(prog->name, "new") == 0) {
        SHARED_MEM->runCount = 1; /* (as n2o leaves it: new plays the ending) */
        host_test_ending = 0;
    }
    if (strcmp(prog->name, "new") == 0 && SHARED_MEM->runCount != 0) {
        port_intro_over(); /* (the ending) */
    }
    r = prog->start(argc, argv);
#ifdef PORT_TIMING
    host_timing_end();
#endif
    port_log("frame %u: %s ends (%d)\n", port_vblanks, prog->name, r);
    StopCallback();
    return r;
}

/* The program whose file on the disc has this header: boot has read it from
   there. */
s32 Exec(struct EXEC *exec, s32 argc, char **argv) {
    int i;

    for (i = 0; i < port_programs_count; i++) {
        uint32_t lba, size;
        union {
            struct XF_HDR header;
            uint8_t sector[2048];
        } u;

        if (port_programs[i].standins == host_standins && port_programs[i].file &&
            port_disc_find(port_programs[i].file, &lba, &size) &&
            port_disc_read(lba, u.sector, 1) && u.header.exec.pc0 == exec->pc0 &&
            u.header.exec.t_addr == exec->t_addr && u.header.exec.t_size == exec->t_size) {
            return run(i, argc, argv);
        }
    }
    port_fatal("Exec: no program of the disc's starts at 0x%08X\n", exec->pc0);
}

int host_programs_run(void) {
    int i;

    keep();
    if (!host_standins) {
        host_program_data_load();
    }
    for (i = 0; port_programs[i].file || port_programs[i].standins != host_standins; i++) {
    }
    return run(i, 0, NULL);
}
