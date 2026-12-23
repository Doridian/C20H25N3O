/* C20H25N3O: the pictures of a run, from a recording of what its GPU was fed
 * (tools/src/psx_run.c's $PSX_RUN_GPULOG for an emulator's, --gpulog for the
 * port's: the same format), for port/tools/port_check.py.
 *
 *   gpu_pictures LOG
 *       each frame's picture as the display shows it at the frame's end:
 *       "FRAME WIDTH HEIGHT HASH SIGNATURE"; hash 0: the display is off, or
 *       all of it black.  The signature is the picture in 6 by 4 fields, each
 *       its mean brightness (two hex digits): near for near pictures.
 *   gpu_pictures LOG OTHER PAIRS [DIR]
 *       PAIRS has lines "FRAME FRAME", a frame of each, neither going back.
 *       For each: "FRAME FRAME PIXELS WORST SUM": how many pixels differ, the
 *       largest difference of a colour (0 to 255), and the sum of all; -1
 *       pixels for pictures of two sizes.  With DIR the first ten pairs that
 *       differ are written there, FRAME.a.ppm and FRAME.b.ppm.
 *
 * The VRAM is the recording's own, so an emulator's picture is what its GPU
 * plugin drew.
 */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "../gpu.h"
#include "../gpu_soft.h"

#define NPIX (PSXGPU_VRAM_W * PSXGPU_VRAM_H)

typedef struct Log {
    const char *path;
    FILE *in;
    uint32_t *buf;
    size_t cap;
    PsxGpu gpu;
    PsxSoft soft; /* its VRAM is the recording's; only its display is used */
    uint32_t frame;
    int w, h;
    uint32_t *pic;
} Log;

static void bad(const Log *l, const char *what) {
    fprintf(stderr, "gpu_pictures: %s: %s\n", l->path, what);
    exit(2);
}

static void reset(Log *l) {
    PsxRenderer r = psxsoft_renderer(&l->soft);

    /* (nothing is drawn: the GPU's front end is only followed) */
    r.polygon = r.line = r.rect = NULL;
    r.fill = NULL, r.vram_write = NULL, r.vram_read = NULL, r.vram_copy = NULL;
    psxgpu_free(&l->gpu);
    psxgpu_init(&l->gpu, &r);
}

static Log *open_log(const char *path) {
    Log *l = calloc(1, sizeof *l);

    if (!l || !(l->pic = malloc(PSXGPU_DISPLAY_MAX_W * PSXGPU_DISPLAY_MAX_H * 4))) {
        fprintf(stderr, "gpu_pictures: out of memory\n");
        exit(2);
    }
    l->path = path;
    l->in = fopen(path, "rb");
    if (!l->in)
        bad(l, strerror(errno));
    psxsoft_init(&l->soft);
    reset(l);
    return l;
}

static int record(Log *l, uint32_t *n) {
    uint32_t head;

    if (fread(&head, 4, 1, l->in) != 1)
        return -1;
    *n = head & 0xFFFFFF;
    if (*n > l->cap) {
        l->cap = *n;
        l->buf = realloc(l->buf, l->cap * 4);
        if (!l->buf)
            bad(l, "out of memory");
    }
    if (*n && fread(l->buf, 4, *n, l->in) != *n)
        bad(l, "cut short");
    return (int) (head >> 24);
}

static void vram(Log *l) {
    uint32_t n, i, k;
    size_t pos = 0;

    if (record(l, &n) != 4)
        bad(l, "a VRAM record expected");
    for (i = 0; i + 2 <= n;) {
        uint32_t count = l->buf[i + 1];

        pos += l->buf[i];
        i += 2;
        if (pos + count > NPIX || i + (count + 1) / 2 > n)
            bad(l, "a bad VRAM record");
        for (k = 0; k < count; k++)
            l->soft.vram[pos++] = (uint16_t) (l->buf[i + k / 2] >> (16 * (k & 1)));
        i += (count + 1) / 2;
    }
}

/* the next frame's end; 0 when there is none */
static int next_frame(Log *l) {
    uint32_t n, i;

    for (;;) {
        switch (record(l, &n)) {
        case -1:
            return 0;
        case 0:
            psxgpu_gp0_words(&l->gpu, l->buf, n);
            break;
        case 1:
            psxgpu_gp1(&l->gpu, l->buf[0]);
            break;
        case 2:
            for (i = 0; i < n; i++)
                (void) psxgpu_read(&l->gpu);
            break;
        case 3:
            l->frame = l->buf[0];
            vram(l);
            psxsoft_display_rgba(&l->soft, l->pic, &l->w, &l->h);
            return 1;
        case 5: {
            uint32_t st[13];

            if (n != 13)
                bad(l, "a bad range");
            memcpy(st, l->buf, sizeof st);
            reset(l);
            for (i = 0; i < 6; i++)
                psxgpu_gp0(&l->gpu, (0xE1 + i) << 24 | (st[1 + i] & 0xFFFFFF));
            for (i = 0; i < 6; i++)
                psxgpu_gp1(&l->gpu, (3 + i) << 24 | (st[7 + i] & 0xFFFFFF));
            vram(l);
            break;
        }
        default:
            bad(l, "an unknown record");
        }
    }
}

static void list(Log *l) {
    while (next_frame(l)) {
        uint32_t h = 2166136261u, any = 0, sum[24] = { 0 }, count[24] = { 0 };
        int x, y, i;

        for (y = 0; y < l->h; y++) {
            for (x = 0; x < l->w; x++) {
                uint32_t p = l->pic[y * l->w + x] & 0xFFFFFF;

                i = y * 4 / l->h * 6 + x * 6 / l->w;
                any |= p;
                h = (h ^ p) * 16777619u;
                h ^= h >> 15;
                sum[i] += (p & 0xFF) + (p >> 8 & 0xFF) + (p >> 16);
                count[i] += 3;
            }
        }
        printf("%u %d %d %08x ", l->frame, l->w, l->h, any ? h | 1 : 0);
        for (i = 0; i < 24; i++)
            printf("%02x", count[i] ? sum[i] / count[i] : 0);
        printf("\n");
    }
}

static void ppm(const char *dir, const Log *l, uint32_t frame, char which) {
    char path[4096];
    FILE *f;
    int i;

    snprintf(path, sizeof path, "%s/%u.%c.ppm", dir, frame, which);
    f = fopen(path, "wb");
    if (!f)
        bad(l, path);
    fprintf(f, "P6\n%d %d\n255\n", l->w, l->h);
    for (i = 0; i < l->w * l->h; i++) {
        fputc((int) (l->pic[i] & 0xFF), f);
        fputc((int) (l->pic[i] >> 8 & 0xFF), f);
        fputc((int) (l->pic[i] >> 16 & 0xFF), f);
    }
    fclose(f);
}

static void compare(Log *a, Log *b, const char *pairs, const char *dir) {
    FILE *f = fopen(pairs, "r");
    unsigned fa, fb;
    int dumped = 0;

    if (!f) {
        fprintf(stderr, "gpu_pictures: %s: %s\n", pairs, strerror(errno));
        exit(2);
    }
    while (fscanf(f, "%u %u", &fa, &fb) == 2) {
        long pixels = 0, sum = 0;
        int worst = 0, i, k;

        while (a->frame < fa && next_frame(a)) {
        }
        while (b->frame < fb && next_frame(b)) {
        }
        if (a->frame != fa || b->frame != fb) {
            fprintf(stderr, "gpu_pictures: frames %u and %u aren't both there, in order\n", fa, fb);
            exit(2);
        }
        if (a->w != b->w || a->h != b->h) {
            pixels = -1;
        } else {
            for (i = 0; i < a->w * a->h; i++) {
                if ((a->pic[i] ^ b->pic[i]) & 0xFFFFFF) {
                    pixels++;
                    for (k = 0; k < 24; k += 8) {
                        int d = abs((int) (a->pic[i] >> k & 0xFF) - (int) (b->pic[i] >> k & 0xFF));

                        sum += d;
                        worst = d > worst ? d : worst;
                    }
                }
            }
        }
        printf("%u %u %ld %d %ld\n", fa, fb, pixels, worst, sum);
        if (pixels && dir && dumped++ < 10) {
            ppm(dir, a, fa, 'a');
            ppm(dir, b, fa, 'b');
        }
    }
    fclose(f);
}

int main(int argc, char **argv) {
    if (argc == 2)
        list(open_log(argv[1]));
    else if (argc == 4 || argc == 5)
        compare(open_log(argv[1]), open_log(argv[2]), argv[3], argc == 5 ? argv[4] : NULL);
    else {
        fprintf(stderr, "usage: gpu_pictures LOG [OTHER PAIRS [DIR]]\n");
        return 2;
    }
    return 0;
}
