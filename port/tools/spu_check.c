/* C20H25N3O: what the port feeds its SPU against what the original does
 * in an emulator, frame by frame.
 *
 *   spu_check [--frames A-B] [--from A:B]
 *             [--list N] [--known FILE]
 *             EMU.spulog PORT.spulog
 *
 * Both are recordings in tools/src/psx_run.c's $PSX_RUN_SPULOG format (the
 * port's: --spulog, port/host/spulog.c): the register writes with their
 * values and the DMA transfers with their data, in order.  They are one
 * stream: what one side does at the end of a frame the other may do at the
 * start of the next (a vertical blank falls between two writes), counted
 * apart.  The samples aren't compared: the emulator's SPU renders its own
 * way (docs/PORT.md).
 *
 * A DMA goes in blocks of 32 halfwords, and past the caller's data the
 * PlayStation sends what follows it in memory; the port sends zeros.  So a
 * transfer whose last block differs only where the port's is zero is the
 * same.
 *
 * What follows a DMA may come later in the emulator by as long as that takes
 * it (some 65536 halfwords a frame); the port's are done at once.
 *
 * --from A:B starts at the emulator's frame A and the port's B, --frames
 * counting the emulator's; what the port did in B before the program
 * started (its record 27) is the program before's.
 *
 * FILE has the writes whose values differ for a known reason: a line
 * FRAME REGISTER... each (port/ref/<script>.<version>.sound.txt); the write
 * itself still has to be there, in its place.  FRAME SILENCE: a transfer
 * whose samples the port has as zeros (a block's flags aside), as long as the
 * original's: that sends what isn't the game's to send.
 *
 * Exit status: 0 when every frame compared is the same, 1 otherwise, 2 on
 * a bad recording.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct Op {
    int kind;       /* 16, 17, 18 */
    uint32_t a;     /* reg << 16 | value; the halfwords */
    uint16_t *data; /* 17's */
} Op;

typedef struct Log {
    const char *path;
    FILE *f;
    Op *ops; /* not matched yet */
    size_t n, cap;
    uint32_t frame;
} Log;

static void die(const char *path, const char *what) {
    fprintf(stderr, "spu_check: %s: %s\n", path, what);
    exit(2);
}

static void drop(Log *l, size_t n) {
    size_t i;

    for (i = 0; i < n; i++) {
        free(l->ops[i].data);
    }
    memmove(l->ops, l->ops + n, (l->n - n) * sizeof(*l->ops));
    l->n -= n;
}

/* a frame's operations added: 1, or 0 at the end */
static int next_frame(Log *l) {
    uint32_t head;

    while (fread(&head, 4, 1, l->f) == 1) {
        int kind = (int) (head >> 24);
        uint32_t n = head & 0xFFFFFF, *w = malloc(((size_t) n + 1) * 4);

        if (!w || fread(w, 4, n, l->f) != n) {
            die(l->path, "truncated");
        }
        if (kind == 22) {
            l->frame = w[0];
            free(w);
            return 1;
        }
        if (kind == 27) { /* a program starts */
            drop(l, l->n);
        }
        if (kind >= 16 && kind <= 18) {
            Op *o;

            if (n < 2 || (kind == 17 && n < 2 + (w[1] + 1) / 2)) {
                die(l->path, "a bad record");
            }
            if (l->n == l->cap) {
                l->cap = l->cap ? l->cap * 2 : 4096;
                l->ops = realloc(l->ops, l->cap * sizeof(*l->ops));
                if (!l->ops) {
                    die(l->path, "out of memory");
                }
            }
            o = &l->ops[l->n++];
            o->kind = kind;
            o->a = w[1];
            o->data = NULL;
            if (kind == 17) {
                o->data = malloc((size_t) w[1] * 2 + 1);
                if (!o->data) {
                    die(l->path, "out of memory");
                }
                memcpy(o->data, w + 2, (size_t) w[1] * 2);
            }
        }
        free(w);
    }
    return 0;
}

/* --known: the registers, as Op.a's upper half, whose values may differ in
   a frame */
static struct {
    uint32_t frame, reg;
    int seen;
} known[64];
static size_t nknown;
#define SILENCE 0x10000 /* (no register: a transfer) */

static void read_known(const char *path) {
    FILE *f = fopen(path, "r");
    char line[512];

    if (!f) {
        die(path, "can't open it");
    }
    while (fgets(line, sizeof(line), f)) {
        char *p = line, *end;
        uint32_t frame;

        line[strcspn(line, "#\n")] = '\0';
        frame = (uint32_t) strtoul(p, &end, 10);
        if (end == p) {
            continue;
        }
        for (p = end; ; p = end) {
            uint32_t reg;

            p += strspn(p, " \t");
            if (strncmp(p, "SILENCE", 7) == 0 && nknown < sizeof(known) / sizeof(known[0])) {
                known[nknown].frame = frame;
                known[nknown++].reg = SILENCE;
                end = p + 7;
                continue;
            }
            reg = (uint32_t) strtoul(p, &end, 16);
            if (end == p) {
                break;
            }
            if (nknown == sizeof(known) / sizeof(known[0]) || (reg & ~0x3FEu) != 0xC00) {
                die(path, "too many, or not a register");
            }
            known[nknown].frame = frame;
            known[nknown++].reg = reg & 0x3FF;
        }
    }
    fclose(f);
}

/* the samples of a transfer all zeros: a block is 8 halfwords, the first with
   its shift, filter and flags (the upper byte) */
static int silent(const Op *o) {
    uint32_t i;

    for (i = 0; i < o->a; i++) {
        if (o->data[i] & (i % 8 == 0 ? 0xF8FF : 0xFFFF)) {
            return 0;
        }
    }
    return 1;
}

static int is_known(uint32_t frame, const Op *e, const Op *p) {
    uint32_t reg;
    size_t i;

    if (e->kind == 16 && p->kind == 16 && e->a >> 16 == p->a >> 16) {
        reg = e->a >> 16 & 0x3FF;
    } else if (e->kind == 17 && p->kind == 17 && e->a == p->a && silent(p)) {
        reg = SILENCE;
    } else {
        return 0;
    }
    for (i = 0; i < nknown; i++) {
        if (known[i].frame == frame && known[i].reg == reg) {
            known[i].seen = 1;
            return 1;
        }
    }
    return 0;
}

static int same(const Op *e, const Op *p) {
    uint32_t i;

    if (e->kind != p->kind || e->a != p->a) {
        return 0;
    }
    if (e->kind == 17) {
        for (i = 0; i < e->a; i++) {
            if (e->data[i] != p->data[i] && !(i + 32 >= e->a && p->data[i] == 0)) {
                return 0;
            }
        }
    }
    return 1;
}

static void show(const char *who, const Log *l, size_t at) {
    size_t i;

    printf("    %-4s", who);
    for (i = at; i < l->n && i < at + 6; i++) {
        if (l->ops[i].kind == 16) {
            printf(" %03X=%04X", 0xC00 | l->ops[i].a >> 16, l->ops[i].a & 0xFFFF);
        } else {
            printf(" DMA %s %u", l->ops[i].kind == 17 ? "write" : "read", l->ops[i].a);
        }
    }
    printf("%s\n", i < l->n ? " ..." : i == at ? " (nothing)" : "");
}

int main(int argc, char **argv) {
    static Log emu, port;
    unsigned from = 0, to = ~0u, list = 1, frames = 0, bad = 0, first = 0, carries = 0, carried = 0;
    unsigned long ops = 0;
    int i, np = 0;
    unsigned seen = 0, from_emu = 0, from_port = 0, longest = 0;
    uint32_t busy = 0; /* the frames the last transfer may take */

    for (i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--frames") == 0 && i + 1 < argc) {
            if (sscanf(argv[++i], "%u-%u", &from, &to) == 1) {
                to = from;
            }
        } else if (strcmp(argv[i], "--from") == 0 && i + 1 < argc) {
            if (sscanf(argv[++i], "%u:%u", &from_emu, &from_port) != 2) {
                np = 3;
            }
        } else if (strcmp(argv[i], "--list") == 0 && i + 1 < argc) {
            list = (unsigned) atoi(argv[++i]);
        } else if (strcmp(argv[i], "--known") == 0 && i + 1 < argc) {
            read_known(argv[++i]);
        } else if (argv[i][0] != '-' && np < 2) {
            (np++ ? &port : &emu)->path = argv[i];
        } else {
            np = 3;
        }
    }
    if (np != 2) {
        fprintf(stderr, "usage: spu_check [--frames A-B] [--from A:B] [--list N] [--known FILE] EMU.spulog PORT.spulog\n");
        return 2;
    }
    if (!(emu.f = fopen(emu.path, "rb"))) {
        die(emu.path, "can't open it");
    }
    if (!(port.f = fopen(port.path, "rb"))) {
        die(port.path, "can't open it");
    }
    while (from_emu && emu.frame < from_emu - 1 && next_frame(&emu)) {
        drop(&emu, emu.n);
    }
    while (from_emu && port.frame < from_port - 1 && next_frame(&port)) {
        drop(&port, port.n);
    }
    while (next_frame(&emu) && next_frame(&port)) {
        size_t n, k;

        if (emu.frame - from_emu != port.frame - from_port) {
            die(port.path, "the frames are out of step");
        }
        if (emu.frame > to) {
            break;
        }
        if (emu.frame < from) {
            drop(&emu, emu.n);
            drop(&port, port.n);
            continue;
        }
        frames++;
        n = emu.n < port.n ? emu.n : port.n;
        busy = carried ? busy : 0;
        for (k = 0; k < n && (same(&emu.ops[k], &port.ops[k]) || is_known(emu.frame, &emu.ops[k], &port.ops[k])); k++) {
        }
        for (size_t j = 0; j < k; j++) {
            busy = emu.ops[j].kind == 17 ? emu.ops[j].a >> 16 : busy;
        }
        carried = k == n && emu.n != port.n ? carried + 1 : 0;
        carries += carried != 0;
        longest = carried > longest ? carried : longest;
        if (k < n || carried > 2 + busy) {
            bad++;
            if (!first) {
                first = emu.frame;
            }
            if (bad <= list) {
                printf("frame %u: the SPU's writes differ after %zu the same\n", emu.frame, k);
                show("emu", &emu, k);
                show("port", &port, k);
            }
            drop(&emu, emu.n);
            drop(&port, port.n);
            carried = 0;
            continue;
        }
        ops += n;
        drop(&emu, n);
        drop(&port, n);
    }
    if (!frames || !ops) {
        die(emu.path, "nothing to compare");
    }
    printf("sound: %u frames, %u with the same writes to the SPU (%lu writes and transfers; %u frames with some across "
           "the blank after them, %u in a row at most); ",
           frames, frames - bad, ops, carries, longest);
    for (i = 0; i < (int) nknown; i++) {
        seen += (unsigned) known[i].seen;
    }
    if (seen) {
        printf("%u values differ for a known reason; ", seen);
    }
    if (first) {
        printf("the first to differ is %u\n", first);
    } else {
        printf("none differ\n");
    }
    if (to != ~0u && frames < to - from + 1) {
        printf("sound: only %u of the %u frames are in both recordings\n", frames, to - from + 1);
        return 1;
    }
    return first ? 1 : 0;
}
