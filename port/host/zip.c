/* C20H25N3O: a disc image out of a zip (disc.c): its .cue and .bins, stored
   or deflated (APPNOTE.TXT's layout, RFC 1951's coding), each written to a
   file as it is unpacked, with the CRC-32 the zip gives checked and its SHA-1
   made on the way.  Nothing is kept in memory but a buffer. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>

#include "host.h"
#include "sha1.h"

static uint32_t le16(const uint8_t *p) {
    return p[0] | (uint32_t) p[1] << 8;
}

static uint32_t le32(const uint8_t *p) {
    return le16(p) | le16(p + 2) << 16;
}

int host_zip_list(const char *path, HostZipFile **files, char *err, size_t errlen) {
    static uint8_t tail[65536 + 22];
    FILE *f = fopen(path, "rb");
    uint8_t *dir = NULL;
    HostZipFile *list = NULL;
    long len, at, k;
    uint32_t n, size, off, i, o = 0;
    int found = 0;

    if (!f) {
        snprintf(err, errlen, "can't open %s: %s", path, strerror(errno));
        return -1;
    }
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    at = len > (long) sizeof(tail) ? len - (long) sizeof(tail) : 0;
    fseek(f, at, SEEK_SET);
    len = (long) fread(tail, 1, sizeof(tail), f);
    for (k = len - 22; k >= 0 && le32(tail + k) != 0x06054B50; k--) {
    }
    if (k < 0) {
        snprintf(err, errlen, "%s isn't a zip, or isn't whole", path);
        fclose(f);
        return -1;
    }
    n = le16(tail + k + 10);
    size = le32(tail + k + 12);
    off = le32(tail + k + 16);
    if (size > 16u << 20 || off == 0xFFFFFFFF || !(dir = malloc(size + 1)) || !(list = calloc(n + 1, sizeof(*list))) ||
        fseek(f, (long) off, SEEK_SET) != 0 || fread(dir, 1, size, f) != size) {
        free(dir);
        free(list);
        fclose(f);
        snprintf(err, errlen, "%s: its list of files can't be read", path);
        return -1;
    }
    fclose(f);
    for (i = 0; i < n && o + 46 <= size && le32(dir + o) == 0x02014B50; i++) {
        const uint8_t *e = dir + o;
        const char *name = (const char *) e + 46, *p;
        uint32_t nl = le16(e + 28), flags = le16(e + 8);
        HostZipFile *z = &list[found];

        if (o + 46 + nl > size) {
            break;
        }
        o += 46 + nl + le16(e + 30) + le16(e + 32);
        /* (its own name, without the directories: it goes in one of ours) */
        for (p = name + nl; p > name && p[-1] != '/' && p[-1] != '\\' && p[-1] != ':' && p[-1] != '\0'; p--) {
        }
        nl -= (uint32_t) (p - name);
        if (nl < 5 || nl >= sizeof(z->name) ||
            (strncasecmp(p + nl - 4, ".bin", 4) != 0 && strncasecmp(p + nl - 4, ".cue", 4) != 0)) {
            continue;
        }
        memcpy(z->name, p, nl);
        z->name[nl] = '\0';
        z->method = le16(e + 10);
        z->crc = le32(e + 16);
        z->packed = le32(e + 20);
        z->size = le32(e + 24);
        z->local = le32(e + 42);
        if (z->packed == 0xFFFFFFFF || z->size == 0xFFFFFFFF || (flags & 1) || (z->method != 0 && z->method != 8)) {
            snprintf(err, errlen, "%s: %s is packed in a way this program can't unpack: unpack the zip and give the .cue",
                     path, z->name);
            free(dir);
            free(list);
            return -1;
        }
        found++;
    }
    free(dir);
    if (!found) {
        snprintf(err, errlen, "%s has no disc image (.cue and .bin) in it", path);
        free(list);
        return -1;
    }
    *files = list;
    return found;
}

/* ---- the packed bytes in, a bit at a time; the unpacked ones out ---- */

#define WINDOW 32768u
#define OUT_SIZE (1u << 18)

typedef struct Unpack {
    FILE *in, *out;
    uint32_t left;          /* packed bytes not read yet */
    uint8_t ibuf[1 << 16];
    size_t ipos, ilen;
    uint64_t bits;
    int nbits;
    int dry;                /* bytes asked for past the packed data's end */
    int unwritten;          /* a write failed */
    uint8_t obuf[OUT_SIZE]; /* the last WINDOW bytes written are kept before opos */
    uint32_t opos, osent;
    uint64_t total;
    uint32_t crc;
    Sha1 sha;
} Unpack;

static uint32_t crc_of(uint32_t c, const uint8_t *p, size_t n) {
    static uint32_t t[4][256];
    uint32_t i;

    if (!t[0][1]) {
        for (i = 0; i < 256; i++) {
            uint32_t v = i;
            int k;

            for (k = 0; k < 8; k++) {
                v = v & 1 ? 0xEDB88320u ^ (v >> 1) : v >> 1;
            }
            t[0][i] = v;
        }
        for (i = 0; i < 256; i++) {
            t[1][i] = t[0][t[0][i] & 0xFF] ^ (t[0][i] >> 8);
            t[2][i] = t[0][t[1][i] & 0xFF] ^ (t[1][i] >> 8);
            t[3][i] = t[0][t[2][i] & 0xFF] ^ (t[2][i] >> 8);
        }
    }
    for (; n >= 4; n -= 4, p += 4) {
        c ^= le32(p);
        c = t[3][c & 0xFF] ^ t[2][(c >> 8) & 0xFF] ^ t[1][(c >> 16) & 0xFF] ^ t[0][c >> 24];
    }
    while (n--) {
        c = t[0][(c ^ *p++) & 0xFF] ^ (c >> 8);
    }
    return c;
}

static void send(Unpack *u) {
    const uint8_t *p = u->obuf + u->osent;
    size_t n = u->opos - u->osent;

    u->crc = crc_of(u->crc, p, n);
    sha1_add(&u->sha, p, n);
    if (fwrite(p, 1, n, u->out) != n) {
        u->unwritten = 1;
    }
    u->total += n;
    u->osent = u->opos;
    if (u->opos > OUT_SIZE - 512) {
        memmove(u->obuf, u->obuf + u->opos - WINDOW, WINDOW);
        u->opos = u->osent = WINDOW;
    }
}

/* (after it, 258 bytes more fit) */
static inline void room(Unpack *u) {
    if (u->opos > OUT_SIZE - 512) {
        send(u);
    }
}

static int more(Unpack *u) {
    size_t n = u->left < sizeof(u->ibuf) ? u->left : sizeof(u->ibuf);

    u->ipos = 0;
    u->ilen = n ? fread(u->ibuf, 1, n, u->in) : 0;
    u->left -= (uint32_t) u->ilen;
    return u->ilen != 0;
}

/* past the data's end, zeros: a few are looked at, never taken (dry) */
static inline int bad(const Unpack *u) {
    return u->unwritten || u->dry * 8 > u->nbits;
}

/* at least 57 bits waiting */
static inline void fill(Unpack *u) {
    while (u->nbits <= 56) {
        if (u->ipos == u->ilen && !more(u)) {
            u->dry++;
            u->nbits += 8;
            continue;
        }
        u->bits |= (uint64_t) u->ibuf[u->ipos++] << u->nbits;
        u->nbits += 8;
    }
}

static inline uint32_t take(Unpack *u, int n) {
    uint32_t v = (uint32_t) (u->bits & ((1u << n) - 1));

    u->bits >>= n;
    u->nbits -= n;
    return v;
}

/* a canonical code: the short ones by a table of their first bits, the
   long ones a length at a time */
#define FAST 10
typedef struct Code {
    uint16_t fast[1 << FAST]; /* symbol << 4 | length; 0: longer */
    uint16_t count[16];
    uint16_t sym[288];
} Code;

static int code_make(Code *c, const uint8_t *len, int n) {
    uint16_t next[16], at[16];
    int left = 1;
    int i, l, code = 0;

    memset(c, 0, sizeof(*c));
    for (i = 0; i < n; i++) {
        c->count[len[i]]++;
    }
    c->count[0] = 0;
    at[0] = at[1] = 0;
    for (l = 1; l < 16; l++) {
        left = left * 2 - c->count[l];
        if (left < 0) {
            return 0;
        }
        code = (code + c->count[l - 1]) << 1;
        next[l] = (uint16_t) code;
        if (l < 15) {
            at[l + 1] = (uint16_t) (at[l] + c->count[l]);
        }
    }
    for (i = 0; i < n; i++) {
        uint32_t v, r = 0;
        int k;

        l = len[i];
        if (l == 0) {
            continue;
        }
        c->sym[at[l]++] = (uint16_t) i;
        v = next[l]++;
        if (l > FAST) {
            continue;
        }
        for (k = 0; k < l; k++) {
            r |= ((v >> k) & 1) << (l - 1 - k);
        }
        for (; r < 1 << FAST; r += 1u << l) {
            c->fast[r] = (uint16_t) (i << 4 | l);
        }
    }
    return 1;
}

/* the next symbol, -1: none (15 bits must be waiting) */
static inline int symbol(Unpack *u, const Code *c) {
    uint32_t e = c->fast[u->bits & ((1 << FAST) - 1)];
    int code = 0, first = 0, index = 0, l;
    uint64_t b = u->bits;

    if (e) {
        u->bits >>= e & 15;
        u->nbits -= (int) (e & 15);
        return (int) (e >> 4);
    }
    for (l = 1; l < 16; l++) {
        int n = c->count[l];

        code |= (int) (b & 1);
        b >>= 1;
        if (code - first < n) {
            u->bits = b;
            u->nbits -= l;
            return c->sym[index + code - first];
        }
        index += n;
        first = (first + n) << 1;
        code <<= 1;
    }
    return -1;
}

static int codes(Unpack *u, const Code *lit, const Code *dist) {
    static const uint16_t lbase[29] = { 3,  4,  5,  6,  7,  8,  9,  10, 11,  13,  15,  17,  19,  23, 27,
                                        31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 };
    static const uint8_t lext[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 };
    static const uint16_t dbase[30] = { 1,   2,   3,   4,   5,   7,    9,    13,   17,   25,   33,   49,   65,    97,    129,
                                        193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 };
    static const uint8_t dext[30] = { 0, 0, 0, 0, 1, 1, 2, 2,  3,  3,  4,  4,  5,  5,  6,
                                      6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 };

    for (;;) {
        int s;
        uint32_t n, d;
        uint8_t *q;

        fill(u);
        s = symbol(u, lit);
        if (s < 0 || bad(u)) {
            return 0;
        }
        room(u);
        if (s < 256) {
            u->obuf[u->opos++] = (uint8_t) s;
            continue;
        }
        if (s == 256) {
            return 1;
        }
        if (s > 285) {
            return 0;
        }
        n = lbase[s - 257] + take(u, lext[s - 257]);
        fill(u);
        s = symbol(u, dist);
        if (s < 0 || s > 29) {
            return 0;
        }
        d = dbase[s] + take(u, dext[s]);
        if (d > u->opos) {
            return 0;
        }
        q = u->obuf + u->opos;
        u->opos += n;
        while (n--) {
            *q = *(q - d);
            q++;
        }
    }
}

static int inflate(Unpack *u) {
    static Code lit, dist;
    int last;

    do {
        int type;

        fill(u);
        last = (int) take(u, 1);
        type = (int) take(u, 2);
        if (type == 0) {
            uint32_t n;

            take(u, u->nbits & 7);
            fill(u);
            n = take(u, 16);
            if (n != (take(u, 16) ^ 0xFFFF)) {
                return 0;
            }
            while (n--) {
                fill(u);
                room(u);
                u->obuf[u->opos++] = (uint8_t) take(u, 8);
            }
        } else if (type == 1) {
            uint8_t len[288];

            memset(len, 8, 144);
            memset(len + 144, 9, 112);
            memset(len + 256, 7, 24);
            memset(len + 280, 8, 8);
            code_make(&lit, len, 288);
            memset(len, 5, 30);
            code_make(&dist, len, 30);
            if (!codes(u, &lit, &dist)) {
                return 0;
            }
        } else if (type == 2) {
            static const uint8_t order[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 };
            uint8_t len[288 + 32 + 140] = { 0 };
            int nl = (int) take(u, 5) + 257, nd = (int) take(u, 5) + 1, nc = (int) take(u, 4) + 4;
            int i;

            if (nl > 286 || nd > 30) {
                return 0;
            }
            for (i = 0; i < nc; i++) {
                fill(u);
                len[order[i]] = (uint8_t) take(u, 3);
            }
            if (!code_make(&lit, len, 19)) {
                return 0;
            }
            memset(len, 0, sizeof(len));
            for (i = 0; i < nl + nd;) {
                int s, n, v = 0;

                fill(u);
                s = symbol(u, &lit);
                if (s < 0) {
                    return 0;
                }
                if (s < 16) {
                    len[i++] = (uint8_t) s;
                    continue;
                }
                if (s == 16) {
                    if (i == 0) {
                        return 0;
                    }
                    v = len[i - 1];
                    n = 3 + (int) take(u, 2);
                } else {
                    n = s == 17 ? 3 + (int) take(u, 3) : 11 + (int) take(u, 7);
                }
                while (n--) {
                    len[i++] = (uint8_t) v;
                }
            }
            if (i != nl + nd || !code_make(&lit, len, nl) || !code_make(&dist, len + nl, nd) ||
                !codes(u, &lit, &dist)) {
                return 0;
            }
        } else {
            return 0;
        }
        if (bad(u)) {
            return 0;
        }
    } while (!last);
    return 1;
}

int host_zip_unpack(const char *path, const HostZipFile *z, const char *out, uint8_t sha1[20], char *err, size_t errlen) {
    Unpack *u;
    uint8_t h[30];
    int ok, wrote;

    u = calloc(1, sizeof(*u));
    if (!u || !(u->in = fopen(path, "rb"))) {
        snprintf(err, errlen, "can't open %s: %s", path, strerror(errno));
        free(u);
        return 0;
    }
    if (fseek(u->in, (long) z->local, SEEK_SET) != 0 || fread(h, 1, 30, u->in) != 30 || le32(h) != 0x04034B50 ||
        fseek(u->in, (long) (le16(h + 26) + le16(h + 28)), SEEK_CUR) != 0) {
        snprintf(err, errlen, "%s: %s isn't where the zip says", path, z->name);
        fclose(u->in);
        free(u);
        return 0;
    }
    u->out = fopen(out, "wb");
    if (!u->out) {
        snprintf(err, errlen, "can't write %s: %s", out, strerror(errno));
        fclose(u->in);
        free(u);
        return 0;
    }
    u->left = z->packed;
    u->crc = 0xFFFFFFFF;
    sha1_init(&u->sha);
    if (z->method == 0) {
        ok = 1;
        while (!u->unwritten && more(u)) {
            memcpy(u->obuf + u->opos, u->ibuf, u->ilen);
            u->opos += (uint32_t) u->ilen;
            if (u->opos > OUT_SIZE - (1u << 16) - 512) {
                send(u);
                u->opos = u->osent = 0;
            }
        }
    } else {
        ok = inflate(u);
    }
    send(u);
    wrote = !u->unwritten && fflush(u->out) == 0;
    wrote = fclose(u->out) == 0 && wrote;
    fclose(u->in);
    sha1_end(&u->sha, sha1);
    if (!wrote) {
        snprintf(err, errlen, "can't write %s (%u MB): %s", out, (unsigned) (z->size >> 20), strerror(errno));
    } else if (!ok || u->total != z->size || (u->crc ^ 0xFFFFFFFF) != z->crc) {
        snprintf(err, errlen, "%s is damaged (%s can't be unpacked whole): get it again", path, z->name);
        ok = 0;
    }
    free(u);
    if (!ok || !wrote) {
        remove(out);
        return 0;
    }
    return 1;
}
