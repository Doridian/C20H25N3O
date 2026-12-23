/* C20H25N3O: what the SPU is fed, recorded (--spulog FILE), in the format
   of tools/src/psx_run.c's $PSX_RUN_SPULOG as far as port/tools/spu_check.c
   reads it: records of a word (kind << 24 | n) and n words,
     16  a register write: 0, reg << 16 | value
     17  a DMA write: 0, halfwords, the data (padded to a word)
     18  a DMA read: 0, halfwords
     22  the end of a frame: its number, 0, 0
     27  a program starts
   It holds the game's sounds: not for the repository. */
#include <stdio.h>
#include <string.h>

#include "host.h"
#include "libspu_port.h"
#include "port.h"

static FILE *log_file;

static void record(int kind, const uint32_t *head, uint32_t nhead, const uint16_t *data, size_t n) {
    uint32_t w = (uint32_t) kind << 24 | (nhead + (uint32_t) (n + 1) / 2);
    uint16_t zero = 0;

    fwrite(&w, 4, 1, log_file);
    if (nhead) {
        fwrite(head, 4, nhead, log_file);
    }
    if (n) {
        fwrite(data, 2, n, log_file);
        fwrite(&zero, 2, n & 1, log_file);
    }
}

static void trace(void *ctx, int kind, unsigned reg, uint16_t value, const uint16_t *data, size_t n) {
    uint32_t head[2] = { 0, 0 };

    (void) ctx;
    switch (kind) {
        case 0:
            head[1] = (uint32_t) (reg & 0x3FE) << 16 | value;
            record(16, head, 2, NULL, 0);
            break;
        case 1:
            head[1] = (uint32_t) n;
            record(17, head, 2, data, n);
            break;
        case 2:
            head[1] = (uint32_t) n;
            record(18, head, 2, NULL, 0);
            break;
        default:
            break; /* (a wait) */
    }
}

void host_spulog_open(const char *path) {
    log_file = fopen(path, "wb");
    if (!log_file) {
        port_fatal("can't write %s\n", path);
    }
    libspu_port_set_trace(trace, NULL);
}

void host_spulog_program(void) {
    if (log_file) {
        record(27, NULL, 0, NULL, 0);
    }
}

void host_spulog_frame(void) {
    uint32_t head[3] = { port_vblanks, 0, 0 };

    if (log_file) {
        record(22, head, 3, NULL, 0);
        fflush(log_file);
    }
}
