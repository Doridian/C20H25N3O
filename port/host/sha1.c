/* C20H25N3O: SHA-1 (FIPS 180-4) */
#include <string.h>

#include "sha1.h"

static uint32_t rol(uint32_t v, int n) {
    return v << n | v >> (32 - n);
}

static void block(uint32_t h[5], const uint8_t *p) {
    uint32_t w[80];
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4];
    int i;

    for (i = 0; i < 16; i++) {
        w[i] = (uint32_t) p[i * 4] << 24 | (uint32_t) p[i * 4 + 1] << 16 | (uint32_t) p[i * 4 + 2] << 8 | p[i * 4 + 3];
    }
    for (; i < 80; i++) {
        w[i] = rol(w[i - 3] ^ w[i - 8] ^ w[i - 14] ^ w[i - 16], 1);
    }
#define ROUND(f, k)                                    \
    {                                                  \
        uint32_t t = rol(a, 5) + (f) + e + (k) + w[i]; \
        e = d;                                         \
        d = c;                                         \
        c = rol(b, 30);                                \
        b = a;                                         \
        a = t;                                         \
    }
    for (i = 0; i < 20; i++) ROUND((b & c) | (~b & d), 0x5A827999)
    for (; i < 40; i++) ROUND(b ^ c ^ d, 0x6ED9EBA1)
    for (; i < 60; i++) ROUND((b & c) | (b & d) | (c & d), 0x8F1BBCDC)
    for (; i < 80; i++) ROUND(b ^ c ^ d, 0xCA62C1D6)
#undef ROUND
    h[0] += a;
    h[1] += b;
    h[2] += c;
    h[3] += d;
    h[4] += e;
}

void sha1_init(Sha1 *s) {
    static const uint32_t h[5] = { 0x67452301, 0xEFCDAB89, 0x98BADCFE, 0x10325476, 0xC3D2E1F0 };

    memcpy(s->h, h, sizeof(h));
    s->len = 0;
}

void sha1_add(Sha1 *s, const void *data, size_t n) {
    const uint8_t *p = data;
    size_t have = s->len & 63;

    s->len += n;
    if (have) {
        size_t k = 64 - have < n ? 64 - have : n;

        memcpy(s->buf + have, p, k);
        p += k;
        n -= k;
        if (have + k < 64) {
            return;
        }
        block(s->h, s->buf);
    }
    for (; n >= 64; p += 64, n -= 64) {
        block(s->h, p);
    }
    memcpy(s->buf, p, n);
}

void sha1_end(Sha1 *s, uint8_t out[20]) {
    uint64_t bits = s->len * 8;
    uint8_t pad[72] = { 0x80 };
    size_t n = 64 - ((s->len + 8) & 63);
    int i;

    for (i = 0; i < 8; i++) {
        pad[n + (size_t) i] = (uint8_t) (bits >> (56 - 8 * i));
    }
    sha1_add(s, pad, n + 8);
    for (i = 0; i < 20; i++) {
        out[i] = (uint8_t) (s->h[i / 4] >> (24 - 8 * (i % 4)));
    }
}
