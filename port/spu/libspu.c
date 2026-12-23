/* C20H25N3O: Psy-Q's libspu, the functions the game reaches, for the
 * port.
 *
 * Translated from the game's own copy of the library (asm/libspu/, the
 * objects lib_objects.us.txt names, and SpuInit, SpuRead and SpuWrite), so that the SPU sees the
 * same register writes in the same order with the same values.  What the
 * port does differently, and only that:
 *   - the registers are port/spu's SPU (spu.h), not memory at 0x1F801C00;
 *   - DMA is the SPU's psxspu_dma_write(), done at once, and the DMA
 *     interrupt's handler (_spu_FiDMA) runs right after it, from the caller, but for the game's own callback
 *     (libspu_port_poll());
 *     the DMA controller's own registers (DPCR, MADR, BCR, CHCR, the delay
 *     register at 0x1F801014) have no counterpart;
 *   - the kernel's event for a finished transfer is a flag;
 *   - _spu_FwaitFs, a busy loop, runs the SPU for LIBSPU_WAIT_SAMPLES samples
 *     (libspu_port.h), the output kept for libspu_port_render();
 *   - the shadow registers of SpuSetEnv's deferred mode (bit 0 of the state
 *     _SpuSetAnyVoice tests) aren't there: nothing in the game sets it.
 * Nothing here is Sony's code: it is C written from what the library's
 * machine code does.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "libspu_int.h"
#include "libspu_port.h"
#include "port.h"

/* ---- the host side ---- */

static PsxSpu *spu;
static int own_spu;
static LibspuTrace trace;
static void *trace_ctx;

/* samples the libraries' waits ran ahead, for libspu_port_render() */
#define AHEAD_MAX 4096
static int16_t ahead[AHEAD_MAX][2];
static float ahead_hq[AHEAD_MAX][2]; /* the SPU's high-quality output beside them */
static size_t ahead_r, ahead_n;

void libspu_port_init(PsxSpu *s) {
    if (own_spu && spu != s)
        psxspu_destroy(spu);
    own_spu = 0;
    spu = s;
    ahead_r = ahead_n = 0;
}

PsxSpu *libspu_port_spu(void) {
    if (!spu) {
        spu = psxspu_create();
        own_spu = 1;
        if (!spu) {
            fprintf(stderr, "libspu: out of memory\n");
            abort();
        }
    }
    return spu;
}

void libspu_port_set_trace(LibspuTrace fn, void *ctx) {
    trace = fn;
    trace_ctx = ctx;
}

static LibspuReadHook read_hook;
static void *read_hook_ctx;

void libspu_port_set_read_hook(LibspuReadHook fn, void *ctx) {
    read_hook = fn;
    read_hook_ctx = ctx;
}

void libspu_port_render_hq(int16_t *out, float *hq, size_t frames) {
    PsxSpu *s = libspu_port_spu();
    for (size_t i = 0; i < frames; i++) {
        float h[2];
        if (ahead_n) {
            out[2 * i] = ahead[ahead_r][0];
            out[2 * i + 1] = ahead[ahead_r][1];
            h[0] = ahead_hq[ahead_r][0];
            h[1] = ahead_hq[ahead_r][1];
            ahead_r = (ahead_r + 1) % AHEAD_MAX;
            ahead_n--;
        } else
            psxspu_tick_hq(s, out + 2 * i, h);
        libspu_port_poll();
        if (hq) {
            hq[2 * i] = h[0];
            hq[2 * i + 1] = h[1];
        }
    }
}

void libspu_port_render(int16_t *out, size_t frames) {
    libspu_port_render_hq(out, NULL, frames);
}

size_t libspu_port_ahead(void) {
    return ahead_n;
}

static void (*voice_call)(void), (*voice_write)(void); /* (libspu_port.h) */

void libspu_port_set_voice_call(void (*call)(void), void (*write)(void)) {
    voice_call = call;
    voice_write = write;
}

void libspu_reg_write(unsigned reg, uint16_t value) {
    if (voice_write && reg < SPU_VOICE(24, 0))
        voice_write();
    if (trace)
        trace(trace_ctx, 0, reg, value, NULL, 0);
    psxspu_write(libspu_port_spu(), reg, value);
}

uint16_t libspu_reg_read(unsigned reg) {
    uint16_t v = psxspu_read(libspu_port_spu(), reg);
    return read_hook ? read_hook(read_hook_ctx, reg, v) : v;
}

#define W(reg, v) libspu_reg_write((reg), (uint16_t)(v))
#define R(reg)    libspu_reg_read(reg)

/* ---- the library's state ---- */

static int32_t trans_by_io;     /* transfers by I/O, not DMA */
static int32_t trans_mode;      /* SpuSetTransferMode's argument */
static uint16_t tsa;            /* the transfer start address, in 8-byte units */
static int32_t mem_mode = 2;
static int32_t mem_shift = 3;
static int32_t mem_unit = 8;
static int32_t mem_mask = 7;
static int32_t in_transfer = 1; /* 1 when no transfer is going on */
static void (*transfer_callback)(void);
static void (*irq_callback)(void);
static int32_t dma_reading;     /* the DMA under way reads SPU RAM */
static int32_t started;         /* SpuStart has run */
static int by_host;             /* libspu_port_callbacks_by_host() */
static int transferring;        /* then: a DMA begun whose callback hasn't come */
static int dma_event;           /* the kernel event (HwSPU, EvSpCOMP): delivered */
static int callback_due;        /* the transfer's callback is to be called */
static int irq_due;             /* ... the SPU's interrupt's */
static uint16_t key_shadow[10];
static uint16_t voice_note[24] = {
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
    0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000, 0xC000,
}; /* each voice's centre note (SpuSetVoiceAttr's) */
static uint32_t rev_reserve;    /* the reverb work area is reserved */
static uint32_t rev_start;      /* the reverb work area's start, 8-byte units */
static int32_t rev_on;          /* SpuSetReverb's */
static int32_t rev_mode;
static uint16_t rev_depth[2];
static int32_t rev_delay, rev_feedback;
/* the ten modes' (libspu_port_load_tables) */
static uint32_t rev_starts[10] = { 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE, 0xFFFE };
static uint16_t rev_presets[10][32]; /* registers 0x1C0-0x1FE */
static int rev_loaded;
static uint32_t rev_default_start = 0xFFFE; /* reverb mode 0's work area */

/* the SPU RAM allocator (SpuInitMalloc's table) */
typedef struct SpuMallocRec {
    uint32_t addr; /* | 0x80000000 free, | 0x40000000 the rest of RAM */
    uint32_t size;
} SpuMallocRec;
static int32_t malloc_max;
static int32_t malloc_last;
static SpuMallocRec *malloc_rec;

#define MALLOC_FREE  0x80000000u
#define MALLOC_TAIL  0x40000000u
#define MALLOC_ADDR  0x0FFFFFFFu
#define MALLOC_EMPTY 0x2FFFFFFFu

/* ---- spu.c: the core ---- */

static void wait_fs(void) { /* _spu_FwaitFs */
    PsxSpu *s = libspu_port_spu();
    if (trace)
        trace(trace_ctx, 3, 0, 0, NULL, LIBSPU_WAIT_SAMPLES);
    for (int i = 0; i < LIBSPU_WAIT_SAMPLES && ahead_n < AHEAD_MAX; i++) {
        size_t k = (ahead_r + ahead_n) % AHEAD_MAX;
        psxspu_tick_hq(s, ahead[k], ahead_hq[k]);
        ahead_n++;
    }
}

static void timeout(const char *what) {
    printf("SPU:T/O [%s]\n", what);
}

/* SPU RAM's halfwords from the game's memory, where they are bytes (the
   disc's VAG data), little-endian, on any host (docs/PORT.md, "Big-endian
   and 32-bit hosts") */
static uint16_t le_half(const uint16_t *p) {
    const uint8_t *b = (const uint8_t *)p;
    return (uint16_t)(b[0] | b[1] << 8);
}

static void halves_le(uint16_t *p, size_t n) {
#if __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
    for (size_t i = 0; i < n; i++)
        p[i] = __builtin_bswap16(p[i]);
#else
    (void)p;
    (void)n;
#endif
}

static void write_by_io(const uint16_t *addr, uint32_t size) { /* _spu_writeByIO */
    uint16_t stat = R(0x1AE) & 0x7FF;
    W(0x1A6, tsa);
    wait_fs();
    while (size) {
        uint32_t n = size > 0x40 ? 0x40 : size;
        for (uint32_t i = 0; i < n; i += 2)
            W(0x1A8, le_half(addr++));
        W(0x1AA, (R(0x1AA) & 0xFFCF) | 0x10);
        wait_fs();
        if (R(0x1AE) & 0x400) {
            uint32_t i = 1;
            for (;;) {
                if (i >= 0xF01) {
                    timeout("wait (wrdy H -> L)");
                    break;
                }
                i++;
                if (!(R(0x1AE) & 0x400))
                    break;
            }
        }
        size -= n;
        wait_fs();
        wait_fs();
    }
    W(0x1AA, R(0x1AA) & 0xFFCF);
    if ((R(0x1AE) & 0x7FF) != stat) {
        uint32_t i = 1;
        for (;;) {
            if (i >= 0xF01) {
                timeout("wait (dmaf clear/W)");
                break;
            }
            i++;
            if ((R(0x1AE) & 0x7FF) == stat)
                break;
        }
    }
}

static int32_t spu_init(int32_t mode) { /* _spu_init */
    trans_by_io = 0;
    tsa = 0;
    W(0x180, 0);
    W(0x182, 0);
    W(0x1AA, 0);
    wait_fs();
    W(0x180, 0);
    W(0x182, 0);
    if (R(0x1AE) & 0x7FF) {
        uint32_t i = 1;
        for (;;) {
            if (i >= 0xF01) {
                timeout("wait (reset)");
                break;
            }
            i++;
            if (!(R(0x1AE) & 0x7FF))
                break;
        }
    }
    mem_mode = 2;
    mem_shift = 3;
    mem_unit = 8;
    mem_mask = 7;
    W(0x1AC, 4);
    W(0x184, 0);
    W(0x186, 0);
    W(0x18C, 0xFFFF);
    W(0x18E, 0xFFFF);
    W(0x198, 0);
    W(0x19A, 0);
    memset(key_shadow, 0, sizeof key_shadow);
    if (!mode) {
        /* a silent block that loops on itself, at 0x1000, for every voice */
        static const uint16_t silence[8] = {0x0707, 0x0707, 0x0707, 0x0707, 0x0707, 0x0707, 0x0707, 0x0707};
        tsa = 0x200;
        W(0x190, 0);
        W(0x192, 0);
        W(0x194, 0);
        W(0x196, 0);
        W(0x1B0, 0);
        W(0x1B2, 0);
        W(0x1B4, 0);
        W(0x1B6, 0);
        write_by_io(silence, 0x10);
        for (int v = 0; v < 24; v++) {
            W(SPU_VOICE(v, 0x0), 0);
            W(SPU_VOICE(v, 0x2), 0);
            W(SPU_VOICE(v, 0x4), 0x3FFF);
            W(SPU_VOICE(v, 0x6), 0x200);
            W(SPU_VOICE(v, 0x8), 0);
            W(SPU_VOICE(v, 0xA), 0);
        }
        W(0x188, 0xFFFF);
        W(0x18A, 0xFF);
        wait_fs();
        wait_fs();
        wait_fs();
        wait_fs();
        W(0x18C, 0xFFFF);
        W(0x18E, 0xFF);
        wait_fs();
        wait_fs();
        wait_fs();
        wait_fs();
    }
    in_transfer = 1;
    W(0x1AA, 0xC000);
    transfer_callback = NULL;
    irq_callback = NULL;
    return 0;
}

/* the DMA interrupt's handler (_spu_FiDMA), up to what it calls */
static int dma_open; /* a transfer it hasn't ended yet */

static void fi_dma_end(void) {
    dma_open = 0;
    if (!dma_reading) {
        wait_fs();
        wait_fs();
        wait_fs();
    }
    W(0x1AA, R(0x1AA) & 0xFFCF);
    for (uint32_t i = 1; (R(0x1AA) & 0x30) && i < 0xF01; i++)
        ;
}

/* a transfer done.  With the game's callback, the interrupt comes with it
   (libspu_port_poll: never inside the call); else at once */
static void fi_dma(void) {
    dma_open = 1;
    if (transfer_callback) {
        callback_due = 1;
    } else {
        fi_dma_end();
        dma_event = 1; /* DeliverEvent(HwSPU, EvSpCOMP) */
    }
}

/* _spu_t: 0 set up a DMA read, 1 a DMA write, 2 set the address, 3 start */
static int32_t spu_t(int32_t mode, uint32_t a1, uint16_t *data, uint32_t size) {
    switch (mode) {
    case 2:
        tsa = (uint16_t)(a1 >> mem_shift);
        W(0x1A6, tsa);
        return 0;
    case 1:
    case 0: {
        dma_reading = mode == 0;
        if (R(0x1A6) != tsa) {
            uint32_t i = 1;
            for (;;) {
                if (i >= 0xF01)
                    return -2;
                if (R(0x1A6) == tsa)
                    break;
                i++;
            }
        }
        if (mode == 1)
            W(0x1AA, (R(0x1AA) & 0xFFCF) | 0x20);
        else
            W(0x1AA, R(0x1AA) | 0x30);
        return 0;
    }
    case 3: {
        uint16_t want = dma_reading == 1 ? 0x30 : 0x20;
        if ((R(0x1AA) & 0x30) != want) {
            uint32_t i = 1;
            for (;;) {
                if (i >= 0xF01)
                    return -2;
                if ((R(0x1AA) & 0x30) == want)
                    break;
                i++;
            }
        }
        /* DMA channel 4: blocks of 16 words, size rounded up to one */
        uint32_t blocks = (size >> 6) + ((size & 0x3F) != 0);
        size_t n = (size_t)blocks * 32, have = (size + 1) / 2;
        PsxSpu *s = libspu_port_spu();
        if (dma_reading) {
            uint16_t *tmp = calloc(n, 2);
            if (!tmp)
                abort();
            psxspu_dma_read(s, tmp, n);
            halves_le(tmp, n);
            memcpy(data, tmp, have * 2);
            free(tmp);
            if (trace)
                trace(trace_ctx, 2, 0, 0, NULL, n);
        } else {
            /* the PlayStation's DMA reads past the caller's data to the end
               of the block; the port sends zeros there */
            uint16_t *tmp = calloc(n, 2);
            if (!tmp)
                abort();
            memcpy(tmp, data, have * 2);
            halves_le(tmp, n);
            if (trace)
                trace(trace_ctx, 1, 0, 0, tmp, n);
            psxspu_dma_write(s, tmp, n);
            free(tmp);
        }
        fi_dma();
        return 0;
    }
    }
    return 0;
}

static uint32_t spu_write(uint16_t *addr, uint32_t size) { /* _spu_write */
    if (!trans_by_io) {
        spu_t(2, (uint32_t)tsa << mem_shift, NULL, 0);
        spu_t(1, 0, NULL, 0);
        if (transferring) /* (an interrupt's, begun before the last one's end:
                             the DMA's channel is busy, and its start ignored) */
            return size;
        transferring = by_host && transfer_callback;
        spu_t(3, 0, addr, size);
    } else
        write_by_io(addr, size);
    return size;
}

/* _spu_FsetRXX: a register (index in halfwords) set to a value, or to an
   address in bytes */
static void fset_rxx(int32_t index, uint32_t value, int32_t is_addr) {
    W((unsigned)index * 2, is_addr ? value >> mem_shift : value);
}

/* _spu_FsetRXXa: an address, rounded up to the allocation unit; index -2
   gives it back in bytes, -1 in units, else writes the register */
static uint32_t fset_rxxa(int32_t index, uint32_t addr) {
    uint32_t units;
    if (mem_mode && addr % (uint32_t)mem_unit)
        addr = (addr + (uint32_t)mem_unit) & ~(uint32_t)mem_mask;
    units = addr >> mem_shift;
    if (index == -2)
        return addr;
    if (index == -1)
        return units & 0xFFFF;
    W((unsigned)index * 2, units);
    return addr;
}

/* ---- s_ini.c, s_q.c ---- */

void SpuStart(void) {
    if (!started) {
        started = 1;
        /* EnterCriticalSection(); DMACallback(4, _spu_FiDMA); the event
           opened and enabled; ExitCriticalSection(): the port's DMA calls
           fi_dma() itself */
        dma_event = 0;
    }
}

int32_t _SpuInit(int32_t mode) {
    /* ResetCallback() */
    spu_init(mode);
    if (!mode)
        for (int v = 23; v >= 0; v--)
            voice_note[v] = 0xC000;
    SpuStart();
    rev_on = rev_mode = rev_delay = rev_feedback = 0;
    rev_depth[0] = rev_depth[1] = 0;
    rev_reserve = 0;
    rev_start = rev_default_start;
    fset_rxx(0xD1, rev_default_start, 0);
    malloc_max = 0;
    malloc_last = 0;
    malloc_rec = NULL;
    trans_mode = 0;
    trans_by_io = 0;
    return 0;
}

void SpuInit(void) {
    _SpuInit(0);
}

void SpuQuit(void) {
    if (started == 1) {
        started = 0;
        transfer_callback = NULL;
        irq_callback = NULL;
        /* DMACallback(4, NULL); CloseEvent; DisableEvent */
    }
}

/* ---- s_sca.c ---- */

void SpuSetCommonAttr(SpuCommonAttr *attr) {
    uint32_t mask = attr->mask;
    int all = mask == 0;
    uint16_t mode, vol;

    if (all || (mask & SPU_COMMON_MVOLL)) {
        mode = 0;
        vol = 0;
        if ((all || (mask & SPU_COMMON_MVOLMODEL)) && (uint16_t)attr->mvolmode.left < 8 && attr->mvolmode.left)
            mode = (uint16_t)(0x8000 + (attr->mvolmode.left - 1) * 0x1000);
        else
            vol = (uint16_t)attr->mvol.left;
        if (mode) {
            int16_t l = attr->mvol.left;
            vol = l >= 0x80 ? 0x7F : l < 0 ? 0 : (uint16_t)l;
        }
        W(0x180, (vol & 0x7FFF) | mode);
    }
    if (all || (mask & SPU_COMMON_MVOLR)) {
        mode = 0;
        vol = 0;
        if ((all || (mask & SPU_COMMON_MVOLMODER)) && (uint16_t)attr->mvolmode.right < 8 && attr->mvolmode.right)
            mode = (uint16_t)(0x8000 + (attr->mvolmode.right - 1) * 0x1000);
        else
            vol = (uint16_t)attr->mvol.right;
        if (mode) {
            int16_t r = attr->mvol.right;
            vol = r >= 0x80 ? 0x7F : r < 0 ? 0 : (uint16_t)r;
        }
        W(0x182, (vol & 0x7FFF) | mode);
    }
    if (all || (mask & SPU_COMMON_CDVOLL))
        W(0x1B0, attr->cd.volume.left);
    if (all || (mask & SPU_COMMON_CDVOLR))
        W(0x1B2, attr->cd.volume.right);
    if (all || (mask & SPU_COMMON_EXTVOLL))
        W(0x1B4, attr->ext.volume.left);
    if (all || (mask & SPU_COMMON_EXTVOLR))
        W(0x1B6, attr->ext.volume.right);
    if (all || (mask & SPU_COMMON_CDREV))
        W(0x1AA, attr->cd.reverb ? R(0x1AA) | 0x4 : R(0x1AA) & 0xFFFB);
    if (all || (mask & SPU_COMMON_CDMIX))
        W(0x1AA, attr->cd.mix ? R(0x1AA) | 0x1 : R(0x1AA) & 0xFFFE);
    if (all || (mask & SPU_COMMON_EXTREV))
        W(0x1AA, attr->ext.reverb ? R(0x1AA) | 0x8 : R(0x1AA) & 0xFFF7);
    if (all || (mask & SPU_COMMON_EXTMIX))
        W(0x1AA, attr->ext.mix ? R(0x1AA) | 0x2 : R(0x1AA) & 0xFFFD);
}

/* ---- s_sav.c, s_snv.c ---- */

int32_t _SpuSetAnyVoice(int32_t on_off, uint32_t bits, int32_t reg_lo, int32_t reg_hi) {
    uint32_t cur = (uint32_t)R((unsigned)reg_lo * 2) | ((uint32_t)(R((unsigned)reg_hi * 2) & 0xFF) << 16);
    if (on_off == 1) {
        W((unsigned)reg_lo * 2, R((unsigned)reg_lo * 2) | (uint16_t)bits);
        W((unsigned)reg_hi * 2, R((unsigned)reg_hi * 2) | ((bits >> 16) & 0xFF));
        cur |= bits & 0xFFFFFF;
    } else if (on_off == 0) {
        W((unsigned)reg_lo * 2, R((unsigned)reg_lo * 2) & ~(uint16_t)bits);
        W((unsigned)reg_hi * 2, R((unsigned)reg_hi * 2) & ~((bits >> 16) & 0xFF));
        cur &= ~(bits & 0xFFFFFF);
    }
    return (int32_t)(cur & 0xFFFFFF);
}

void SpuSetNoiseVoice(int32_t on_off, uint32_t voice_bit) {
    _SpuSetAnyVoice(on_off, voice_bit, 0xCA, 0xCB);
}

/* ---- s_srv.c, s_sk.c ---- */

uint32_t SpuSetReverbVoice(int32_t on_off, uint32_t voice_bit) {
    return (uint32_t)_SpuSetAnyVoice(on_off, voice_bit, 0xCC, 0xCD);
}

/* (without SpuSetEnv's queue of key events, which the game never turns on) */
void SpuSetKey(int32_t on_off, uint32_t voice_bit) {
    if (on_off == 1) {
        W(0x188, voice_bit);
        W(0x18A, (voice_bit >> 16) & 0xFF);
    } else if (on_off == 0) {
        W(0x18C, voice_bit);
        W(0x18E, (voice_bit >> 16) & 0xFF);
    }
}

/* ---- s_si.c, s_sia.c, s_sic.c: the SPU's interrupt ---- */

/* 0 off, 1 on, 3 off and on again (which acknowledges it) */
uint32_t SpuSetIRQ(int32_t on_off) {
    if (on_off == 0 || on_off == 3)
        W(0x1AA, R(0x1AA) & 0xFFBF);
    if (on_off == 1 || on_off == 3)
        W(0x1AA, R(0x1AA) | 0x40);
    return (uint32_t)on_off;
}

uint32_t SpuSetIRQAddr(uint32_t addr) {
    return addr > 0x7FFF8 ? 0 : fset_rxxa(0xD2, addr);
}

static void on_irq(void *ctx) {
    (void)ctx;
    irq_due = 1;
}

void (*SpuSetIRQCallback(void (*func)(void)))(void) {
    void (*old)(void) = irq_callback;
    irq_callback = func;
    psxspu_set_irq_callback(libspu_port_spu(), on_irq, NULL);
    return old;
}

/* The interrupts' callbacks made by the host, as another machine's came
   (libspu_port.h); none is due by itself then. */
void libspu_port_callbacks_by_host(void) {
    by_host = 1;
}

void libspu_port_transfer_callback(void) {
    transferring = 0;
    if (dma_open)
        fi_dma_end();
    if (transfer_callback)
        transfer_callback();
}

void libspu_port_irq_callback(void) {
    if (irq_callback)
        irq_callback();
}

/* The interrupts' callbacks that are due (libspu_port.h). */
int libspu_port_poll(void) {
    static int in_poll;
    int any = 0;
    if (by_host) {
        callback_due = irq_due = 0;
        return 0;
    }
    if (in_poll)
        return 0;
    in_poll = 1;
    while (callback_due || irq_due) {
        any = 1;
        if (callback_due) {
            callback_due = 0;
            libspu_port_transfer_callback();
        }
        if (irq_due) {
            irq_due = 0;
            if (irq_callback)
                irq_callback();
        }
    }
    in_poll = 0;
    return any;
}

/* ---- s_n2p.c ---- */

/* the pitch of `note` (a semitone and its 128ths) for a sample whose centre
   (played at 44100 Hz) is `centre`, by powers of 0x103B/0x1000, a 48th of an
   octave, and straight lines between them */
static uint16_t note2pitch(uint32_t centre_note, uint32_t centre_fine, uint32_t note, uint32_t fine) {
    int32_t d = (int32_t)((note << 7) + fine) - (int32_t)((centre_note << 7) + centre_fine);
    int32_t n = d < 0 ? -d : d;
    int32_t octaves = n / 0x600, rest = n % 0x600;
    uint32_t base, k = 0x103B, lo, hi, v;
    if (d >= 0)
        base = 0x1000u << (octaves & 31); /* (as the instruction shifts) */
    else {
        if (rest) {
            octaves++;
            rest = 0x600 - rest;
        }
        base = 0x1000u >> (octaves & 31);
    }
    base &= 0xFFFF;
    lo = base << 12;
    hi = base * k;
    for (int32_t i = 0; i < rest >> 5; i++) {
        lo = base * k;
        k = (k * 0x103B) >> 12;
        hi = base * k;
    }
    v = (lo + ((hi - lo) >> 5) * (uint32_t)(rest & 0x1F)) >> 12;
    return (uint16_t)(v >= 0x4000 ? 0x3FFF : v);
}

/* ---- s_sva.c, sn_sva.c: a voice's attributes ---- */

static uint16_t voice_volume(int16_t volume, int sweeps, int16_t volmode) {
    if (sweeps && volmode >= 1 && volmode <= 7) {
        int v = volume >= 0x80 ? 0x7F : volume < 0 ? 0 : volume;
        return (uint16_t)((0x7000 + volmode * 0x1000) | v);
    }
    return (uint16_t)volume & 0x7FFF;
}

static unsigned at_most(unsigned v, unsigned max) {
    return v > max ? max : v;
}

static void set_voice(int32_t voice, SpuVoiceAttr *arg) {
    uint32_t mask = arg->mask ? arg->mask : 0xFFFFFFFF; /* (0: all of them) */
    unsigned v, mode;

    if (mask & SPU_VOICE_PITCH)
        W(SPU_VOICE(voice, 0x4), arg->pitch);
    if (mask & SPU_VOICE_SAMPLE_NOTE)
        voice_note[voice] = arg->sample_note;
    if (mask & SPU_VOICE_NOTE)
        W(SPU_VOICE(voice, 0x4), note2pitch(voice_note[voice] >> 8, voice_note[voice] & 0xFF, arg->note >> 8, arg->note & 0xFF));
    if (mask & SPU_VOICE_VOLL)
        W(SPU_VOICE(voice, 0x0), voice_volume(arg->volume.left, (mask & SPU_VOICE_VOLMODEL) != 0, arg->volmode.left));
    if (mask & SPU_VOICE_VOLR)
        W(SPU_VOICE(voice, 0x2), voice_volume(arg->volume.right, (mask & SPU_VOICE_VOLMODER) != 0, arg->volmode.right));
    if (mask & SPU_VOICE_WDSA)
        fset_rxxa(voice * 8 + 3, arg->addr);
    if (mask & SPU_VOICE_LSAX)
        fset_rxxa(voice * 8 + 7, arg->loop_addr);
    if (mask & SPU_VOICE_ADSR_ADSR1)
        W(SPU_VOICE(voice, 0x8), arg->adsr1);
    if (mask & SPU_VOICE_ADSR_ADSR2)
        W(SPU_VOICE(voice, 0xA), arg->adsr2);
    if (mask & SPU_VOICE_ADSR_AR) {
        v = at_most(arg->ar, 0x7F);
        mode = (mask & SPU_VOICE_ADSR_AMODE) && arg->a_mode == 5 ? 0x80 : 0;
        W(SPU_VOICE(voice, 0x8), (R(SPU_VOICE(voice, 0x8)) & 0xFF) | (v | mode) << 8);
    }
    if (mask & SPU_VOICE_ADSR_DR) {
        v = at_most(arg->dr, 0xF);
        W(SPU_VOICE(voice, 0x8), (R(SPU_VOICE(voice, 0x8)) & 0xFF0F) | v << 4);
    }
    if (mask & SPU_VOICE_ADSR_SR) {
        v = at_most(arg->sr, 0x7F);
        mode = 0x100;
        if (mask & SPU_VOICE_ADSR_SMODE)
            mode = arg->s_mode == 1 ? 0 : arg->s_mode == 5 ? 0x200 : arg->s_mode == 7 ? 0x300 : 0x100;
        W(SPU_VOICE(voice, 0xA), (R(SPU_VOICE(voice, 0xA)) & 0x3F) | (v | mode) << 6);
    }
    if (mask & SPU_VOICE_ADSR_RR) {
        v = at_most(arg->rr, 0x1F);
        mode = (mask & SPU_VOICE_ADSR_RMODE) && arg->r_mode == 7 ? 0x20 : 0;
        W(SPU_VOICE(voice, 0xA), (R(SPU_VOICE(voice, 0xA)) & 0xFFC0) | v | mode);
    }
    if (mask & SPU_VOICE_ADSR_SL) {
        v = at_most(arg->sl, 0xF);
        W(SPU_VOICE(voice, 0x8), (R(SPU_VOICE(voice, 0x8)) & 0xFFF0) | v);
    }
}

void SpuNSetVoiceAttr(int32_t voice, SpuVoiceAttr *arg) {
    if (voice_call)
        voice_call();
    set_voice(voice, arg);
}

void SpuSetVoiceAttr(SpuVoiceAttr *arg) {
    for (int32_t v = 0; v < 24; v++)
        if (arg->voice & (1u << v))
            set_voice(v, arg);
}

/* ---- s_stm.c, s_gtm.c, s_stc.c, s_stsa.c, s_it.c, s_itc.c, s_r.c, s_w.c ---- */

int32_t SpuGetTransferMode(void) {
    trans_mode = trans_by_io;
    return trans_mode;
}

void (*SpuSetTransferCallback(void (*func)(void)))(void) {
    void (*old)(void) = transfer_callback;
    transfer_callback = func;
    return old;
}

int32_t SpuSetTransferMode(int32_t mode) {
    trans_mode = mode;
    trans_by_io = mode == 1;
    return trans_by_io;
}

uint32_t SpuSetTransferStartAddr(uint32_t addr) {
    if (addr - 0x1010 > 0x7EFE8)
        return 0;
    tsa = (uint16_t)fset_rxxa(-1, addr);
    return tsa;
}

void _spu_setInTransfer(int32_t mode) {
    in_transfer = mode == 1 ? 0 : 1;
}

int32_t _spu_getInTransfer(void) {
    return in_transfer != 1;
}

static int test_event(void) { /* TestEvent on the transfer's event */
    int r = dma_event;
    dma_event = 0;
    return r;
}

int32_t SpuIsTransferCompleted(int32_t flag) {
    uint32_t v;
    int r;
    if (port_timing_call(PORT_T_SPUTRANSFER, 'R', -1, &v)) {
        if (v == 1 && trans_mode != 1)
            in_transfer = 1, dma_event = 0;
        return (int32_t)v;
    }
    if (trans_mode == 1 || in_transfer == 1)
        return 1;
    r = test_event();
    if (flag == 1) {
        /* the PlayStation waits for the event; the port's DMA is done */
        r = 1;
    } else if (r != 1)
        return r;
    in_transfer = r;
    return 1;
}

uint32_t SpuWrite(uint8_t *addr, uint32_t size) {
    if (size > 0x7EFF0)
        size = 0x7EFF0;
    spu_write((uint16_t *)addr, size);
    if (!transfer_callback)
        in_transfer = 0;
    return size;
}

uint32_t SpuRead(uint8_t *addr, uint32_t size) {
    if (size > 0x7EFF0)
        size = 0x7EFF0;
    spu_t(2, (uint32_t)tsa << mem_shift, NULL, 0);
    spu_t(0, 0, NULL, 0);
    spu_t(3, 0, (uint16_t *)addr, size);
    if (!transfer_callback)
        in_transfer = 0;
    return size;
}

/* ---- s_m_*.c: SPU RAM allocation ---- */

int32_t SpuInitMalloc(int32_t num, char *top) {
    if (num <= 0)
        return 0;
    malloc_rec = (SpuMallocRec *)top;
    malloc_rec[0].addr = MALLOC_TAIL | 0x1010;
    malloc_rec[0].size = (0x10000u << mem_shift) - 0x1010;
    malloc_last = 0;
    malloc_max = num;
    return num;
}

static void gc_spu(void) { /* _spu_gcSPU */
    SpuMallocRec *t = malloc_rec;
    int32_t i, j;

    /* free blocks next to each other merged */
    for (i = 0; i <= malloc_last;) {
        if (t[i].addr & MALLOC_FREE) {
            j = i + 1;
            while (t[j].addr == MALLOC_EMPTY)
                j++;
            if ((t[j].addr & MALLOC_FREE) &&
                (t[j].addr & MALLOC_ADDR) == (t[i].addr & MALLOC_ADDR) + t[i].size) {
                t[j].addr = MALLOC_EMPTY;
                t[i].size += t[j].size;
                continue; /* the same record again */
            }
        }
        i++;
    }
    /* empty records */
    for (i = 0; i <= malloc_last; i++)
        if (t[i].size == 0)
            t[i].addr = MALLOC_EMPTY;
    /* sorted by address, up to the rest of RAM */
    for (i = 0; i <= malloc_last; i++) {
        if (t[i].addr & MALLOC_TAIL)
            break;
        for (j = i + 1; j <= malloc_last; j++) {
            uint32_t a = t[j].addr;
            if (a & MALLOC_TAIL)
                break;
            if ((a & MALLOC_ADDR) < (t[i].addr & MALLOC_ADDR)) {
                uint32_t ia = t[i].addr, is = t[i].size;
                t[i].addr = a;
                t[i].size = t[j].size;
                t[j].addr = ia;
                t[j].size = is;
            }
        }
    }
    /* the first empty record takes the rest of RAM's */
    for (i = 0; i <= malloc_last; i++) {
        if (t[i].addr & MALLOC_TAIL)
            break;
        if (t[i].addr == MALLOC_EMPTY) {
            t[i].addr = t[malloc_last].addr;
            t[i].size = t[malloc_last].size;
            malloc_last = i;
            break;
        }
    }
    /* free blocks before the rest of RAM joined to it */
    for (i = malloc_last - 1; i >= 0; i--) {
        int32_t last;
        if (!(t[i].addr & MALLOC_FREE))
            break;
        t[i].addr = (t[i].addr & MALLOC_ADDR) | MALLOC_TAIL;
        last = malloc_last;
        malloc_last = i;
        t[i].size += t[last].size;
    }
}

uint32_t SpuMalloc(int32_t size) {
    SpuMallocRec *t = malloc_rec;
    int32_t i, found = -1;
    uint32_t reserved = rev_reserve ? (0x10000u - rev_start) << mem_shift : 0;
    uint32_t sz = (uint32_t)size;

    if (sz & ~(uint32_t)mem_mask)
        sz += (uint32_t)mem_mask;
    sz = (uint32_t)((int32_t)sz >> mem_shift) << mem_shift;

    if (t[0].addr & MALLOC_TAIL)
        found = 0;
    else {
        gc_spu();
        for (i = 0; i < malloc_max; i++) {
            if ((t[i].addr & MALLOC_TAIL) || ((t[i].addr & MALLOC_FREE) && t[i].size >= sz)) {
                found = i;
                break;
            }
        }
    }
    if (found == -1)
        return (uint32_t)-1;
    if (t[found].addr & MALLOC_TAIL) {
        if (found >= malloc_max || t[found].size - reserved < sz)
            return (uint32_t)-1;
        t[found + 1].addr = ((t[found].addr & MALLOC_ADDR) + sz) | MALLOC_TAIL;
        t[found + 1].size = t[found].size - sz;
        malloc_last = found + 1;
        t[found].size = sz;
        t[found].addr &= MALLOC_ADDR;
        gc_spu();
        return t[found].addr;
    }
    if (sz < t[found].size && malloc_last < malloc_max) {
        SpuMallocRec saved = t[malloc_last];
        t[malloc_last].addr = (t[found].addr + sz) | MALLOC_FREE;
        t[malloc_last].size = t[found].size - sz;
        malloc_last++;
        t[malloc_last] = saved;
    }
    t[found].size = sz;
    t[found].addr &= MALLOC_ADDR;
    gc_spu();
    return t[found].addr;
}

static uint32_t reserved_size(void) {
    return rev_reserve ? (0x10000u - rev_start) << mem_shift : 0;
}

/* `size` bytes at `addr` out of record `i` */
static uint32_t malloc_from(int32_t i, uint32_t addr, int32_t size) {
    SpuMallocRec *t = malloc_rec, e = t[i], tail;
    uint32_t base = e.addr & MALLOC_ADDR;
    int32_t off = (int32_t)(addr - base);
    int32_t avail = (int32_t)e.size - off;
    int is_tail = (e.addr & MALLOC_TAIL) != 0;

    if (is_tail)
        avail -= (int32_t)reserved_size();
    if (avail < size)
        return (uint32_t)-1;
    if (is_tail) {
        if (off > 0) {
            if (malloc_max - 2 < malloc_last)
                return (uint32_t)-1;
            t[malloc_last].addr = (t[malloc_last].addr & MALLOC_ADDR) | MALLOC_FREE;
            t[malloc_last].size = (uint32_t)off;
            malloc_last++;
            t[malloc_last].addr = addr;
            t[malloc_last].size = (uint32_t)size;
        } else {
            if (malloc_max - 1 < malloc_last)
                return (uint32_t)-1;
            t[malloc_last].addr &= MALLOC_ADDR;
            t[malloc_last].size = (uint32_t)size;
        }
        malloc_last++;
        t[malloc_last].addr = (base + (uint32_t)off + (uint32_t)size) | MALLOC_TAIL;
        t[malloc_last].size = e.size - (uint32_t)off - (uint32_t)size;
    } else if (off > 0) {
        if (malloc_max - (avail == size ? 2 : 1) < malloc_last)
            return (uint32_t)-1;
        t[i].size = (uint32_t)off;
        tail = t[malloc_last];
        t[malloc_last].addr = addr;
        t[malloc_last].size = (uint32_t)size;
        malloc_last++;
        t[malloc_last].addr = (base + (uint32_t)off + (uint32_t)size) | MALLOC_FREE;
        t[malloc_last].size = (uint32_t)(avail - size);
        malloc_last++;
        t[malloc_last] = tail;
    } else {
        if (size < avail && malloc_max - 1 < malloc_last)
            return (uint32_t)-1;
        t[i].addr &= MALLOC_ADDR;
        t[i].size = (uint32_t)size;
        if (size < avail) {
            tail = t[malloc_last];
            t[malloc_last].addr = (base + (uint32_t)size) | MALLOC_FREE;
            t[malloc_last].size = (uint32_t)(avail - size);
            malloc_last++;
            t[malloc_last] = tail;
        }
    }
    gc_spu();
    return addr;
}

static uint32_t round_up(uint32_t v) {
    if (v & ~(uint32_t)mem_mask)
        v += (uint32_t)mem_mask;
    return (uint32_t)((int32_t)v >> mem_shift) << mem_shift;
}

/* `size` bytes at `addr`, or at the first free place after it */
uint32_t SpuMallocWithStartAddr(uint32_t addr, int32_t size) {
    SpuMallocRec *t = malloc_rec;
    uint32_t reserved = reserved_size();
    int32_t sz = (int32_t)round_up((uint32_t)size);
    int32_t at = (int32_t)round_up(addr);

    if (at < 0x1010 || (int32_t)((0x10000u << mem_shift) - reserved) < at + sz)
        return (uint32_t)-1;
    if (t[0].addr & MALLOC_TAIL) { /* nothing allocated yet */
        int32_t off = at - 0x1010;
        uint32_t rest = t[0].size - (uint32_t)off - (uint32_t)sz;
        int32_t n = 0;
        if (malloc_max - (off > 0 ? 2 : 1) < malloc_last)
            return (uint32_t)-1;
        if (off > 0) {
            t[n].addr = MALLOC_FREE | 0x1010;
            t[n++].size = (uint32_t)off;
        }
        t[n].addr = (uint32_t)at;
        t[n++].size = (uint32_t)sz;
        t[n].addr = (uint32_t)(at + sz) | MALLOC_TAIL;
        t[n].size = rest;
        malloc_last = n;
    } else {
        int32_t i;
        gc_spu();
        for (i = 0;; i++) {
            uint32_t a = t[i].addr & MALLOC_ADDR;
            if (t[i].addr & MALLOC_FREE) {
                if ((uint32_t)at < a) {
                    if ((int32_t)t[i].size >= sz) {
                        at = (int32_t)a;
                        break;
                    }
                } else if (((uint32_t)at < a + t[i].size || (t[i + 1].addr & MALLOC_TAIL)) &&
                           (int32_t)(t[i].size - ((uint32_t)at - a)) >= sz)
                    break;
            } else if (t[i].addr & MALLOC_TAIL) {
                if ((int32_t)(t[i].size - reserved) < sz)
                    return (uint32_t)-1;
                at = (int32_t)a;
                break;
            }
        }
        at = (int32_t)malloc_from(i, (uint32_t)at, sz);
    }
    gc_spu();
    return (uint32_t)at;
}

void SpuFree(uint32_t addr) {
    for (int32_t i = 0; i < malloc_max; i++) {
        uint32_t a = malloc_rec[i].addr;
        if (a & MALLOC_TAIL)
            break;
        if (a == addr) {
            malloc_rec[i].addr = addr | MALLOC_FREE;
            break;
        }
    }
    gc_spu();
}

/* ---- s_m_util.c, s_rrwa.c, s_crwa.c, s_sr.c, s_srmd.c, s_srmp.c, s_sra.c:
   the reverb ---- */

/* The modes' work areas and register values are the library's data, which
   isn't the port's to have: they are read from the player's own executable.
   There, ten start addresses in 8-byte units, the ten sizes that go with
   them (each pair makes 0x10000, but for one that is 0x10 short), then for each mode a word of flags and 32
   halfwords. */
int libspu_port_load_tables(const void *exe, size_t size) {
    const unsigned char *p = exe;
    const size_t want = 80 + 10 * 68;

    for (size_t off = 0; off + want <= size; off += 4) {
        const unsigned char *q = p + off;
        uint32_t w[20];
        int i, j;

        if (q[0] != 0xFE || q[1] != 0xFF)
            continue;
        for (i = 0; i < 20; i++)
            w[i] = q[4 * i] | (uint32_t)q[4 * i + 1] << 8 | (uint32_t)q[4 * i + 2] << 16 | (uint32_t)q[4 * i + 3] << 24;
        for (i = 0; i < 10 && w[i] < 0x10000 && w[i] + w[i + 10] <= 0x10000 && w[i] + w[i + 10] >= 0xFFF0; i++)
            ;
        if (i < 10)
            continue;
        for (i = 0; i < 10; i++) {
            rev_starts[i] = w[i];
            for (j = 0; j < 32; j++)
                rev_presets[i][j] = (uint16_t)(q[80 + 68 * i + 4 + 2 * j] | q[80 + 68 * i + 5 + 2 * j] << 8);
        }
        rev_loaded = 1;
        return 0;
    }
    return -1;
}

/* whether an address (in units) is in a block SpuMalloc() gave out, or, as
   the library has it, before one */
static int in_allocated(uint32_t units) { /* _SpuIsInAllocateArea_ */
    uint32_t addr = units << mem_shift;
    const SpuMallocRec *t = malloc_rec;

    if (!t)
        return 0;
    for (;; t++) {
        if (t->addr & MALLOC_FREE)
            continue;
        if (t->addr & MALLOC_TAIL)
            return 0;
        if ((t->addr & MALLOC_ADDR) >= addr || addr < (t->addr & MALLOC_ADDR) + t->size)
            return 1;
    }
}

int32_t SpuReserveReverbWorkArea(int32_t on_off) {
    rev_reserve = on_off && !in_allocated(rev_start);
    return (int32_t)rev_reserve;
}

int32_t SpuClearReverbWorkArea(int32_t mode) {
    static uint16_t zeros[0x200];
    int32_t by_io = trans_by_io;
    void (*callback)(void) = transfer_callback;
    uint32_t addr, size;

    if ((uint32_t)mode > 9 || in_allocated(rev_starts[mode]))
        return -1;
    if (mode == 0) {
        size = 0x10u << mem_shift;
        addr = 0xFFF0u << mem_shift;
    } else {
        size = (0x10000 - rev_starts[mode]) << mem_shift;
        addr = rev_starts[mode] << mem_shift;
    }
    if (by_io == 1)
        trans_by_io = 0;
    transfer_callback = NULL;
    for (;;) {
        uint32_t n = size > 0x400 ? 0x400 : size;

        spu_t(2, addr, NULL, 0);
        spu_t(1, 0, NULL, 0);
        spu_t(3, 0, zeros, n);
        dma_event = 0; /* WaitEvent() */
        if (size <= 0x400)
            break;
        size -= 0x400;
        addr += 0x400;
    }
    trans_by_io = by_io;
    transfer_callback = callback;
    return 0;
}

int32_t SpuSetReverb(int32_t on_off) {
    if (on_off == 0 || (on_off == 1 && rev_reserve != 1 && in_allocated(rev_start))) {
        rev_on = 0;
        W(0x1AA, R(0x1AA) & 0xFF7F);
    } else if (on_off == 1) {
        rev_on = 1;
        W(0x1AA, R(0x1AA) | 0x80);
    }
    return rev_on;
}

void SpuSetReverbModeDepth(int16_t left, int16_t right) {
    W(0x184, left);
    W(0x186, right);
    rev_depth[0] = (uint16_t)left;
    rev_depth[1] = (uint16_t)right;
}

int32_t SpuSetReverbModeParam(SpuReverbAttr *attr) {
    uint32_t mask = attr->mask, flags = 0;
    int all = mask == 0, set_mode = 0, set_delay = 0, set_feedback = 0, clear = 0, was_on = 0, i;
    uint16_t v[32];

    if (all || (mask & SPU_REV_MODE)) {
        uint32_t mode = (uint32_t)attr->mode;

        if (mode & 0x100) {
            mode &= ~0x100u;
            clear = 1;
        }
        if (mode > 9 || in_allocated(rev_starts[mode]))
            return -1;
        if (mode && !rev_loaded) {
            static int said;
            if (!said++)
                fprintf(stderr, "libspu: reverb mode %u without the disc's tables\n", (unsigned)mode);
        }
        set_mode = 1;
        rev_mode = (int32_t)mode;
        rev_start = rev_starts[mode];
        rev_delay = mode == 7 || mode == 8 ? 0x7F : 0;
        rev_feedback = mode == 7 ? 0x7F : 0;
    }
    memcpy(v, rev_presets[rev_mode], sizeof v);
    /* echo and delay have a time and a feedback of their own */
    if ((all || (mask & SPU_REV_DELAYTIME)) && (rev_mode == 7 || rev_mode == 8)) {
        int32_t same, across;

        set_delay = 1;
        if (!set_mode)
            flags = 0x0C011C00;
        rev_delay = attr->delay;
        across = (int32_t)((uint32_t)rev_delay << 13) / 127;
        same = (int32_t)((uint32_t)rev_delay << 12) / 127;
        v[10] = (uint16_t)(across - v[0]);
        v[11] = (uint16_t)(same - v[1]);
        v[12] = (uint16_t)(v[13] + same);
        v[16] = (uint16_t)(v[17] + same);
        v[27] = (uint16_t)(v[29] + same);
        v[26] = (uint16_t)(v[28] + same);
    }
    if ((all || (mask & SPU_REV_FEEDBACK)) && (rev_mode == 7 || rev_mode == 8)) {
        set_feedback = 1;
        if (!set_mode)
            flags |= 0x80;
        rev_feedback = attr->feedback;
        v[7] = (uint16_t)((int32_t)((uint32_t)rev_feedback * 129 << 8) / 127);
    }
    if (set_mode) {
        was_on = R(0x1AA) >> 7 & 1;
        if (was_on)
            W(0x1AA, R(0x1AA) & 0xFF7F);
        SpuSetReverbModeDepth(0, 0);
    } else {
        if (mask & SPU_REV_DEPTHL) {
            W(0x184, attr->depth.left);
            rev_depth[0] = (uint16_t)attr->depth.left;
        }
        if (mask & SPU_REV_DEPTHR) {
            W(0x186, attr->depth.right);
            rev_depth[1] = (uint16_t)attr->depth.right;
        }
    }
    if (set_mode || set_delay || set_feedback) {
        for (i = 0; i < 32; i++) /* _spu_setReverbAttr: no flags, all of them */
            if (!flags || (flags >> i & 1))
                W(0x1C0 + 2 * i, v[i]);
    }
    if (clear)
        SpuClearReverbWorkArea(rev_mode);
    if (set_mode) {
        fset_rxx(0xD1, rev_start, 0);
        if (was_on)
            W(0x1AA, R(0x1AA) | 0x80);
    }
    return 0;
}

/* ---- s_svv.c, s_skowa.c, _spu_Fw ---- */

void SpuSetVoiceVolume(int32_t voice, int16_t left, int16_t right) {
    W(SPU_VOICE(voice, 0), left & 0x7FFF);
    W(SPU_VOICE(voice, 2), right & 0x7FFF);
}

void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr) {
    SpuSetVoiceAttr(attr);
    SpuSetKey(1, attr->voice);
}

uint32_t _spu_Fw(uint8_t *addr, uint32_t size) {
    return spu_write((uint16_t *)addr, size);
}
