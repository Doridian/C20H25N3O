/* The SPU's ADPCM (tools/vag.py, which has the same in Python): 16-byte
   blocks of 28 samples, a shift and filter, flags, then the samples' 4 bits
   each. */
#include <stdint.h>
#include <stddef.h>

static const int F0[16] = {0, 60, 115, 98, 122};
static const int F1[16] = {0, 0, -52, -55, -60};

static int clamp(int v) {
    return v < -0x8000 ? -0x8000 : v > 0x7FFF ? 0x7FFF : v;
}

static int sample(int nibble, int head, int s1, int s2) {
    int shift = head & 15, filter = head >> 4;
    int v = (int16_t) (nibble << 12) >> (shift > 12 ? 9 : shift);

    return clamp(v + ((s1 * F0[filter] + s2 * F1[filter] + 32) >> 6));
}

/* hist: the last sample and the one before. */
void vag_decode(const uint8_t *in, size_t blocks, int16_t *out, int32_t *hist) {
    int s1 = hist[0], s2 = hist[1];

    for (; blocks; blocks--, in += 16) {
        for (int i = 0; i < 28; i++) {
            int v = sample(in[2 + i / 2] >> (i & 1) * 4 & 15, in[0], s1, s2);
            s2 = s1;
            s1 = v;
            *out++ = v;
        }
    }
    hist[0] = s1;
    hist[1] = s2;
}

/* A block's 14 bytes for a given shift and filter: the squared error, and
   the last two samples as they will be played.  (An exact fit is found if
   there is one, the lowest of the nibbles that clamping makes the same.) */
static int64_t encode(const int16_t *in, int head, uint8_t *out, int32_t *hist) {
    int s1 = hist[0], s2 = hist[1];
    int64_t error = 0;

    for (int i = 0; i < 28; i++) {
        int best = 0, bestv = 0;
        int64_t least = INT64_MAX;
        for (int n = 0; n < 16; n++) {
            int v = sample(n, head, s1, s2);
            int64_t d = (int64_t) (v - in[i]) * (v - in[i]);
            if (d < least) {
                least = d;
                best = n;
                bestv = v;
            }
        }
        out[2 + i / 2] = i & 1 ? out[2 + i / 2] | best << 4 : best;
        error += least;
        s2 = s1;
        s1 = bestv;
    }
    hist[0] = s1;
    hist[1] = s2;
    return error;
}

/* heads: two bytes a block, the shift and filter and the flags.  A block
   that they give exactly is as they say; for any other, the shift and filter
   with the least error are taken and changed in heads.  Returns how many
   changed. */
size_t vag_encode(const int16_t *in, size_t blocks, uint8_t *heads, uint8_t *out, int32_t *hist) {
    size_t changed = 0;

    for (; blocks; blocks--, in += 28, out += 16, heads += 2) {
        int32_t h[2] = {hist[0], hist[1]};
        if (encode(in, heads[0], out, h) != 0) {
            int64_t least = INT64_MAX;
            int head = 0;
            for (int f = 0; f < 5; f++) {
                for (int s = 0; s <= 12; s++) {
                    int32_t t[2] = {hist[0], hist[1]};
                    int64_t e = encode(in, f << 4 | s, out, t);
                    if (e < least) {
                        least = e;
                        head = f << 4 | s;
                    }
                }
            }
            h[0] = hist[0];
            h[1] = hist[1];
            encode(in, head, out, h);
            heads[0] = head;
            changed++;
        }
        hist[0] = h[0];
        hist[1] = h[1];
        out[0] = heads[0];
        out[1] = heads[1];
    }
    return changed;
}
