/* C20H25N3O: an R3000A interpreter, for the tests that run the game's
   own instructions, from the player's executable, beside the port's C
   (docs/PORT.md, "Tests").  Integer instructions with their branch and
   load delay slots, the GTE through port/gte/gte.c; no exceptions, no
   caches, no hardware registers but through a hook of the caller's.
   tools/src/equiv.c uses it too (docs/DECOMPILING.md, "Near misses"). */
#ifndef PORT_TESTS_R3000_H
#define PORT_TESTS_R3000_H

#include <stdint.h>

#include "gte.h"

typedef struct R3000 {
    uint32_t r[32];
    uint32_t hi, lo, pc;
    PsxGte gte;
    uint8_t ram[0x200000];
    uint8_t scratch[0x400];
    /* called at each function called or jumped to: 1 when it did the
       function's work (v0 set), which then isn't run */
    int (*hook)(struct R3000 *cpu, uint32_t pc);
    /* the rest may stay 0 */
    uint8_t *code; /* more memory, at R3000_CODE: a function from elsewhere */
    uint32_t code_size;
    /* called before each load and store of the code (not the fetches) */
    void (*access)(struct R3000 *cpu, uint32_t addr, int size, int store);
    /* an address that is no memory: *value is the store's, or gets the load's */
    void (*io)(struct R3000 *cpu, uint32_t addr, int size, int store, uint32_t *value);
    /* called instead of ending the process; mustn't return */
    void (*fail)(struct R3000 *cpu, const char *why, uint32_t what);
    uint32_t max_steps; /* 0: 50 million */
    uint32_t steps;     /* of the last call */
} R3000;

#define R3000_CODE 0x80800000u /* where j and jal still reach */

/* loads a PS-X EXE's text; 0 if it isn't one */
int r3000_load(R3000 *cpu, const uint8_t *exe, uint32_t size);
/* the byte an address is: RAM or the scratchpad (else the test stops) */
void *r3000_at(R3000 *cpu, uint32_t addr);
uint32_t r3000_lw(R3000 *cpu, uint32_t addr);
void r3000_sw(R3000 *cpu, uint32_t addr, uint32_t value);
/* calls the function at pc with its arguments (the stack at the end of
   RAM), and gives its v0 */
uint32_t r3000_call(R3000 *cpu, uint32_t pc, int nargs, const uint32_t *args);

/* the same with the registers as they are (its return address is set) */
uint32_t r3000_run(R3000 *cpu, uint32_t pc);

#endif /* PORT_TESTS_R3000_H */
