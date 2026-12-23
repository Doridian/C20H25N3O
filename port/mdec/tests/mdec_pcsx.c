/* C20H25N3O: the port's MDEC (port/mdec/mdec.h) with PCSX-ReARMed's
   arithmetic, for `make port-check` only (docs/PORT.md, "Against the
   emulator"): the emulator's IDCT and colours round otherwise than the
   console's, which port/mdec/mdec.c follows, so with the emulator's own
   decoder in the port the movies' pictures have to be equal, and any other
   difference shows.

   The decoder is the emulator's libpcsxcore/mdec.c, from where
   tools/get_psx_core.sh put its source (PORT_MDEC_PCSX, a directory; nothing
   of it is in the repository).  What it takes from the rest of the emulator is
   here: a RAM for its DMA; its events and interrupts are dropped. */
#include <stdint.h>
#include <stdio.h>
#include <string.h>

/* ---- the port's: what is asked, how much comes out, when ---- */
#define psx_mdec_write own_write
#include "../mdec.c"
#undef psx_mdec_write

/* ---- the emulator's (its headers left out) ---- */
#define __MDEC_H__
#define __P_MDEC_H__

typedef uint8_t u8;
typedef int8_t s8;
typedef uint16_t u16;
typedef int16_t s16;
typedef uint32_t u32;
typedef int32_t s32;

#define SWAP16(x) (x)
#define SWAP32(x) (x)
#define INVALID_PTR NULL
#define PSXINT_MDECINDMA 0
#define PSXINT_MDECOUTDMA 1
#define DMA_INTERRUPT(n) ((void) 0)
#define set_event(a, b) ((void) 0)
#define log_unhandled(...) fprintf(stderr, "mdec: " __VA_ARGS__)
#define gzfreeze(p, n) ((void) 0)
#define HW_DMA0_CHCR dma_chcr[0]
#define HW_DMA1_CHCR dma_chcr[1]

#define RAM_WORDS (0x200000 / 4)
#define IN_AT 0x100000
#define OUT_AT 0x180000

static u32 ram[RAM_WORDS];
static u32 dma_chcr[2];
static struct {
    struct {
        u8 *psxM;
    } ptrs;
    u32 cycle;
} psxRegs = { { (u8 *) ram }, 0 };
static struct {
    int Mdec;
} Config; /* 0: colour */

static void *getDmaRam(u32 adr, u32 *words_max) {
    adr &= 0x1FFFFC;
    *words_max = RAM_WORDS - adr / 4;
    return ram + adr / 4;
}

void mdecWrite1(u32 data);
void psxDma0(u32 madr, u32 bcr, u32 chcr);
void psxDma1(u32 madr, u32 bcr, u32 chcr);
void mdec1Interrupt(void);

#define idct emu_idct
#include MDEC_PCSX_SOURCE
#undef idct

/* ---- a decoded frame's pixels, the emulator's in the port's place ---- */
static u32 request[0x10000 + 1];
static size_t request_len, request_words; /* what is there; the whole of it, 0: a command is next */

static size_t parameters(uint32_t command) {
    switch (command >> 29) {
    case 1:
        return command & 0xFFFF;
    case 2:
        return command & 1 ? 32 : 16;
    case 3:
        return 32;
    default:
        return 0;
    }
}

static void emulate(PsxMdec *m) {
    size_t blocks = (request_len - 1) / 32;
    size_t out = (m->out_len - m->out_pos) & ~(size_t) 31;

    memcpy(ram + IN_AT / 4, request + 1, blocks * 32 * 4);
    mdecWrite0(request[0]);
    dma_chcr[0] = 0x01000201;
    psxDma0(IN_AT, (u32) blocks << 16 | 32, 0x01000201);
    mdec0Interrupt();
    if (request[0] >> 29 == 1 && out != 0) {
        dma_chcr[1] = 0x01000200;
        psxDma1(OUT_AT, (u32) (out / 32) << 16 | 32, 0x01000200);
        memcpy(m->out + m->out_pos, ram + OUT_AT / 4, out * 4);
        mdec1Interrupt();
    }
}

void psx_mdec_write(PsxMdec *m, const uint32_t *words, size_t n) {
    static int made;
    size_t i;

    if (!made) {
        made = 1;
        mdecInit();
        mdecWrite1(0x80000000);
    }
    own_write(m, words, n);
    for (i = 0; i < n; i++) {
        if (request_words == 0) {
            request_len = 0;
            request_words = 1 + parameters(words[i]);
        }
        request[request_len++] = words[i];
        if (request_len == request_words) {
            request_words = 0;
            if (request_len > 32) {
                emulate(m);
            }
        }
    }
}
