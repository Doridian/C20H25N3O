/* C20H25N3O: whether two recordings fed their GPUs the same commands (the
 * format of gpu_pictures.c), for port/tools/state_check.py.
 *
 *   gpu_stream LOG FRAME OTHER FRAME
 *
 * What is drawn and what is uploaded are two streams, as an interrupt draws
 * the loading screen between the uploads, and where depends on time.  OTHER
 * may have more, before (another program's last list, in the same frame) and
 * after.  Prints how much was compared, and where the first difference is; 1
 * for one.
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

        log->left = after(w) + 1;
        log->have = 0;
        log->to = c == 1 || c >> 5 == 5 ? UPLOADED : DRAWN; /* (with the texture cache's clearing) */
        log->polyline = c >> 5 == 2 && (c & 8);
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

static void load(Log *log, const char *path, uint32_t first) {
    FILE *f = fopen(path, "rb");
    uint32_t head, frame = 0, *buf = NULL;
    size_t cap = 0;

    if (!f) {
        perror(path);
        exit(2);
    }
    while (fread(&head, 4, 1, f) == 1) {
        uint32_t kind = head >> 24, n = head & 0xFFFFFF, i;

        if (n > cap) {
            cap = n;
            buf = realloc(buf, cap * 4);
        }
        if (n && (!buf || fread(buf, 4, n, f) != n)) {
            fprintf(stderr, "gpu_stream: %s ends in a record\n", path);
            exit(2);
        }
        if (kind == 3 && n) {
            frame = buf[0];
        }
        for (i = 0; kind == 0 && frame + 1 >= first && i < n; i++) {
            word(log, buf[i], frame + 1);
        }
    }
    free(buf);
    fclose(f);
}

int main(int argc, char **argv) {
    static const char *const NAMES[STREAMS] = { "drawn", "uploaded" };
    static Log a, b;
    int i, bad = 0;

    if (argc != 5) {
        fprintf(stderr, "usage: gpu_stream LOG FRAME OTHER FRAME\n");
        return 2;
    }
    load(&a, argv[1], (uint32_t) strtoul(argv[2], NULL, 10));
    load(&b, argv[3], (uint32_t) strtoul(argv[4], NULL, 10));
    for (i = 0; i < STREAMS; i++) {
        Stream *s = &a.s[i], *t = &b.s[i];
        size_t skip = 0, k = 0;

        if (s->n < SAME) {
            printf("%s: %zu words only\n", NAMES[i], s->n);
            bad = 1;
            continue;
        }
        while (skip + SAME <= t->n && memcmp(s->words, t->words + skip, SAME * 4) != 0) {
            skip++;
        }
        while (k < s->n && skip + k < t->n && s->words[k] == t->words[skip + k]) {
            k++;
        }
        printf("%s: %zu words, %zu equal", NAMES[i], s->n, k);
        if (k < s->n) {
            bad = 1;
            printf("; then 0x%x in frame %u", s->words[k], s->frames[k]);
            if (skip + k < t->n) {
                printf(", the other's 0x%x in frame %u", t->words[skip + k], t->frames[skip + k]);
            }
        }
        printf("\n");
    }
    return bad;
}
