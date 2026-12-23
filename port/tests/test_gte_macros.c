/* C20H25N3O: the GTE macros' functions (port/gte/gte_macros.c) against the
   macros themselves: the instructions of each gte_* macro are read from
   include/psyq/gte.h, as the PlayStation's build has them, and done one by
   one here, beside the port's function, on made-up registers and memory.
   A macro the header has and the table below doesn't is a failure too.

     test_gte_macros include/psyq/gte.h */
#include <ctype.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libgpu.h"
#include "psyq/libgte.h"
#include "gte_macros.h"

/* args: p an address, i a value, a an offset in the instructions; prim: the
   address is a primitive's (whose tag is wider here) */
typedef struct Macro {
    const char *name, *args;
    int prim;
    void (*fn)(void);
    int done;
} Macro;
#define M(name, args, prim) { #name, args, prim, (void (*)(void)) port_gte_##name, 0 }
static Macro macros[] = {
    M(SetRotMatrix, "p", 0), M(SetRotMatrix2, "p", 0), M(SetTransMatrix, "p", 0), M(SetRotTransMatrix, "p", 0),
    M(SetLightMatrix, "p", 0), M(ldtr_v, "p", 0), M(ldfc_sv, "p", 0), M(lddq8, "ii", 0), M(ReadRotMatrix, "p", 0),
    M(sttr, "p", 0), M(ldv0, "p", 0), M(ldv1, "p", 0), M(ldv2, "p", 0), M(ldv3, "ppp", 0), M(ldv3c, "p", 0),
    M(ldv01, "pp", 0), M(ldv01c, "p", 0), M(ldvxy0, "p", 0), M(ldvxy1, "p", 0), M(ldvxy2, "p", 0), M(ldvxy3c, "p", 0), M(ldvxy3cz, "pi", 0), M(ldvz0, "i", 0),
    M(ldvz1, "i", 0), M(ldvz2, "i", 0), M(ldlv0, "p", 0), M(ldclmv, "p", 0), M(ldsv_s, "p", 0), M(lddp, "i", 0),
    M(ldrgb, "p", 0), M(ldrgb_v, "i", 0), M(ldrgb3c, "p", 0), M(ldrgb3, "ppp", 0), M(nccs, "", 0), M(ncct, "", 0),
    M(dpcs, "", 0), M(dpct, "", 0), M(rtps, "", 0), M(rtpt, "", 0), M(nclip, "", 0), M(avsz3, "", 0), M(avsz4, "", 0),
    M(intpl, "", 0), M(rtv0, "", 0), M(rtv0tr, "", 0), M(rtir, "", 0), M(llv0, "", 0), M(llv0tr, "", 0),
    M(stclmv, "p", 0), M(stsv, "p", 0), M(stlvl, "p", 0), M(stlvnl, "p", 0), M(stsxy, "p", 0), M(stsxy0, "p", 0),
    M(stsz, "p", 0), M(stsz12, "pp", 0), M(stsxy01, "pp", 0), M(stsz3c, "p", 0), M(stflg, "p", 0), M(stsxy3, "ppp", 0), M(stsxy3c, "p", 0), M(strgb, "p", 0),
    M(strgb3c, "p", 0), M(stopz, "p", 0), M(stotz, "p", 0), M(stsxy3_g4, "p", 1), M(stsxy3_gt4, "p", 1),
    M(stsxy3_gt3, "p", 1), M(stsxy3_ft3, "p", 1), M(stsxy3_ft4, "p", 1), M(stsxy3_f4, "p", 1), M(strgb3_g3, "p", 1),
    M(strgb3_gt3, "p", 1), M(stsxy3_at, "paaa", 1), M(strgb3_at, "paaa", 1),
    M(ldrgb3c_2, "p", 0), M(stsxy0_at, "pa", 1), M(stsxy1_at, "pa", 1), M(stsxy01_at, "paa", 1),
    M(stsxy01c, "p", 0),
};
#define COUNT (sizeof(macros) / sizeof(macros[0]))
#define SIZE 128                           /* an address's memory */
#define TAG (sizeof(OTTag) - 4)            /* how much wider a tag is here */

static int failures;
static uint32_t state = 1;

static uint32_t rnd(void) {
    uint32_t v = 0;
    int i;

    for (i = 0; i < 4; i++) {
        state = state * 1103515245 + 12345;
        v = v << 8 | (state >> 16 & 0xFF);
    }
    return (v & 7) == 0 ? 0 : (v & 7) == 1 ? 0xFFFFFFFF : v;
}

/* the text of the macro's definition for the PlayStation: the first one */
static char *body_of(char *text, const char *name) {
    static char out[8192];
    char want[64];
    char *p;
    size_t n = 0;

    snprintf(want, sizeof(want), "#define gte_%s(", name);
    p = strstr(text, want);
    if (p == NULL) {
        return NULL;
    }
    p = strchr(p, ')') + 1;
    for (; *p && !(*p == '\n' && p[-1] != '\\') && n + 1 < sizeof(out); p++) {
        out[n++] = *p;
    }
    out[n] = '\0';
    return out;
}

/* the numbers in a macro that is another with some: NAME_at(r0, 4, 8, 12) */
static int numbers(const char *body, int *v) {
    const char *p = strstr(body, "_at(");

    return p != NULL && sscanf(p, "_at(r0, %d, %d, %d)", &v[0], &v[1], &v[2]) == 3;
}

/* the instructions: the strings joined, up to the operands; #a, #b, #c the offsets */
static void code_of(const char *body, const int *at, char *out) {
    const char *p = strstr(body, "__asm__");
    int in = 0;

    for (p = p ? p : ""; *p; p++) {
        if (*p == '"') {
            in = !in;
        } else if (in && *p == '\\') {
            p++;
            *out++ = *p == 'n' ? '\n' : ' ';
        } else if (in) {
            *out++ = *p;
        } else if (*p == '#') {
            out += sprintf(out, "%d", at[p[1] - 'a']);
        } else if (*p == ':') {
            break;
        }
    }
    *out = '\0';
}

static uint32_t reg[32];

/* what a register's name stands for: $N, or %N the macro's operand */
static uint32_t *operand(const char *s, uint32_t *ops) {
    return *s == '%' ? &ops[atoi(s + 1)] : &reg[atoi(s + 1)];
}

/* the instructions done; an address is mem's number * 0x1000 */
static int run(PsxGte *g, char *code, uint32_t *ops, uint8_t mem[3][SIZE]) {
    char *line, *next;

    for (line = code; line && *line; line = next) {
        char op[16], a[16] = "", b[16] = "", c[16] = "";
        int off, n;

        next = strchr(line, '\n');
        if (next) {
            *next++ = '\0';
        }
        if (sscanf(line, " %15s", op) != 1 || strcmp(op, "nop") == 0) {
            continue;
        }
        if (sscanf(line, " %15s %15[^,], %d(%15[^)])", op, a, &off, b) == 4) {
            uint32_t at = *operand(b, ops);
            uint8_t *p = &mem[at >> 12][(at & 0xFFF) + (uint32_t) off];
            int16_t h;
            int32_t w;

            memcpy(&h, p, 2);
            memcpy(&w, p, 4);
            n = atoi(a + 1);
            if (strcmp(op, "lw") == 0) {
                *operand(a, ops) = (uint32_t) w;
            } else if (strcmp(op, "lh") == 0) {
                *operand(a, ops) = (uint32_t) (int32_t) h;
            } else if (strcmp(op, "lhu") == 0) {
                *operand(a, ops) = (uint16_t) h;
            } else if (strcmp(op, "sw") == 0) {
                memcpy(p, operand(a, ops), 4);
            } else if (strcmp(op, "sh") == 0) {
                h = (int16_t) *operand(a, ops);
                memcpy(p, &h, 2);
            } else if (strcmp(op, "lwc2") == 0) {
                psx_gte_write_data(g, (unsigned) n, (uint32_t) w);
            } else if (strcmp(op, "swc2") == 0) {
                uint32_t v = psx_gte_read_data(g, (unsigned) n);
                memcpy(p, &v, 4);
            } else {
                return 0;
            }
        } else if (sscanf(line, " %15s %15[^,], %15[^,], %15s", op, a, b, c) == 4) {
            if (strcmp(op, "sll") == 0) {
                *operand(a, ops) = *operand(b, ops) << atoi(c);
            } else if (strcmp(op, "or") == 0) {
                *operand(a, ops) = *operand(b, ops) | *operand(c, ops);
            } else {
                return 0;
            }
        } else if (sscanf(line, " %15s %15[^,], %15s", op, a, b) == 3) {
            n = atoi(b + 1);
            if (strcmp(op, "ctc2") == 0) {
                psx_gte_write_ctrl(g, (unsigned) n, *operand(a, ops));
            } else if (strcmp(op, "mtc2") == 0) {
                psx_gte_write_data(g, (unsigned) n, *operand(a, ops));
            } else if (strcmp(op, "cfc2") == 0) {
                *operand(a, ops) = psx_gte_read_ctrl(g, (unsigned) n);
            } else if (strcmp(op, "mfc2") == 0) {
                *operand(a, ops) = psx_gte_read_data(g, (unsigned) n);
            } else {
                return 0;
            }
        } else {
            return 0;
        }
    }
    return 1;
}

typedef void (*F0)(void);
typedef void (*F1)(void *);
typedef void (*F2)(void *, void *);
typedef void (*F3)(void *, void *, void *);
typedef void (*Fi)(int32_t);
typedef void (*Fii)(int32_t, int32_t);
typedef void (*Fpi)(const void *, int32_t);
typedef void (*Fat1)(void *, int);
typedef void (*Fat2)(void *, int, int);
typedef void (*Fat)(void *, int, int, int);

static void bad(const char *name, const char *what) {
    printf("gte_%s: %s\n", name, what);
    failures++;
}

static void one(char *text, Macro *m) {
    static uint8_t theirs[3][SIZE], ours[3][SIZE + 16];
    static char code[8192];
    char *body = body_of(text, m->name), *cmd, other[64];
    int at[3] = { 8, 20, 32 };
    unsigned command = 0;
    int i, k, times;

    if (body == NULL) {
        return; /* (the header has no such macro: the port may have more) */
    }
    if (sscanf(body, " gte_%63[a-z0-9_](r0)", other) == 1 && strstr(other, "_at") == NULL) {
        body = body_of(text, other); /* (the same as another) */
    }
    cmd = strstr(body, "GTE_COMMAND"); /* (or GTE_COMMAND_3: the same word) */
    if (cmd) {
        command = (unsigned) strtoul(strchr(cmd, '(') + 1, NULL, 0);
    }
    if (numbers(body, at)) {
        body = body_of(text, strncmp(m->name, "strgb", 5) == 0 ? "strgb3_at" : "stsxy3_at");
    }
    for (times = 0; times < 200; times++) {
        PsxGte *g = port_gte(), before, want;
        uint32_t ops[4] = { 0, 0x1000, 0x2000, 0 };
        size_t tag = m->prim ? TAG : 0;

        for (i = 0; i < 32; i++) {
            psx_gte_write_ctrl(g, (unsigned) i, rnd());
        }
        for (i = 0; i < 28; i++) {
            psx_gte_write_data(g, (unsigned) i, rnd());
        }
        for (i = 0; i < 3; i++) {
            for (k = 0; k < SIZE; k++) {
                theirs[i][k] = (uint8_t) rnd();
            }
            memcpy(ours[i] + tag, theirs[i], SIZE);
        }
        for (i = 0; m->args[i] != '\0'; i++) {
            if (m->args[i] == 'i') {
                ops[i] = rnd();
            }
        }
        before = want = *g;
        if (cmd) {
            psx_gte_op(&want, command);
        } else {
            code_of(body, at, code);
            if (*code == '\0' || !run(&want, code, ops, theirs)) {
                bad(m->name, "its instructions aren't understood");
                return;
            }
        }
        *g = before;
        if (strcmp(m->args, "") == 0) {
            ((F0) m->fn)();
        } else if (strcmp(m->args, "p") == 0) {
            ((F1) m->fn)(ours[0]);
        } else if (strcmp(m->args, "pp") == 0) {
            ((F2) m->fn)(ours[0], ours[1]);
        } else if (strcmp(m->args, "ppp") == 0) {
            ((F3) m->fn)(ours[0], ours[1], ours[2]);
        } else if (strcmp(m->args, "i") == 0) {
            ((Fi) m->fn)((int32_t) ops[0]);
        } else if (strcmp(m->args, "ii") == 0) {
            ((Fii) m->fn)((int32_t) ops[0], (int32_t) ops[1]);
        } else if (strcmp(m->args, "pi") == 0) {
            ((Fpi) m->fn)(ours[0], (int32_t) ops[1]);
        } else if (strcmp(m->args, "pa") == 0) {
            ((Fat1) m->fn)(ours[0], at[0]);
        } else if (strcmp(m->args, "paa") == 0) {
            ((Fat2) m->fn)(ours[0], at[0], at[1]);
        } else {
            ((Fat) m->fn)(ours[0], at[0], at[1], at[2]);
        }
        for (i = 0; i < 32; i++) {
            if (psx_gte_read_data(g, (unsigned) i) != psx_gte_read_data(&want, (unsigned) i) ||
                psx_gte_read_ctrl(g, (unsigned) i) != psx_gte_read_ctrl(&want, (unsigned) i)) {
                bad(m->name, "other registers");
                return;
            }
        }
        for (i = 0; i < 3; i++) {
            if (memcmp(ours[i] + tag, theirs[i], SIZE) != 0) {
                bad(m->name, "other memory");
                return;
            }
        }
    }
    m->done = 1;
}

int main(int argc, char **argv) {
    FILE *f = argc == 2 ? fopen(argv[1], "rb") : NULL;
    static char text[1 << 18];
    const char *p = text;
    size_t i;
    int n = 0;

    if (f == NULL) {
        printf("usage: test_gte_macros include/psyq/gte.h\n");
        return 2;
    }
    text[fread(text, 1, sizeof(text) - 1, f)] = '\0';
    fclose(f);
    for (i = 0; i < COUNT; i++) {
        one(text, &macros[i]);
        n += macros[i].done;
    }
    /* every one the header gives the port */
    while ((p = strstr(p, "port_gte_")) != NULL) {
        char name[64];

        p += 9;
        if (sscanf(p, "%63[A-Za-z0-9_](", name) == 1 && p[strlen(name)] == '(') {
            for (i = 0; i < COUNT && strcmp(macros[i].name, name) != 0; i++) {
            }
            if (i == COUNT) {
                bad(name, "not in the port (port/gte/gte_macros.c, and this test's table)");
            } else if (!macros[i].done) {
                bad(name, "not compared");
            }
        }
    }
    printf("%d macros, %d failures\n", n, failures);
    return failures != 0 || n == 0;
}
