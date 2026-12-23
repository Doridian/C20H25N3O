/* C20H25N3O: whether two recordings fed their GPUs the same commands (the
 * format of gpu_pictures.c), for port/tools/state_check.py.
 *
 *   gpu_stream LOG FIRST[-LAST] OTHER FIRST[-LAST]
 *
 * What is drawn and what is uploaded are two streams, as an interrupt draws
 * the loading screen between the uploads, and where depends on time.  OTHER
 * may have more, before (another program's last list, in the same frame) and
 * after.  A command 0 before the first of the drawn is left out: ResetGraph()
 * writes its jump table's address & 0xFFFFFF to GP0, which does nothing and
 * the port hasn't.  Both are read side by side, so either may be a pipe.
 * Prints how much was compared, and where the first difference is; 1 for one.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { DRAWN, UPLOADED, STREAMS };
#define SAME 12 /* words that tell where a stream starts in the other */

typedef struct Stream {
    uint32_t *words, *frames; /* each word, and its frame */
    size_t n, cap;
} Stream;

typedef struct Log {
    Stream s[STREAMS];
    uint32_t packet[16];
    int have;        /* of a packet's first words */
    uint32_t left;   /* of the packet's words, once its length is known */
    int polyline;    /* 1: up to its end mark */
    int to;
    int drawn; /* whether something was, yet */
    FILE *f;
    uint32_t first, last, frame; /* those compared; the one read */
    uint32_t *buf;
    size_t cap;
} Log;

static void put(Stream *s, uint32_t w, uint32_t frame) {
    if (s->n == s->cap) {
        s->cap = s->cap ? s->cap * 2 : 1 << 20;
        s->words = realloc(s->words, s->cap * sizeof(*s->words));
        s->frames = realloc(s->frames, s->cap * sizeof(*s->frames));
        if (!s->words || !s->frames) {
            fprintf(stderr, "gpu_stream: out of memory\n");
            exit(2);
        }
    }
    s->words[s->n] = w;
    s->frames[s->n++] = frame;
}

/* a packet's words after its first */
static uint32_t after(uint32_t w) {
    uint32_t c = w >> 24, corners = c & 8 ? 4 : 3;

    switch (c >> 5) {
    case 1:
        return corners * (c & 4 ? 2 : 1) + (c & 16 ? corners - 1 : 0);
    case 2:
        return 2 + (c & 16 ? 1 : 0);
    case 3:
        return 1 + (c & 4 ? 1 : 0) + (c & 0x18 ? 0 : 1);
    case 4:
        return 3;
    case 5:
    case 6:
        return 2;
    default:
        return c == 2 ? 2 : 0;
    }
}

static void word(Log *log, uint32_t w, uint32_t frame) {
    if (log->left == 0 && !log->polyline) {
        uint32_t c = w >> 24;

        if (c == 0 && !log->drawn) {
            return; /* (ResetGraph's; between the packets they are compared) */
        }
        log->left = after(w) + 1;
        log->have = 0;
        log->to = c == 1 || c >> 5 == 5 ? UPLOADED : DRAWN; /* (with the texture cache's clearing) */
        log->polyline = c >> 5 == 2 && (c & 8);
        log->drawn |= log->to == DRAWN;
    }
    put(&log->s[log->to], w, frame);
    if (log->have < 16) {
        log->packet[log->have++] = w;
    }
    if (log->left) {
        log->left--;
    }
    if (log->polyline && log->left == 0 && (w & 0xF000F000) == 0x50005000) {
        log->polyline = 0;
    }
    if (log->left == 0 && log->have == 3 && log->packet[0] >> 29 == 5) {
        uint32_t width = (((log->packet[2] & 0xFFFF) - 1) & 0x3FF) + 1;
        uint32_t height = (((log->packet[2] >> 16) - 1) & 0x1FF) + 1;

        log->left = (width * height + 1) / 2;
        log->have = 16;
    }
}

/* the recording's next frame added to the streams; 0: there is none */
static int next_frame(Log *log) {
    uint32_t head;

    if (log->frame + 1 > log->last) {
        return 0;
    }
    while (fread(&head, 4, 1, log->f) == 1) {
        uint32_t kind = head >> 24, n = head & 0xFFFFFF, i;

        if (n > log->cap) {
            log->cap = n;
            log->buf = realloc(log->buf, log->cap * 4);
        }
        if (n && (!log->buf || fread(log->buf, 4, n, log->f) != n)) {
            fprintf(stderr, "gpu_stream: a recording ends in a record\n");
            exit(2);
        }
        for (i = 0; kind == 0 && log->frame + 1 >= log->first && i < n; i++) {
            word(log, log->buf[i], log->frame + 1);
        }
        if (kind == 3 && n) {
            log->frame = log->buf[0];
            return 1;
        }
    }
    return 0;
}

static Log *start(const char *path, const char *frames) {
    Log *log = calloc(1, sizeof(*log));

    if (!log || !(log->f = fopen(path, "rb"))) {
        perror(path);
        exit(2);
    }
    log->last = ~0u;
    if (sscanf(frames, "%u-%u", &log->first, &log->last) < 1) {
        fprintf(stderr, "gpu_stream: %s: FRAME or FIRST-LAST\n", frames);
        exit(2);
    }
    return log;
}

static void drop(Stream *s, size_t n) {
    memmove(s->words, s->words + n, (s->n - n) * sizeof(*s->words));
    memmove(s->frames, s->frames + n, (s->n - n) * sizeof(*s->frames));
    s->n -= n;
}

int main(int argc, char **argv) {
    static const char *const NAMES[STREAMS] = { "drawn", "uploaded" };
    size_t equal[STREAMS] = { 0, 0 };
    int found[STREAMS] = { 0, 0 }, differs[STREAMS] = { 0, 0 };
    Log *a, *b;
    int i, more = 1, bad = 0;

    if (argc != 5) {
        fprintf(stderr, "usage: gpu_stream LOG FIRST[-LAST] OTHER FIRST[-LAST]\n");
        return 2;
    }
    a = start(argv[1], argv[2]);
    b = start(argv[3], argv[4]);
    while (more) {
        int ended;

        ended = !next_frame(a);
        ended += !next_frame(b);
        more = ended < 2;
        for (i = 0; i < STREAMS; i++) {
            Stream *s = &a->s[i], *t = &b->s[i];
            size_t k = 0;

            if (differs[i]) {
                continue;
            }
            if (!found[i]) {
                size_t skip = 0;

                if (s->n < SAME) {
                    continue;
                }
                while (skip + SAME <= t->n && memcmp(s->words, t->words + skip, SAME * 4) != 0) {
                    skip++;
                }
                if (skip + SAME > t->n) {
                    continue;
                }
                found[i] = 1;
                drop(t, skip);
            }
            while (k < s->n && k < t->n && s->words[k] == t->words[k]) {
                k++;
            }
            equal[i] += k;
            drop(s, k);
            drop(t, k);
            differs[i] = s->n && t->n;
        }
    }
    for (i = 0; i < STREAMS; i++) {
        const Stream *s = &a->s[i], *t = &b->s[i];

        printf("%s: %zu words equal", NAMES[i], equal[i]);
        if (!found[i]) {
            printf("; no start of %zu and %zu words found", s->n, t->n);
            bad |= i == DRAWN || s->n || t->n;
        } else if (differs[i]) {
            bad = 1;
            printf("; then 0x%x in frame %u, the other's 0x%x in frame %u", s->words[0], s->frames[0], t->words[0],
                   t->frames[0]);
        } else if (s->n) {
            bad = 1;
            printf("; then %zu that the other hasn't, from frame %u on", s->n, s->frames[0]);
        }
        printf("\n");
    }
    return bad;
}
