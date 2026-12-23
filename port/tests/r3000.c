/* C20H25N3O: the tests' R3000A interpreter (r3000.h). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "r3000.h"

#define RETURN 0xFFFFFFFCu /* where a call returns to: the end */

static void stop(R3000 *c, const char *why, uint32_t what) {
    fprintf(stderr, "r3000: %s (%08X) at %08X\n", why, what, c->pc);
    abort();
}

int r3000_load(R3000 *c, const uint8_t *exe, uint32_t size) {
    uint32_t addr, n;

    if (size < 0x800 || memcmp(exe, "PS-X EXE", 8) != 0) {
        return 0;
    }
    memcpy(&addr, exe + 0x18, 4);
    memcpy(&n, exe + 0x1C, 4);
    addr &= 0x1FFFFF;
    if (n > size - 0x800 || addr + n > sizeof(c->ram)) {
        return 0;
    }
    memcpy(c->ram + addr, exe + 0x800, n);
    return 1;
}

void *r3000_at(R3000 *c, uint32_t addr) {
    if ((addr & 0x1FFFFC00) == 0x1F800000) {
        return &c->scratch[addr & 0x3FF];
    }
    if ((addr & 0x1FFFFFFF) >= sizeof(c->ram)) {
        stop(c, "an address that is neither RAM nor the scratchpad", addr);
    }
    return &c->ram[addr & 0x1FFFFF];
}

uint32_t r3000_lw(R3000 *c, uint32_t addr) {
    uint32_t v;

    if (addr & 3) {
        stop(c, "an unaligned word", addr);
    }
    memcpy(&v, r3000_at(c, addr), 4);
    return v;
}

void r3000_sw(R3000 *c, uint32_t addr, uint32_t v) {
    if (addr & 3) {
        stop(c, "an unaligned word", addr);
    }
    memcpy(r3000_at(c, addr), &v, 4);
}

static uint32_t lh(R3000 *c, uint32_t addr) {
    uint16_t v;

    if (addr & 1) {
        stop(c, "an unaligned halfword", addr);
    }
    memcpy(&v, r3000_at(c, addr), 2);
    return v;
}

uint32_t r3000_call(R3000 *c, uint32_t pc, int nargs, const uint32_t *args) {
    uint32_t next, steps = 0;
    int load_reg = 0; /* a load on its way: its register has it an instruction later */
    uint32_t load_val = 0;
    int i;

    c->r[29] = 0x801FFF00;
    c->r[31] = RETURN;
    for (i = 0; i < nargs; i++) {
        if (i < 4) {
            c->r[4 + i] = args[i];
        } else {
            r3000_sw(c, c->r[29] + 4 * i, args[i]);
        }
    }
    c->pc = pc;
    next = pc + 4;
    while (c->pc != RETURN) {
        uint32_t w = r3000_lw(c, c->pc);
        uint32_t op = w >> 26, rs = w >> 21 & 31, rt = w >> 16 & 31, rd = w >> 11 & 31, sh = w >> 6 & 31;
        uint32_t a = c->r[rs], b = c->r[rt], imm = w & 0xFFFF, se = (uint32_t) (int32_t) (int16_t) imm;
        uint32_t after = next + 4, link = c->pc + 8, v = 0;
        uint32_t target = c->pc + 4 + (se << 2);
        int out = 0;      /* the register written now */
        int new_reg = 0;  /* a load started */
        uint32_t new_val = 0;

        if (++steps > 50000000) {
            stop(c, "no end in sight", steps);
        }
        switch (op) {
        case 0:
            switch (w & 63) {
            case 0x00: out = rd; v = b << sh; break;
            case 0x02: out = rd; v = b >> sh; break;
            case 0x03: out = rd; v = (uint32_t) ((int32_t) b >> sh); break;
            case 0x04: out = rd; v = b << (a & 31); break;
            case 0x06: out = rd; v = b >> (a & 31); break;
            case 0x07: out = rd; v = (uint32_t) ((int32_t) b >> (a & 31)); break;
            case 0x08: after = a; break;
            case 0x09: after = a; out = rd; v = link; break;
            case 0x10: out = rd; v = c->hi; break;
            case 0x11: c->hi = a; break;
            case 0x12: out = rd; v = c->lo; break;
            case 0x13: c->lo = a; break;
            case 0x18: {
                int64_t m = (int64_t) (int32_t) a * (int32_t) b;
                c->lo = (uint32_t) m; c->hi = (uint32_t) (m >> 32); break;
            }
            case 0x19: {
                uint64_t m = (uint64_t) a * b;
                c->lo = (uint32_t) m; c->hi = (uint32_t) (m >> 32); break;
            }
            case 0x1A:
                if (b == 0) {
                    c->lo = (int32_t) a < 0 ? 1 : 0xFFFFFFFF; c->hi = a;
                } else if (a == 0x80000000 && b == 0xFFFFFFFF) {
                    c->lo = a; c->hi = 0;
                } else {
                    c->lo = (uint32_t) ((int32_t) a / (int32_t) b); c->hi = (uint32_t) ((int32_t) a % (int32_t) b);
                }
                break;
            case 0x1B: c->lo = b ? a / b : 0xFFFFFFFF; c->hi = b ? a % b : a; break;
            case 0x20: out = rd; v = a + b; /* (an overflow would be an exception) */
                if (~(a ^ b) & (a ^ v) & 0x80000000) stop(c, "an overflow", v);
                break;
            case 0x21: out = rd; v = a + b; break;
            case 0x22: out = rd; v = a - b;
                if ((a ^ b) & (a ^ v) & 0x80000000) stop(c, "an overflow", v);
                break;
            case 0x23: out = rd; v = a - b; break;
            case 0x24: out = rd; v = a & b; break;
            case 0x25: out = rd; v = a | b; break;
            case 0x26: out = rd; v = a ^ b; break;
            case 0x27: out = rd; v = ~(a | b); break;
            case 0x2A: out = rd; v = (int32_t) a < (int32_t) b; break;
            case 0x2B: out = rd; v = a < b; break;
            default: stop(c, "an instruction it doesn't know", w);
            }
            break;
        case 1:
            if (rt & 16) { out = 31; v = link; }
            if ((rt & 1) ? (int32_t) a >= 0 : (int32_t) a < 0) after = target;
            break;
        case 2: after = (c->pc & 0xF0000000) | (w & 0x3FFFFFF) << 2; break;
        case 3: after = (c->pc & 0xF0000000) | (w & 0x3FFFFFF) << 2; out = 31; v = link; break;
        case 4: if (a == b) after = target; break;
        case 5: if (a != b) after = target; break;
        case 6: if ((int32_t) a <= 0) after = target; break;
        case 7: if ((int32_t) a > 0) after = target; break;
        case 8: out = rt; v = a + se;
            if (~(a ^ se) & (a ^ v) & 0x80000000) stop(c, "an overflow", v);
            break;
        case 9: out = rt; v = a + se; break;
        case 10: out = rt; v = (int32_t) a < (int32_t) se; break;
        case 11: out = rt; v = a < se; break;
        case 12: out = rt; v = a & imm; break;
        case 13: out = rt; v = a | imm; break;
        case 14: out = rt; v = a ^ imm; break;
        case 15: out = rt; v = imm << 16; break;
        case 16: /* the status register, read and written: as if it were 0 */
            if (rs == 0) {
                new_reg = rt;
            } else if (rs != 4) {
                stop(c, "an instruction it doesn't know", w);
            }
            break;
        case 18:
            if (w & 0x02000000) { psx_gte_op(&c->gte, w); break; }
            switch (rs) {
            case 0: new_reg = rt; new_val = psx_gte_read_data(&c->gte, rd); break;
            case 2: new_reg = rt; new_val = psx_gte_read_ctrl(&c->gte, rd); break;
            case 4: psx_gte_write_data(&c->gte, rd, b); break;
            case 6: psx_gte_write_ctrl(&c->gte, rd, b); break;
            default: stop(c, "an instruction it doesn't know", w);
            }
            break;
        case 32: new_reg = rt; new_val = (uint32_t) (int32_t) *(int8_t *) r3000_at(c, a + se); break;
        case 33: new_reg = rt; new_val = (uint32_t) (int32_t) (int16_t) lh(c, a + se); break;
        case 35: new_reg = rt; new_val = r3000_lw(c, a + se); break;
        case 36: new_reg = rt; new_val = *(uint8_t *) r3000_at(c, a + se); break;
        case 37: new_reg = rt; new_val = lh(c, a + se); break;
        case 40: *(uint8_t *) r3000_at(c, a + se) = (uint8_t) b; break;
        case 41: (void) lh(c, a + se); memcpy(r3000_at(c, a + se), &b, 2); break;
        case 43: r3000_sw(c, a + se, b); break;
        case 50: psx_gte_write_data(&c->gte, rt, r3000_lw(c, a + se)); break;
        case 58: r3000_sw(c, a + se, psx_gte_read_data(&c->gte, rt)); break;
        default: stop(c, "an instruction it doesn't know", w);
        }
        if (load_reg && load_reg != new_reg) {
            c->r[load_reg] = load_val;
        }
        load_reg = new_reg;
        load_val = new_val;
        if (out) {
            c->r[out] = v;
        }
        c->r[0] = 0;
        c->pc = next;
        next = after;
        /* (a hooked function: its delay slot has run once pc is there) */
        if (c->hook && c->pc != RETURN && c->hook(c, c->pc)) {
            if (load_reg) {
                c->r[load_reg] = load_val;
                load_reg = 0;
            }
            c->pc = c->r[31];
            next = c->pc + 4;
        }
    }
    if (load_reg) {
        c->r[load_reg] = load_val;
    }
    return c->r[2];
}
