/* C20H25N3O: the player's disc image (a .cue and its .bin files, one a track
   or one for all), read as the PlayStation's CD drive would: sectors by their
   absolute position (150 = 00:02:00, the first track's start), the data
   track's ISO 9660 tree for files by name (CdSearchFile's,
   port/psyq/libcd.c), SYSTEM.CNF for the executable's name, which says the
   version.  A zip is unpacked first, once, into the user's cache directory
   (zip.c).  Each track's sha1 is checked against the original discs'
   (n2o.<v>.sha1, through the build's gen/disc_sums.h).  Nothing of the disc
   is in the port: the player gives it. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

#include "disc_sums.h"
#include "host.h"
#include "port.h"
#include "sha1.h"
#include "web.h"

#define RAW 2352
#define MAX_TRACKS 99

typedef struct Track {
    FILE *f;         /* its .bin */
    int web;         /* or the page's file (web.c) */
    long pre;        /* its first sector in the .bin (INDEX 00, else 01), in bytes */
    long base;       /* its INDEX 01 in the .bin, in bytes */
    uint32_t first;  /* the absolute sector at pre */
    uint32_t start;  /* its INDEX 01, an absolute sector */
    uint32_t count;  /* sectors from INDEX 01 to the next track's first, or the .bin's end */
    int audio;
    int mode1;       /* MODE1/2352 (data at 16), else MODE2/2352 (form 1: at 24) */
} Track;

static Track tracks[MAX_TRACKS + 1];
static int ntracks;
static char exe_name[32];
static char version[4];
static char disc_err[2400]; /* why the image was refused, for the player */
static char *opened;        /* the .cue opened */

#define NEEDS "the disc's image: its .cue and .bin files, or the zip they come in"

static uint32_t msf(const char *s) {
    unsigned m = 0, sec = 0, f = 0;

    sscanf(s, "%u:%u:%u", &m, &sec, &f);
    return (m * 60 + sec) * 75 + f;
}

static long file_size(FILE *f) {
    long n;

    fseek(f, 0, SEEK_END);
    n = ftell(f);
    fseek(f, 0, SEEK_SET);
    return n;
}

/* a .bin: its size in sectors, -1 if it can't be opened */
static long bin_open(Track *tr, const char *path) {
#ifdef PORT_WEB
    double size;

    tr->web = host_web_file_open(path, &size);
    if (tr->web) {
        return (long) (size / RAW);
    }
#endif
    tr->f = fopen(path, "rb");
    return tr->f ? file_size(tr->f) / RAW : -1;
}

static int bin_read(const Track *tr, long off, void *buf, size_t n) {
#ifdef PORT_WEB
    if (tr->web) {
        return host_web_file_read(tr->web, off, buf, (int) n);
    }
#endif
    return tr->f && fseek(tr->f, off, SEEK_SET) == 0 && fread(buf, 1, n, tr->f) == n;
}

/* a .cue: each FILE its .bin (relative to the .cue), each TRACK's INDEX 01;
   with one .bin per track (Redump's), each track starts where the ones
   before it end, pregaps (INDEX 00) included; with one for several, a
   track ends where the next one's pregap begins */
static int load_cue(const char *path) {
    FILE *cue = fopen(path, "r");
    char line[1024];
    char dir[1024];
    const char *slash;
    Track cur = { 0 };
    int have = 0;
    long cur_sectors = 0;
    uint32_t file_start = 150; /* the current .bin's first sector */
    int t = 0;

    if (!cue) {
        return 0;
    }
    slash = strrchr(path, '/');
#ifdef _WIN32
    if (strrchr(path, '\\') > slash) {
        slash = strrchr(path, '\\');
    }
#endif
    snprintf(dir, sizeof(dir), "%.*s", slash ? (int) (slash - path + 1) : 0, path);
    while (fgets(line, sizeof(line), cue)) {
        char *p = line;

        while (isspace((unsigned char) *p)) {
            p++;
        }
        if (strncmp(p, "FILE", 4) == 0) {
            char *q = strchr(p, '"');
            char *e = q ? strchr(q + 1, '"') : NULL;
            char full[2048];

            if (!q || !e) {
                snprintf(disc_err, sizeof(disc_err), "%s isn't a disc's .cue (a FILE line without a quoted name)", path);
                break;
            }
            *e = '\0';
            if (have) {
                file_start += (uint32_t) cur_sectors;
            }
            snprintf(full, sizeof(full), "%s%s", dir, q + 1);
            cur_sectors = bin_open(&cur, full);
            if (cur_sectors < 0) {
                snprintf(disc_err, sizeof(disc_err), "%s belongs to the .cue, and can't be opened: keep the .cue and its .bin together, with their names", full);
                break;
            }
            have = 1;
        } else if (strncmp(p, "TRACK", 5) == 0) {
            t = atoi(p + 5);
            if (t < 1 || t > MAX_TRACKS || !have) {
                snprintf(disc_err, sizeof(disc_err), "%s isn't a disc's .cue (track %d)", path, t);
                break;
            }
            tracks[t] = cur;
            tracks[t].audio = strstr(p, "AUDIO") != NULL;
            tracks[t].mode1 = strstr(p, "MODE1") != NULL;
            if (t > ntracks) {
                ntracks = t;
            }
        } else if ((strncmp(p, "INDEX 00", 8) == 0 || strncmp(p, "INDEX 01", 8) == 0) && t > 0) {
            uint32_t idx = msf(p + 9);
            Track *tr = &tracks[t];

            if (tr->first == 0) {
                Track *prev = t > 1 ? &tracks[t - 1] : NULL;

                tr->pre = (long) idx * RAW;
                tr->first = file_start + idx;
                if (prev && prev->f == tr->f && prev->web == tr->web && prev->start < tr->first) {
                    prev->count = tr->first - prev->start;
                }
            }
            if (p[7] == '1') {
                tr->base = (long) idx * RAW;
                tr->start = file_start + idx;
                tr->count = idx < (uint32_t) cur_sectors ? (uint32_t) cur_sectors - idx : 0;
            }
        }
    }
    fclose(cue);
    if (*disc_err) {
        return 0;
    }
    if (ntracks == 0) {
        snprintf(disc_err, sizeof(disc_err), "%s isn't a disc's .cue", path);
    }
    return ntracks > 0;
}

/* sector `lba` (absolute), raw: the track it is in */
static Track *track_of(uint32_t lba, long *off) {
    int t;

    for (t = 1; t <= ntracks; t++) {
        Track *tr = &tracks[t];

        if (tr->count && lba >= tr->first && lba < tr->start + tr->count) {
            *off = tr->pre + (long) (lba - tr->first) * RAW;
            return tr;
        }
    }
    return NULL;
}

int port_disc_read_raw(uint32_t lba, void *buf, uint32_t n) {
    uint8_t *dst = buf;
    uint32_t i;

    for (i = 0; i < n; i++) {
        long off;
        Track *tr;

        tr = track_of(lba + i, &off);
        if (!tr || !bin_read(tr, off, dst, RAW)) {
            return 0;
        }
        dst += RAW;
    }
    return 1;
}

int port_disc_read(uint32_t lba, void *buf, uint32_t n) {
    uint8_t raw[RAW];
    uint8_t *dst = buf;
    uint32_t i;

    for (i = 0; i < n; i++) {
        long off;
        Track *tr = track_of(lba + i, &off);

        if (!tr || tr->audio || !port_disc_read_raw(lba + i, raw, 1)) {
            return 0;
        }
        memcpy(dst, raw + (tr->mode1 ? 16 : 24), 2048);
        dst += 2048;
    }
    return 1;
}

int port_disc_tracks(void) {
    return ntracks;
}

uint32_t port_disc_track_start(int track) {
    return track >= 1 && track <= ntracks ? tracks[track].start : 0;
}

uint32_t port_disc_track_end(int track) {
    return track >= 1 && track <= ntracks ? tracks[track].start + tracks[track].count : 0;
}

int port_disc_track_audio(int track) {
    return track >= 1 && track <= ntracks && tracks[track].audio;
}

/* ---- ISO 9660 (the first track's) ---- */

static uint32_t le32(const uint8_t *p) {
    return p[0] | (p[1] << 8) | (p[2] << 16) | ((uint32_t) p[3] << 24);
}

/* the entry `name` (up to `len` characters, ";1" or not, any case) in the
   directory at `extent` of `size` bytes */
static int dir_find(uint32_t extent, uint32_t size, const char *name, size_t len, uint32_t *out_extent,
                    uint32_t *out_size) {
    uint8_t sec[2048];
    uint32_t s;

    for (s = 0; s < (size + 2047) / 2048; s++) {
        uint32_t o = 0;

        if (!port_disc_read(tracks[1].start + extent + s, sec, 1)) {
            return 0;
        }
        while (o < 2048 && sec[o] != 0) {
            const uint8_t *r = &sec[o];
            size_t nl = r[32];
            const char *n = (const char *) &r[33];
            int same;

            /* "FOO.BIN;1" against "FOO.BIN" too */
            if (memchr(name, ';', len) == NULL) {
                const char *semi = memchr(n, ';', nl);

                if (semi) {
                    nl = (size_t) (semi - n);
                }
            }
            same = nl == len && strncasecmp(n, name, len) == 0;
            if (same) {
                *out_extent = le32(&r[2]);
                *out_size = le32(&r[10]);
                return 1;
            }
            o += r[0];
        }
    }
    return 0;
}

int port_disc_find(const char *name, uint32_t *lba, uint32_t *size) {
    uint8_t pvd[2048];
    uint32_t extent;
    uint32_t sz;
    const char *p = name;

    if (!port_disc_read(tracks[1].start + 16, pvd, 1) || memcmp(pvd + 1, "CD001", 5) != 0) {
        return 0;
    }
    extent = le32(&pvd[156 + 2]);
    sz = le32(&pvd[156 + 10]);
    if (strncmp(p, "cdrom:", 6) == 0) {
        p += 6;
    }
    while (*p) {
        const char *e;

        while (*p == '\\' || *p == '/') {
            p++;
        }
        e = p;
        while (*e && *e != '\\' && *e != '/') {
            e++;
        }
        if (e == p) {
            break;
        }
        if (!dir_find(extent, sz, p, (size_t) (e - p), &extent, &sz)) {
            return 0;
        }
        p = e;
    }
    *lba = tracks[1].start + extent;
    *size = sz;
    return 1;
}

/* the whole of a file, malloc'd; NULL if it isn't there */
uint8_t *host_disc_load(const char *name, uint32_t *size) {
    uint32_t lba;
    uint8_t *buf;

    if (!port_disc_find(name, &lba, size)) {
        return NULL;
    }
    buf = malloc(((*size + 2047) & ~2047u) + 1);
    if (!buf || !port_disc_read(lba, buf, (*size + 2047) / 2048)) {
        free(buf);
        return NULL;
    }
    return buf;
}

const char *port_disc_exe_name(void) {
    return exe_name;
}

const char *port_disc_version(void) {
    return version;
}

/* the image's files closed, nothing open */
static void disc_close(void) {
    int t;

    for (t = 0; t <= MAX_TRACKS; t++) {
        /* (a .bin shared by several tracks closed once) */
        if (tracks[t].f) {
            int u;

            fclose(tracks[t].f);
            for (u = t + 1; u <= MAX_TRACKS; u++) {
                if (tracks[u].f == tracks[t].f) {
                    tracks[u].f = NULL;
                }
            }
        }
    }
    free(opened);
    opened = NULL;
    memset(tracks, 0, sizeof(tracks));
    ntracks = 0;
    exe_name[0] = version[0] = '\0';
}

/* the original discs (gen/disc_sums.h) */
static const struct {
    const char *version, *exe, *name;
    const char *const *sha1; /* each track's */
} discs[] = {
    { "us", "SLUS_006.37", "American (SLUS-00637)", disc_sums_us },
    { "eu", "SLES_008.09", "European (SLES-00809)", disc_sums_eu },
};
#define NTRACKS DISC_TRACKS
#define NDISCS (int) (sizeof(discs) / sizeof(discs[0]))

static int disc_index(const char *v) {
    int i;

    for (i = 0; i < NDISCS && strcmp(discs[i].version, v) != 0; i++) {
    }
    return i;
}

static const char *disc_name(const char *v) {
    int i = disc_index(v);

    return i < NDISCS ? discs[i].name : "?";
}

static int ends(const char *path, const char *ext) {
    size_t n = strlen(path), m = strlen(ext);

    return n > m && strcasecmp(path + n - m, ext) == 0;
}

static int wrong_version(const char *path, const char *v) {
    snprintf(disc_err, sizeof(disc_err),
             "%s is N2O's %s disc. This program is built for the %s one, and needs that disc", path,
             disc_name(v), disc_name(PORT_VERSION_NAME));
    return 0;
}

/* the image (its .cue), then SYSTEM.CNF's BOOT line: SLUS_006.37 is us,
   SLES_008.09 eu.  1 when it is N2O's disc of a version that can be played
   here; else 0, nothing kept open, and disc_err says why */
static int image_open(const char *path) {
    static const uint8_t sync[12] = { 0, 255, 255, 255, 255, 255, 255, 255, 255, 255, 255, 0 };
    uint8_t head[12] = { 0 };
    uint8_t *cnf;
    uint32_t size;
    const char *boot;
    int i;

    if (!load_cue(path)) {
        if (!*disc_err) {
            snprintf(disc_err, sizeof(disc_err), "can't open %s", path);
        }
        return 0;
    }
    if (bin_read(&tracks[1], tracks[1].base, head, 12) && memcmp(head, sync, 12) != 0) {
        char id[6] = "";

        if (bin_read(&tracks[1], 16 * 2048 + 1, id, 5) && strcmp(id, "CD001") == 0) {
            snprintf(disc_err, sizeof(disc_err),
                     "%s has the disc's files only (an .iso), without the sectors its sound and movies need. "
                     "This program needs %s", path, NEEDS);
        } else {
            snprintf(disc_err, sizeof(disc_err), "%s isn't a disc image this program reads. It needs %s", path, NEEDS);
        }
        return 0;
    }
    cnf = host_disc_load("SYSTEM.CNF;1", &size);
    if (!cnf) {
        snprintf(disc_err, sizeof(disc_err), "%s isn't a PlayStation game's disc, or isn't whole", path);
        return 0;
    }
    cnf[size] = '\0';
    boot = strstr((char *) cnf, "BOOT");
    if (boot) {
        const char *s = strchr(boot, '\\');
        const char *e = s ? strchr(s, ';') : NULL;

        if (s && e && e - s - 1 < (long) sizeof(exe_name)) {
            snprintf(exe_name, sizeof(exe_name), "%.*s", (int) (e - s - 1), s + 1);
        }
    }
    free(cnf);
    for (i = 0; i < NDISCS; i++) {
        if (strcmp(exe_name, discs[i].exe) == 0) {
            strcpy(version, discs[i].version);
        }
    }
    if (!*version) {
        snprintf(disc_err, sizeof(disc_err), "%s is another game's disc (%s), not N2O's", path,
                 *exe_name ? exe_name : "no executable named");
        return 0;
    }
    if (!host_plays(version)) {
        return wrong_version(path, version);
    }
    if (ntracks != NTRACKS) {
        snprintf(disc_err, sizeof(disc_err), "%s has %d of the disc's %d tracks (the others are its music)", path,
                 ntracks, NTRACKS);
        return 0;
    }
    opened = strdup(path);
    return 1;
}

static void hex(char out[41], const uint8_t sum[20]) {
    int i;

    for (i = 0; i < 20; i++) {
        snprintf(out + 2 * i, 3, "%02x", sum[i]);
    }
}

int host_disc_track_of(const char *v, const uint8_t sum[20]) {
    char h[41];
    int i = disc_index(v), t;

    hex(h, sum);
    for (t = 0; i < NDISCS && t < DISC_TRACKS; t++) {
        if (strcmp(h, discs[i].sha1[t]) == 0) {
            return t + 1;
        }
    }
    return 0;
}

static int changed(const char *path, int track, const uint8_t sum[20]) {
    char h[41];

    hex(h, sum);
    snprintf(disc_err, sizeof(disc_err),
             "%s isn't the original disc's image: it is damaged, or changed. Track %d's sha1 is %s, the %s disc's %s. "
             "(--any-disc plays it all the same)", path, track, h, disc_name(version),
             discs[disc_index(version)].sha1[track - 1]);
    return 0;
}

static int original(int track, const uint8_t sum[20]) {
    char h[41];

    hex(h, sum);
    return strcmp(h, discs[disc_index(version)].sha1[track - 1]) == 0;
}

#ifdef PORT_WEB
/* The tracks' sha1, which the page made when the player gave the image and
   keeps with it (web.c). */
static int image_check(const char *path) {
    uint8_t sum[20];
    int t;

    for (t = 1; t <= ntracks; t++) {
        if (!host_web_file_sum(tracks[t].web, sum)) {
            snprintf(disc_err, sizeof(disc_err), "%s wasn't checked: choose it again", path);
            return 0;
        }
        if (!original(t, sum)) {
            return changed(path, t, sum);
        }
    }
    return 1;
}
#else
/* a track's sha1: its sectors in its .bin, the pregap's too */
static int track_sum(const Track *tr, uint8_t sum[20]) {
    enum { STEP = 1024 * RAW };
    static uint8_t buf[STEP];
    size_t left = (size_t) (tr->start + tr->count - tr->first) * RAW;
    long off = tr->pre;
    Sha1 s;

    sha1_init(&s);
    while (left) {
        size_t n = left < STEP ? left : STEP;

        if (!bin_read(tr, off, buf, n)) {
            return 0;
        }
        sha1_add(&s, buf, n);
        off += (long) n;
        left -= n;
    }
    sha1_end(&s, sum);
    return 1;
}

/* The tracks' sha1.  An image found right is noted (its path, sizes and
   times) in disc-checked.txt in the cache directory, and not read whole
   again while they stay the same. */
static int image_check(const char *path) {
    char *list = host_path_in(host_cache_dir(), "disc-checked.txt");
    char line[2400], mine[2400] = "";
    char *full;
    uint8_t sum[20];
    long long size = 0, times = 0;
    FILE *f;
    int t;

#ifdef _WIN32
    full = _fullpath(NULL, path, 0);
#else
    full = realpath(path, NULL);
#endif
    for (t = 1; t <= ntracks; t++) {
        struct stat st;

        if (fstat(fileno(tracks[t].f), &st) == 0) {
            size += (long long) st.st_size;
            times = times * 31 + (long long) st.st_mtime;
        }
    }
    if (full) {
        snprintf(mine, sizeof(mine), "%s %lld %llx %s\n", version, size, (unsigned long long) times, full);
    }
    free(full);
    f = list ? fopen(list, "r") : NULL;
    if (f) {
        while (fgets(line, sizeof(line), f)) {
            if (*mine && strcmp(line, mine) == 0) {
                fclose(f);
                free(list);
                return 1;
            }
        }
        fclose(f);
    }
    port_log("checking %s\n", path);
    for (t = 1; t <= ntracks; t++) {
        if (!track_sum(&tracks[t], sum)) {
            snprintf(disc_err, sizeof(disc_err), "track %d of %s can't be read whole", t, path);
            free(list);
            return 0;
        }
        if (!original(t, sum)) {
            free(list);
            return changed(path, t, sum);
        }
    }
    if (list && *mine) {
        host_make_dirs(list);
        f = fopen(list, "a");
        if (f) {
            fputs(mine, f);
            fclose(f);
        }
    }
    free(list);
    return 1;
}
#endif

/* disc.<v>/<name> in the cache directory, malloc'd */
static char *cached(const char *v, const char *name) {
    char path[700];

    snprintf(path, sizeof(path), "disc.%s/%s", v, name);
    return host_path_in(host_cache_dir(), path);
}

/* a zip: its .cue and .bins unpacked into the cache directory's
   disc.<v>/, or the ones unpacked before (unpacked.txt there says of what
   zip, and that they are whole); the .cue's path, malloc'd, NULL: disc_err
   says why */
static char *zip_disc(const char *path) {
    HostZipFile *files = NULL;
    const char *cue = NULL, *v = NULL;
    char want[64], have[64], why[1200] = "";
    char *out = NULL, *note = NULL;
    uint32_t crc = 0;
    unsigned long long total = 0;
    FILE *f;
    int n, i, d;

    n = host_zip_list(path, &files, why, sizeof(why));
    if (n < 0) {
        snprintf(disc_err, sizeof(disc_err), "%s", why);
        return NULL;
    }
    for (i = 0; i < n; i++) {
        crc = crc * 31 + files[i].crc;
        total += files[i].size;
        if (ends(files[i].name, ".cue")) {
            cue = cue ? "" : files[i].name;
        }
    }
    if (!cue || !*cue) {
        snprintf(disc_err, sizeof(disc_err), "%s has %s .cue in it, so it isn't one disc's image", path,
                 cue ? "more than one" : "no");
        goto done;
    }
    snprintf(want, sizeof(want), "%08x %llu\n", crc, total);
    /* unpacked before? */
    for (d = 0; d < NDISCS; d++) {
        note = cached(discs[d].version, "unpacked.txt");
        f = note ? fopen(note, "r") : NULL;
        *have = '\0';
        if (f) {
            if (!fgets(have, sizeof(have), f)) {
                *have = '\0';
            }
            fclose(f);
        }
        free(note);
        note = NULL;
        if (strcmp(have, want) == 0) {
            out = cached(discs[d].version, cue);
            goto done;
        }
    }
    /* whose it is: the data track's CRC isn't known, so the .bins go to
       disc.new/ first, and move when the disc has been looked at */
    port_log("unpacking %s (%u MB)\n", path, (unsigned) (total >> 20));
    for (i = 0; i < n && !*disc_err; i++) {
        uint8_t sum[20];
        char *to = cached("new", files[i].name);

        if (!to) {
            snprintf(disc_err, sizeof(disc_err), "no directory to unpack %s in: unpack it, and give the .cue", path);
        } else {
            host_make_dirs(to);
            if (!host_zip_unpack(path, &files[i], to, sum, why, sizeof(why))) {
                snprintf(disc_err, sizeof(disc_err), "%s", why);
            }
        }
        free(to);
    }
    if (!*disc_err) {
        char *new_cue = cached("new", cue);

        if (image_open(new_cue)) {
            v = discs[disc_index(version)].version;
        } else if (strncmp(disc_err, new_cue, strlen(new_cue)) == 0) {
            snprintf(why, sizeof(why), "%.1100s", disc_err + strlen(new_cue));
            snprintf(disc_err, sizeof(disc_err), "%s%s", path, why);
        }
        disc_close();
        free(new_cue);
    }
    for (i = 0; i < n; i++) {
        char *from = cached("new", files[i].name), *to = v ? cached(v, files[i].name) : NULL;

        if (to) {
            if (i == 0) {
                host_make_dirs(to);
                note = cached(v, "unpacked.txt");
                remove(note);
            }
            remove(to);
        }
        if (from && (!to || rename(from, to) != 0)) {
            if (to && !*disc_err) {
                snprintf(disc_err, sizeof(disc_err), "can't write %s", to);
            }
            remove(from);
        }
        free(from);
        free(to);
    }
    if (!*disc_err && note) {
        f = fopen(note, "w");
        if (f) {
            fputs(want, f);
            fclose(f);
        }
        out = cached(v, cue);
    }
done:
    free(note);
    free(files);
    return out;
}

int host_disc_try(const char *path, int check) {
    int ok;

    disc_close();
    disc_err[0] = '\0';
    if (ends(path, ".zip")) {
        char *cue = zip_disc(path);

        ok = cue && image_open(cue) && (!check || image_check(cue));
        free(cue);
    } else if (ends(path, ".bin")) {
        snprintf(disc_err, sizeof(disc_err), "%s doesn't say where the disc's tracks are: give the .cue beside it", path);
        ok = 0;
    } else if (ends(path, ".7z") || ends(path, ".rar") || ends(path, ".chd") || ends(path, ".ecm") ||
               ends(path, ".pbp") || ends(path, ".cso")) {
        snprintf(disc_err, sizeof(disc_err), "%s is packed in a way this program can't read. It needs %s", path, NEEDS);
        ok = 0;
    } else {
        ok = image_open(path) && (!check || image_check(path));
    }
    if (!ok) {
        disc_close();
    }
    return ok;
}

const char *host_disc_error(void) {
    return disc_err;
}

const char *host_disc_path(void) {
    return opened;
}
