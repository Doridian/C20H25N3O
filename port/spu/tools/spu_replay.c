/*
 * spu_replay: port/spu's replay test.  Feeds what an emulator's SPU was fed
 * (psx_run's $PSX_RUN_SPULOG recording, tools/src/psx_run.c) into the
 * software SPU, three times over:
 *
 *   - "as the emulator": with the emulator's own ways, where they differ from
 *     the console's, in place of the console's (emu_*, below, each with what
 *     the console does).  Every output sample has to be the recording's: so
 *     the decoder, the interpolation, the envelopes, the volumes, the CD's
 *     mix and the times all of it happens at are the same but for those;
 *   - "the reverb": the unit's arithmetic against the emulator's, both behind
 *     the console's filters, on the same input: REVERB_DB apart at least;
 *   - as the console: how far the output is from the recording's then, for
 *     reading only, and sound RAM at the recording's checkpoints: the sample
 *     area (0x1000 up to the reverb work area) must be equal; the capture
 *     buffers (0x0000-0x0FFF) and the reverb work area are counted apart, as
 *     the emulator writes them on its own schedule.
 *
 *   spu_replay [-v] [--window N] [--wav PREFIX] [--from F] [--to F] [--emulator] LOG
 *
 * --window: frames per line of the report (default 60, 0 for none);
 * --wav: writes PREFIX.emu.wav, PREFIX.ours.wav (the compared range);
 * --from/--to: the frames whose output is compared (default all);
 * --emulator: the window lines and the WAVs with the emulator's ways.
 *
 * Exit status: 1 if a sample, the reverb or sound RAM's sample area differs.
 */
#include <inttypes.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "spu.h"

/* ---- the emulator's ways (PCSX-ReARMed's plugins/dfsound, r26l), put in
   place of spu.c's.  1 to 3 are all that is heard: the voices sound some
   samples, each its own number of them, apart.

   1. dfsound renders in batches: when it is told the time, and before a
      register's write if 16 samples are due by then (2 for a key on or off).
      So a write counts from up to 15 samples before it on.  The console's
      counts from the next sample on.
   2. A voice keyed on starts with its next batch, two source samples before its first
      one (the decoder is asked for a block of 28 only when the place is past
      the last); the console's four samples later, at the first
      (Mednafen's measurements).
   3. A key off that comes 1 to 16 samples after the key on takes it back, as
      the voice hasn't started; the console ignores one that comes within
      some three samples (Mednafen's: Dragon Ball GT's music).  N2O does so:
      a sound that takes two voices, the first keyed off again.
   4. A sample's end silences the voice when its last sample is played.  The
      console's decoder, which is 11 samples ahead, does it as it gets there.
   5. An envelope that stays at its top, 0x7FFF, isn't multiplied by; the
      console's product is one less for a positive sample.
   6. The reverb takes every second sample and gives each result twice, without
      the console's two filters (psx-spx, "Reverb Buffer Resampling"); it
      reflects each side into itself twice, where the console's second
      reflection goes to the other side (psx-spx, "Reverb Formula": R-to-L,
      L-to-R; Mednafen's too); a voice's reverb switch counts from its key
      on. */
static int emulator; /* they are on */
#define SPU_DECODE_AHEAD (emulator ? 5u : 11u)
#define SPU_ENVELOPE(v, s) (emulator && emu_at_top(v) ? (s) : ((s) * (int16_t)(v)->env_level) >> 15)
#define SPU_CD_VOLUME(s, volume) (emulator ? (s) : ((s) * (volume)) >> 15) /* (emu_cd_input() has it in) */
#define SPU_REVERB(spu, in, out) (emulator ? emu_reverb(spu, in, out) : reverb(spu, in, out))
#define emu_at_top(v) ((v)->env_level == 0x7FFF && (v)->env_phase == ENV_SUSTAIN)
static void emu_reverb(PsxSpu *s, const int16_t in[2], int32_t out[2]);
#include "../spu.c"

#define RV(s, r) ((int32_t)(int16_t)(s)->regs[r] >> 1)

/* dfsound's arithmetic for one 22050 Hz step (its MixREVERB()) */
static void emu_reverb_step(PsxSpu *s, const int32_t in[2], int32_t out[2], int crossed) {
    const int32_t vIIR = (int16_t)s->regs[R_vIIR];
    int32_t same[2], diff[2], acc[2];

    for (int c = 0; c < 2; c++) {
        int32_t i = in[c] * RV(s, R_vLIN + c);
        same[c] = (int32_t)((uint32_t)rvb_read(s, R_mLSAME + c, -1) << 14);
        diff[c] = (int32_t)((uint32_t)rvb_read(s, R_mLDIFF + c, -1) << 14);
        same[c] += ((i + rvb_read(s, R_dLSAME + c, 0) * RV(s, R_vWALL) - same[c]) >> 15) * vIIR;
        diff[c] += ((i + rvb_read(s, R_dLDIFF + (c ^ crossed), 0) * RV(s, R_vWALL) - diff[c]) >> 15) * vIIR;
    }
    for (int c = 0; c < 2; c++)
        rvb_write(s, R_mLSAME + c, (int16_t)clamp16(same[c] >> 14));
    for (int c = 0; c < 2; c++)
        rvb_write(s, R_mLDIFF + c, (int16_t)clamp16(diff[c] >> 14));
    for (int c = 0; c < 2; c++)
        acc[c] = RV(s, R_vCOMB1) * rvb_read(s, R_mLCOMB1 + c, 0) + RV(s, R_vCOMB2) * rvb_read(s, R_mLCOMB2 + c, 0) +
                 RV(s, R_vCOMB3) * rvb_read(s, R_mLCOMB3 + c, 0) + RV(s, R_vCOMB4) * rvb_read(s, R_mLCOMB4 + c, 0);
    for (int apf = 0; apf < 2; apf++) {
        const int32_t v = RV(s, R_vAPF1 + apf);
        const uint32_t d = (uint32_t)s->regs[R_dAPF1 + apf] << 2;
        const unsigned m = R_mLAPF1 + 2 * apf;
        for (int c = 0; c < 2; c++)
            acc[c] = clamp16((acc[c] - v * rvb_read_at(s, ((uint32_t)s->regs[m + c] << 2) - d)) >> 14);
        for (int c = 0; c < 2; c++)
            rvb_write(s, m + c, (int16_t)acc[c]);
        for (int c = 0; c < 2; c++)
            acc[c] = acc[c] * v + (int32_t)((uint32_t)rvb_read_at(s, ((uint32_t)s->regs[m + c] << 2) - d) << 14);
    }
    for (int c = 0; c < 2; c++)
        out[c] = acc[c] >> 14;
    s->rvb_cur = (s->rvb_cur + 1) & RAM_MASK;
    if (s->rvb_cur == 0)
        s->rvb_cur = s->rvb_base;
}

static int32_t rvb_volume(PsxSpu *s, int c, int32_t v) {
    return (v * (int16_t)s->regs[0x184 / 2 + c]) >> 15;
}

static PsxSpu *shadow[2];   /* the reverb's test: the console's unit, the emulator's */
static double rvb_sig, rvb_dif;

/* the emulator's step between the console's filters (reverb()'s) */
static void emu_reverb_filtered(PsxSpu *s, const int16_t in[2], int32_t out[2]) {
    unsigned pos = s->rvb_pos;

    for (int c = 0; c < 2; c++)
        s->rvb_down[c][pos] = s->rvb_down[c][pos | 0x40] = in[c];
    if (pos & 1) {
        int32_t down[2], up[2] = {0, 0};
        for (int c = 0; c < 2; c++) {
            const int16_t *t = &s->rvb_down[c][(pos - 38) & 0x3F];
            int32_t acc = 0x4000 * t[19];
            for (int i = 0; i < 20; i++)
                acc += rvb_fir[i] * t[i * 2];
            down[c] = clamp16(acc >> 15);
        }
        if (s->ctrl & 0x80)
            emu_reverb_step(s, down, up, 1);
        for (int c = 0; c < 2; c++) {
            s->rvb_up[c][(pos >> 1) | 0x20] = s->rvb_up[c][pos >> 1] = (int16_t)clamp16(up[c]);
            int32_t acc = 0;
            for (int i = 0; i < 20; i++)
                acc += rvb_fir[i] * s->rvb_up[c][(((pos >> 1) - 19) & 0x1F) + i];
            out[c] = rvb_volume(s, c, clamp16(acc >> 14));
        }
    } else
        for (int c = 0; c < 2; c++)
            out[c] = rvb_volume(s, c, s->rvb_up[c][(((pos >> 1) - 19) & 0x1F) + 9]);
    s->rvb_pos = (pos + 1) & 0x3F;
}

static void emu_reverb(PsxSpu *s, const int16_t in[2], int32_t out[2]) {
    static int32_t last[2];
    int32_t a[2], b[2];

    if (!(s->rvb_pos ^= 1)) { /* the second of two samples: the first's again */
        out[0] = last[0], out[1] = last[1];
    } else {
        int32_t i[2] = {in[0], in[1]}, o[2] = {0, 0};
        if (s->rvb_base && (s->ctrl & 0x80))
            emu_reverb_step(s, i, o, 0);
        out[0] = last[0] = rvb_volume(s, 0, o[0]);
        out[1] = last[1] = rvb_volume(s, 1, o[1]);
    }
    for (int k = 0; k < 2; k++) {
        memcpy(shadow[k]->regs, s->regs, sizeof s->regs);
        shadow[k]->ctrl = s->ctrl;
        if (shadow[k]->rvb_base != s->rvb_base)
            shadow[k]->rvb_base = shadow[k]->rvb_cur = s->rvb_base;
    }
    reverb(shadow[0], in, a);
    emu_reverb_filtered(shadow[1], in, b);
    for (int c = 0; c < 2; c++)
        rvb_sig += (double)b[c] * b[c], rvb_dif += (double)(a[c] - b[c]) * (a[c] - b[c]);
}
#define REVERB_DB 50

#define CYCLES_PER_SAMPLE 768

static void die(const char *msg) {
    fprintf(stderr, "spu_replay: %s\n", msg);
    exit(2);
}

static PsxSpu *spu; /* the one the recording goes through */

/* ---- the emulator's CD input: two FIFOs, XA's first, its own way of
   resampling (the SPU's Gaussian: one input sample late and no filter), and
   the last sample held where a batch finds nothing (xa.c) */
typedef struct EmuFifo {
    uint32_t *at;
    size_t r, w, cap;
} EmuFifo;
static EmuFifo emu_xa, emu_cdda;
static int emu_xa_repeat, emu_clear;
static EmuFifo *emu_from; /* this batch's */
static uint32_t emu_held;
static uint8_t emu_cdv[4] = {0x80, 0, 0, 0x80};

static void emu_push(EmuFifo *q, int16_t l, int16_t r) {
    if (q->w == q->cap) {
        q->cap = q->cap ? q->cap * 2 : 1 << 16;
        q->at = realloc(q->at, q->cap * 4);
        if (!q->at)
            die("out of memory");
    }
    q->at[q->w++] = (uint16_t)l | (uint32_t)(uint16_t)r << 16;
}

static void emu_xa_push(const int16_t *pcm, unsigned n, int stereo, unsigned freq) {
    static int16_t window[2][4];
    static unsigned w;
    const unsigned out = freq ? 44100 * n / freq : 0, step = out ? (n << 16) / out : 0;
    unsigned pos = 0x10000, used = 0;

    emu_xa_repeat = 3;
    emu_clear = 512;
    for (unsigned i = 0; i < out; i++, pos += step) {
        int32_t v[2] = {0, 0};
        for (; pos >= 0x10000; pos -= 0x10000, used++) {
            window[0][w] = pcm[stereo ? 2 * used : used];
            window[1][w] = pcm[stereo ? 2 * used + 1 : used];
            w = (w + 1) & 3;
        }
        for (int c = 0; c < 2; c++) {
            const unsigned p = pos >> 8;
            const int16_t g[4] = {gauss[255 - p], gauss[511 - p], gauss[256 + p], gauss[p]};
            for (unsigned k = 0; k < 4; k++)
                v[c] += (g[k] * window[c][(w + k) & 3]) >> 15;
        }
        emu_push(&emu_xa, (int16_t)v[0], (int16_t)v[1]);
    }
}

static void emu_cd_batch(int64_t n) {
    emu_from = NULL;
    if (emu_xa.r != emu_xa.w || emu_xa_repeat > 0) {
        if (emu_xa.r == emu_xa.w)
            emu_xa_repeat--;
        emu_from = &emu_xa;
    } else if (emu_cdda.r != emu_cdda.w || n < 8)
        emu_from = &emu_cdda;
    else if (emu_clear > 0)
        emu_clear -= (int)n, emu_held = 0;
}

static void emu_cd_input(void *ctx, int16_t out[2]) {
    int32_t l, r, vl, vr;

    (void)ctx;
    out[0] = out[1] = 0;
    if (!emu_from)
        return;
    if (emu_from->r != emu_from->w)
        emu_held = emu_from->at[emu_from->r++];
    if (!(emu_cdv[0] | emu_cdv[1] | emu_cdv[2] | emu_cdv[3]))
        emu_held = 0;
    /* (the drive's volumes and the SPU's in one product) */
    l = (int16_t)emu_held, r = (int16_t)(emu_held >> 16);
    vl = (int16_t)spu->regs[0x1B0 / 2], vr = (int16_t)spu->regs[0x1B2 / 2];
    out[0] = (int16_t)clamp16((l * (vl * emu_cdv[0] >> 7) + r * (vl * emu_cdv[2] >> 7)) >> 15);
    out[1] = (int16_t)clamp16((r * (vr * emu_cdv[3] >> 7) + l * (vr * emu_cdv[1] >> 7)) >> 15);
}

/* ---- the CD audio input: a FIFO, the CD-ROM's volumes applied on the way out */
#define CD_FIFO (1 << 20)
static int16_t cd_fifo[CD_FIFO][2];
static size_t cd_r, cd_w;
static unsigned cd_ll = 0x80, cd_lr = 0, cd_rl = 0, cd_rr = 0x80;
static uint64_t cd_underruns;

static void cd_push(int16_t l, int16_t r) {
    if (cd_w - cd_r >= CD_FIFO)
        cd_r++;
    cd_fifo[cd_w % CD_FIFO][0] = l;
    cd_fifo[cd_w % CD_FIFO][1] = r;
    cd_w++;
}

static int cd_active;
static void cd_input(void *ctx, int16_t out[2]) {
    (void)ctx;
    if (cd_r == cd_w) {
        out[0] = out[1] = 0;
        if (cd_active)
            cd_underruns++;
        return;
    }
    int32_t l = cd_fifo[cd_r % CD_FIFO][0], r = cd_fifo[cd_r % CD_FIFO][1];
    cd_r++;
    out[0] = (int16_t)clamp16((l * (int32_t)cd_ll + r * (int32_t)cd_rl) >> 7);
    out[1] = (int16_t)clamp16((r * (int32_t)cd_rr + l * (int32_t)cd_lr) >> 7);
}

/* XA: resampled to 44100 Hz linearly (the CD-ROM's own XA resampler is not
   the SPU's business: FutureTankSR's port/spu/README.md) */
static double xa_phase;
static int16_t xa_last[2];
static void xa_push(const int16_t *pcm, unsigned n, int stereo, unsigned freq) {
    double step = (double)freq / PSXSPU_RATE;
    if (!freq)
        return;
    for (unsigned i = 0; i < n; i++) {
        int16_t cur[2] = {pcm[stereo ? 2 * i : i], pcm[stereo ? 2 * i + 1 : i]};
        while (xa_phase < 1.0) {
            cd_push((int16_t)(xa_last[0] + (cur[0] - xa_last[0]) * xa_phase),
                    (int16_t)(xa_last[1] + (cur[1] - xa_last[1]) * xa_phase));
            xa_phase += step;
        }
        xa_phase -= 1.0;
        xa_last[0] = cur[0], xa_last[1] = cur[1];
    }
}

/* ---- the emulator's output, waiting for ours */
static int16_t *emu;
static size_t emu_n, emu_cap;
static uint32_t *emu_frame; /* the frame each emulator sample belongs to */

/* ---- our output and the comparison */
static uint64_t ours_n; /* samples rendered */
static int16_t *ours;
static size_t ours_cap;

static void tick(void) {
    if (ours_n >= ours_cap) {
        ours_cap = ours_cap ? ours_cap * 2 : 1 << 20;
        ours = realloc(ours, ours_cap * 4);
        if (!ours)
            die("out of memory");
    }
    psxspu_tick(spu, ours + 2 * ours_n);
    ours_n++;
}

static void render_to(uint64_t k) {
    while (ours_n < k)
        tick();
}

/* ---- the emulator's ways with time */
static uint64_t emu_now, emu_on; /* the write's time, the last key on's (cycles from the first sample on) */
static uint16_t emu_regs[0x200];
static uint32_t emu_starting;
static uint32_t emu_rvb; /* the voices' reverb switches as written */

/* dfsound's do_samples(): what is due at emu_now, if it is `least` samples */
static void emu_render(int64_t least) {
    int64_t due = (int64_t)emu_now - (int64_t)ours_n * CYCLES_PER_SAMPLE;
    uint32_t bit;

    if (due < least * CYCLES_PER_SAMPLE || due < 2 * CYCLES_PER_SAMPLE)
        return;
    const int64_t batch = (due / CYCLES_PER_SAMPLE + 1) & ~1;
    emu_cd_batch(batch);
    for (int64_t n = batch; n > 0; n--) {
        for (int i = 0; i < PSXSPU_NVOICES; i++) {
            Voice *v = &spu->voice[i];
            /* (the block's last sample is played, and no other follows) */
            if ((v->flags & 3) == 1 && !(v->cur_addr & 7) && v->env_level &&
                v->avail - ((v->phase + (v->pitch > 0x3FFF ? 0x3FFF : v->pitch)) >> 12) < 5)
                v->env_level = 0, v->env_phase = ENV_RELEASE;
        }
        bit = spu->key_on;
        for (int i = 0; i < PSXSPU_NVOICES; i++)
            if (bit >> i & 1) { /* its first tick, at once and two samples early */
                Voice *v = &spu->voice[i];
                v->env_phase = ENV_ATTACK, v->env_level = 0, v->env_divider = 0, v->flags = 0;
                memset(v->ring, 0, sizeof v->ring);
                v->ring_w = 0, v->ring_r = RING - 5, v->avail = 5;
                v->play_delay = 0, v->m1 = v->m2 = 0, v->phase = 0;
                v->cur_addr = v->start_addr & ~7u;
                v->ignore_loop = 0;
                spu->reverb_mode = (spu->reverb_mode & ~(1u << i)) | (spu->ctrl & 0x80 ? emu_rvb & 1u << i : 0);
            }
        emu_starting |= spu->key_on;
        spu->key_on = 0;
        /* (a batch too short to reach a new voice's first block leaves its
           envelope where it is) */
        uint32_t held = 0;
        Voice before[PSXSPU_NVOICES];
        for (int i = 0; emu_starting && i < PSXSPU_NVOICES; i++) {
            const Voice *v = &spu->voice[i];
            if (!(emu_starting >> i & 1))
                continue;
            if (n == batch && v->phase + n * v->pitch >= 0x1000)
                emu_starting &= ~(1u << i);
            else
                held |= 1u << i, before[i] = *v;
        }
        tick();
        for (int i = 0; held && i < PSXSPU_NVOICES; i++)
            if (held >> i & 1) {
                Voice *v = &spu->voice[i];
                v->env_level = before[i].env_level, v->env_divider = before[i].env_divider;
                v->env_phase = before[i].env_phase;
            }
    }
}

static void emu_write(unsigned reg, uint16_t v) {
    const int same = emu_regs[reg >> 1] == v, hi = (reg & 2) != 0;
    uint32_t bits = (uint32_t)v << (hi ? 16 : 0);

    emu_regs[reg >> 1] = v;
    /* (what is written again and changes nothing doesn't bring it up to date:
       all but the repeat address, keys, the reverb's place, transfers and the control) */
    if (same && ((reg < 0x188 && (reg & 0xF) != 0xE) || (reg >= 0x190 && reg <= 0x1A0) || reg == 0x1A4 || reg >= 0x1B0))
        return;
    if (!v && reg >= 0x188 && reg < 0x190)
        return;
    emu_render(16);
    switch (reg) {
    case 0x188: case 0x18A:
        emu_on = emu_now;
        emu_render(2);
        spu->key_on |= bits;
        return;
    case 0x18C: case 0x18E:
        if (emu_now - emu_on < 786)
            bits &= ~((uint32_t)emu_regs[(reg - 4) >> 1] << (hi ? 16 : 0));
        emu_render(2);
        spu->key_on &= ~bits;
        for (int i = 0; i < PSXSPU_NVOICES; i++)
            if (bits >> i & 1)
                spu->voice[i].env_phase = ENV_RELEASE, spu->voice[i].env_divider = 0;
        return;
    case 0x198: emu_rvb = (emu_rvb & 0xFFFF0000u) | v; return;
    case 0x19A: emu_rvb = (emu_rvb & 0xFFFFu) | bits; return;
    }
    psxspu_write(spu, reg, v);
    /* (a volume counts at once; the console's from its next step on) */
    if (reg < 0x180 && (reg & 0xF) < 4 && !(v & 0x8000))
        spu->voice[reg >> 4].sweep[reg >> 1 & 1].current = (uint16_t)(v << 1);
    if ((reg == 0x180 || reg == 0x182) && !(v & 0x8000))
        spu->main_sweep[hi].current = (uint16_t)(v << 1);
}

static void write_wav(const char *path, const int16_t *s, size_t frames) {
    FILE *f = fopen(path, "wb");
    if (!f)
        die("can't write the WAV");
    uint32_t data = (uint32_t)(frames * 4);
    uint8_t h[44];
    memcpy(h, "RIFF", 4);
    uint32_t v = 36 + data;
    memcpy(h + 4, &v, 4);
    memcpy(h + 8, "WAVEfmt ", 8);
    v = 16, memcpy(h + 16, &v, 4);
    uint16_t w = 1;
    memcpy(h + 20, &w, 2);
    w = 2, memcpy(h + 22, &w, 2);
    v = PSXSPU_RATE, memcpy(h + 24, &v, 4);
    v = PSXSPU_RATE * 4, memcpy(h + 28, &v, 4);
    w = 4, memcpy(h + 32, &w, 2);
    w = 16, memcpy(h + 34, &w, 2);
    memcpy(h + 36, "data", 4);
    memcpy(h + 40, &data, 4);
    fwrite(h, 1, 44, f);
    fwrite(s, 4, frames, f);
    fclose(f);
}

static int ram_bad;
static unsigned ram_checks;
static uint64_t counts[32];
static uint32_t last_frame;
static uint64_t emu_total;

/* the recording through the SPU */
static void replay(FILE *f, int as_emulator, int verbose) {
    static uint32_t *buf;
    static size_t buf_cap, dma_cap;
    static uint16_t *dma_tmp;

    rewind(f);
    emulator = as_emulator;
    spu = psxspu_create();
    ours_n = 0;
    cd_r = cd_w = 0, cd_active = 0;
    if (as_emulator) {
        shadow[0] = psxspu_create(), shadow[1] = psxspu_create();
        spu->rvb_pos = 0; /* (the first of two samples is next) */
    }
    /* what the emulator's own BIOS leaves in sound RAM before the recording
       starts (libpcsxcore/psxbios.c: the end of a block of silence) */
    psxspu_ram(spu)[0x4490 / 2] = 0x300;
    psxspu_set_cd_input(spu, as_emulator ? emu_cd_input : cd_input, NULL);

    uint64_t base = 0, last_cycle = 0;
    uint32_t last32 = 0;
    int started = 0;

    for (;;) {
        uint32_t h;
        if (fread(&h, 4, 1, f) != 1)
            break;
        unsigned kind = h >> 24, n = h & 0xFFFFFF;
        if (n > buf_cap) {
            buf_cap = n * 2;
            buf = realloc(buf, buf_cap * 4);
            if (!buf)
                die("out of memory");
        }
        if (fread(buf, 4, n, f) != n)
            die("truncated recording");
        if (kind < 32 && !as_emulator)
            counts[kind]++;
        if (kind == 24) {
            /* the emulator's sample clock: its first frame's clock less the
               samples it had output by then (the clock before the first frame
               isn't where its samples start) */
            long here = ftell(f);
            uint32_t hh, w[3];
            base = buf[0];
            while (fread(&hh, 4, 1, f) == 1) {
                if (hh >> 24 == 22 && fread(w, 4, 3, f) == 3) {
                    base = w[1] - (uint64_t)w[2] * CYCLES_PER_SAMPLE;
                    break;
                }
                fseek(f, (long)(hh & 0xFFFFFF) * 4, SEEK_CUR);
            }
            fseek(f, here, SEEK_SET);
            last_cycle = last32 = (uint32_t)base;
            started = 1;
            continue;
        }
        if (!started)
            die("no start record");
        if (kind >= 16 && kind <= 21) {
            /* a timed event: catch up to its sample, then apply it */
            uint32_t c32 = buf[0];
            last_cycle += (uint32_t)(c32 - last32);
            last32 = c32;
            if (as_emulator)
                emu_now = last_cycle > base ? last_cycle - base : 0;
            else if (last_cycle > base)
                render_to((last_cycle - base) / CYCLES_PER_SAMPLE);
        }
        switch (kind) {
        case 16:
            if (as_emulator)
                emu_write(buf[1] >> 16, (uint16_t)buf[1]);
            else
                psxspu_write(spu, buf[1] >> 16, (uint16_t)buf[1]);
            break;
        case 17: {
            size_t hw = buf[1];
            if (as_emulator) /* (with the transfer's own time) */
                emu_now += hw * 8, emu_render(2), emu_now -= hw * 8;
            psxspu_dma_write(spu, (const uint16_t *)(buf + 2), hw);
            break;
        }
        case 18: {
            size_t hw = buf[1];
            if (hw > dma_cap) {
                dma_cap = hw;
                dma_tmp = realloc(dma_tmp, hw * 2);
            }
            if (as_emulator)
                emu_render(2);
            psxspu_dma_read(spu, dma_tmp, hw);
            break;
        }
        case 19: {
            const int16_t *s = (const int16_t *)(buf + 2);
            if (as_emulator) {
                if (emu_cdda.r == emu_cdda.w)
                    emu_render(2);
                for (uint32_t i = 0; i < buf[1] / 4; i++)
                    emu_push(&emu_cdda, s[2 * i], s[2 * i + 1]);
                emu_clear = 512;
                break;
            }
            cd_active = 1;
            for (uint32_t i = 0; i < buf[1] / 4; i++)
                cd_push(s[2 * i], s[2 * i + 1]);
            break;
        }
        case 20:
            if (as_emulator) {
                if (emu_xa.r != emu_xa.w || emu_cdda.r != emu_cdda.w)
                    emu_render(2);
                for (int i = 0; i < 4; i++)
                    emu_cdv[i] = (uint8_t)(buf[1] >> 8 * i);
                break;
            }
            cd_ll = buf[1] & 0xFF, cd_lr = (buf[1] >> 8) & 0xFF;
            cd_rl = (buf[1] >> 16) & 0xFF, cd_rr = buf[1] >> 24;
            break;
        case 21:
            if (as_emulator) {
                if ((buf[1] & 0xFFFF) == 0) /* the drive stops: what is waiting goes */
                    emu_xa.r = emu_xa.w;
                if (emu_xa.r == emu_xa.w)
                    emu_render(2);
                emu_xa_push((const int16_t *)(buf + 2), buf[1] & 0xFFFF, (buf[1] >> 16) & 1, (buf[1] >> 20) * 100);
                break;
            }
            cd_active = 1;
            xa_push((const int16_t *)(buf + 2), buf[1] & 0xFFFF, (buf[1] >> 16) & 1, (buf[1] >> 20) * 100);
            break;
        case 22: {
            uint32_t frame = buf[0], ns = buf[2];
            if (as_emulator) {
                emu_total += ns;
                emu_now = emu_total * CYCLES_PER_SAMPLE;
                emu_render(2);
                break;
            }
            if (emu_n + ns > emu_cap) {
                emu_cap = (emu_n + ns) * 2;
                emu = realloc(emu, emu_cap * 4);
                emu_frame = realloc(emu_frame, emu_cap * 4);
                if (!emu || !emu_frame)
                    die("out of memory");
            }
            memcpy(emu + 2 * emu_n, buf + 3, ns * 4);
            for (uint32_t i = 0; i < ns; i++)
                emu_frame[emu_n + i] = frame;
            emu_n += ns;
            uint64_t clock = base + (uint64_t)emu_n * CYCLES_PER_SAMPLE;
            if (verbose && (uint32_t)clock != buf[1])
                fprintf(stderr, "frame %u: the emulator's clock %08x, its samples say %08x\n", frame, buf[1],
                        (uint32_t)clock);
            last_frame = frame;
            break;
        }
        case 23: {
            /* sound RAM: ours brought to the emulator's output first */
            uint32_t frame = buf[0];
            if (as_emulator)
                break;
            render_to(emu_n);
            const uint16_t *theirs = (const uint16_t *)(buf + 1), *mine = psxspu_ram(spu);
            uint32_t rvb = (uint32_t)psxspu_read(spu, 0x1A2) << 3;
            if (!rvb || rvb > PSXSPU_RAM_SIZE)
                rvb = PSXSPU_RAM_SIZE;
            size_t cap = 0, data = 0, rv = 0, first = 0;
            for (size_t i = 0; i < PSXSPU_RAM_SIZE / 2; i++) {
                if (mine[i] == theirs[i])
                    continue;
                if (i * 2 < 0x1000)
                    cap++;
                else if (i * 2 < rvb) {
                    if (!data)
                        first = i * 2;
                    data++;
                } else
                    rv++;
            }
            ram_checks++;
            if (data)
                ram_bad = 1;
            if (data || verbose)
                printf("frame %5u sound RAM: sample area (0x1000-0x%05x) %s%zu halfwords differ"
                       " (first 0x%05zx); capture buffers %zu, reverb area %zu\n",
                       frame, rvb, data ? "" : "equal, ", data, first, cap, rv);
            break;
        }
        default:
            break;
        }
    }
    if (!as_emulator)
        render_to(emu_n);
}

static double sig, dif;
static uint64_t eq, total;
static int peak;
static size_t first, last, different;

/* the output against the recording's */
static void compare(unsigned window, unsigned from, unsigned to) {
    sig = dif = 0, eq = total = 0, peak = 0;
    first = different = (size_t)-1, last = 0;
    double wsig = 0, wdif = 0;
    uint64_t weq = 0, wn = 0;
    int wpeak = 0;
    uint32_t wstart = 0;
    for (size_t i = 0; i < emu_n; i++) {
        uint32_t fr = emu_frame[i];
        if (fr < from || fr > to)
            continue;
        if (first == (size_t)-1)
            first = i, wstart = fr;
        last = i;
        for (int c = 0; c < 2; c++) {
            int e = emu[2 * i + c], o = ours[2 * i + c], d = o - e;
            sig += (double)e * e, wsig += (double)e * e;
            dif += (double)d * d, wdif += (double)d * d;
            if (!d)
                eq++, weq++;
            else if (different == (size_t)-1)
                different = i;
            if (abs(d) > wpeak)
                wpeak = abs(d);
            if (abs(d) > peak)
                peak = abs(d);
            total++, wn++;
        }
        if (window && (i + 1 == emu_n || emu_frame[i + 1] >= wstart + window || emu_frame[i + 1] > to)) {
            double rs = sqrt(wsig / wn), rd = sqrt(wdif / wn);
            printf("frames %5u-%5u  rms %7.1f  diff rms %7.1f peak %5d  %s%5.1f dB  equal %5.1f%%\n", wstart, fr,
                   rs, rd, wpeak, rd > 0 && rs > 0 ? "" : " ",
                   rd > 0 && rs > 0 ? 20 * log10(rs / rd) : (rs > 0 ? INFINITY : 0.0), 100.0 * weq / wn);
            wsig = wdif = 0, weq = wn = 0, wpeak = 0, wstart = fr + 1;
        }
    }
}

static void print_output(const char *how) {
    double rs = sqrt(sig / (total ? total : 1)), rd = sqrt(dif / (total ? total : 1));
    printf("%s: %" PRIu64 " samples, %.2f%% equal, signal rms %.1f, difference rms %.1f (%.1f dB below), peak %d\n", how,
           total / 2, 100.0 * eq / (total ? total : 1), rs, rd, rd > 0 ? 20 * log10(rs / rd) : INFINITY, peak);
}

static void write_wavs(const char *wav) {
    char p[4096];
    if (first == (size_t)-1)
        return;
    snprintf(p, sizeof p, "%s.emu.wav", wav);
    write_wav(p, emu + 2 * first, last - first + 1);
    snprintf(p, sizeof p, "%s.ours.wav", wav);
    write_wav(p, ours + 2 * first, last - first + 1);
}

int main(int argc, char **argv) {
    const char *path = NULL, *wav = NULL;
    int verbose = 0, as_emulator = 0;
    unsigned window = 60, from = 0, to = ~0u;
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-v"))
            verbose = 1;
        else if (!strcmp(argv[i], "--window") && i + 1 < argc)
            window = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--wav") && i + 1 < argc)
            wav = argv[++i];
        else if (!strcmp(argv[i], "--from") && i + 1 < argc)
            from = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--to") && i + 1 < argc)
            to = (unsigned)strtoul(argv[++i], NULL, 0);
        else if (!strcmp(argv[i], "--emulator"))
            as_emulator = 1;
        else if (argv[i][0] != '-' && !path)
            path = argv[i];
        else
            die("usage: spu_replay [-v] [--window N] [--wav PREFIX] [--from F] [--to F] [--emulator] LOG");
    }
    if (!path)
        die("usage: spu_replay [-v] [--window N] [--wav PREFIX] [--from F] [--to F] [--emulator] LOG");
    FILE *f = fopen(path, "rb");
    if (!f)
        die("can't open the recording");

    replay(f, 0, verbose);
    compare(as_emulator ? 0 : window, from, to);
    print_output("as the console");
    if (wav && !as_emulator)
        write_wavs(wav);
    replay(f, 1, verbose);
    compare(as_emulator ? window : 0, from, to);
    print_output("as the emulator");
    if (wav && as_emulator)
        write_wavs(wav);
    fclose(f);
    double db = rvb_dif > 0 ? 10 * log10(rvb_sig / rvb_dif) : INFINITY;
    printf("the reverb's arithmetic: %.1f dB apart\n", db);
    if (different != (size_t)-1)
        printf("DIFFERS from the emulator's at sample %zu (frame %u)\n", different, emu_frame[different]);
    if (db < REVERB_DB)
        printf("the reverb DIFFERS: less than %d dB\n", REVERB_DB);
    printf("records: %" PRIu64 " register writes, %" PRIu64 " DMA writes, %" PRIu64 " DMA reads, %" PRIu64
           " CD-DA, %" PRIu64 " XA, %" PRIu64 " frames (last %u)\n",
           counts[16], counts[17], counts[18], counts[19], counts[21], counts[22], last_frame);
    printf("sound RAM: %u checkpoints, the sample area %s\n", ram_checks, ram_bad ? "DIFFERS" : "equal at every one");
    if (cd_underruns)
        printf("CD input: %" PRIu64 " samples without data\n", cd_underruns);
    psxspu_destroy(spu);
    return ram_bad || different != (size_t)-1 || db < REVERB_DB;
}
