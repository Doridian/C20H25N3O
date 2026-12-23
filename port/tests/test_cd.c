/* C20H25N3O: LIBCD's drive (psyq/libcd.c) on a made-up disc of a data track
   and three of music: a track played with its end (CdlModeAP, and the event
   N2O waits for), where it is (CdlGetlocP), its reports (CdlModeRept), the
   table of contents, a track paused and gone on with as N2O does. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq_more.h"
#include "port.h"

/* first sector (the pregap's), start, end */
static const uint32_t tracks[5][3] = {
    { 0 }, { 150, 150, 1000 }, { 1000, 1150, 1450 }, { 1450, 1600, 1900 }, { 1900, 2050, 2200 }
};

int port_disc_tracks(void) { return 4; }
uint32_t port_disc_track_start(int t) { return t >= 1 && t <= 4 ? tracks[t][1] : 0; }
uint32_t port_disc_track_end(int t) { return t >= 1 && t <= 4 ? tracks[t][2] : 0; }
int port_disc_track_audio(int t) { return t > 1; }
int port_disc_find(const char *n, uint32_t *l, uint32_t *s) { (void) n; (void) l; (void) s; return 0; }

/* a track's sectors are its number * 0x100, the pregaps' and the data's 0 */
int port_disc_read_raw(uint32_t lba, void *buf, uint32_t n) {
    int16_t *p = buf;
    int t, i;

    memset(buf, 0, (size_t) n * 2352);
    for (t = 2; t <= 4; t++) {
        for (i = 0; i < 1176 && lba >= tracks[t][1] && lba < tracks[t][2]; i++) {
            p[i] = (int16_t) (i & 1 ? -t * 0x200 : t * 0x100);
        }
    }
    return lba >= 150 && lba + n <= 2200;
}

int port_disc_read(uint32_t lba, void *buf, uint32_t n) { return port_disc_read_raw(lba, buf, n); }

/* one 60th of a second of the drive, with its sound */
static int16_t heard[2];
static int loud;
void port_vsync_hooks(void) {
    uint32_t left = 735;

    while (left) {
        uint32_t n = port_cdrom_until();
        uint32_t i;

        n = n < left ? n : left;
        port_cdrom_feed(n);
        for (i = 0; i < n; i++) {
            port_cdrom_audio(NULL, heard);
            loud += heard[0] != 0;
        }
        port_cdrom_advance(n);
        left -= n;
    }
}

static int failed;
#define CHECK(x) ((x) ? (void) 0 : (void) (failed++, printf("line %d: %s\n", __LINE__, #x)))

static int ends;
static s32 track_end(u32 desc) {
    ends += (desc & 0xFF) == 3; /* (N2O's func_8004CB54) */
    return 0;
}

static u8 told[64][8];
static int ntold, data_ends;
static void ready(u8 intr, u8 *result) {
    if (intr == CdlDataReady && ntold < 64) {
        memcpy(told[ntold++], result, 8);
    }
    data_ends += intr == CdlDataEnd;
}

static u32 at(const u8 *p) {
    return (u32) ((btoi(p[0]) * 60 + btoi(p[1])) * 75 + btoi(p[2]));
}

int main(void) {
    CdlLOC toc[5], pos;
    u8 mode = CdlModeDA | CdlModeAP, r[8];
    s32 e;
    int i;

    memset(toc, 0xEE, sizeof(toc)); /* (the sectors are CdGetToc()'s too) */
    CHECK(CdInit() == 1 && CdDiskReady(1) == CdlComplete);
    CHECK(CdGetToc(toc) == 4);
    /* (whole seconds: 1150 is 15:25, so 15:00) */
    CHECK(at((u8 *) &toc[2]) == 1125 && at((u8 *) &toc[3]) == 1575 && at((u8 *) &toc[0]) == 2175);
    CHECK(CdControlB(CdlGetTN, NULL, r) == 1 && r[1] == 1 && r[2] == 4);
    r[3] = 3;
    CHECK(CdControlB(CdlGetTD, &r[3], r) == 1 && r[1] == 0 && r[2] == 0x21);

    /* a track from its toc's place, in the one before's pregap, to its end */
    CdControlB(CdlSetmode, &mode, NULL);
    e = OpenEvent(0xF0000003, 0x40, EvMdINTR, (s32 (*)(void)) track_end);
    EnableEvent(e);
    CHECK(CdControl(CdlPlay, (u8 *) &toc[2], NULL) == 1);
    CdControlB(CdlGetlocP, NULL, r);
    CHECK(r[0] == 0x02 && r[1] == 0 && at(r + 5) == 1125);
    VSync(0);
    VSync(0);
    CdControlB(CdlNop, NULL, r);
    CHECK((r[0] & CdlStatPlay) && loud == 0);
    for (i = 0; i < 60; i++) {
        VSync(0);
    }
    CHECK(loud > 0 && heard[0] == 0x200 && heard[1] == -0x400);
    CdControlB(CdlGetlocP, NULL, r);
    CHECK(r[0] == 0x02 && r[1] == 1 && at(r + 5) == 1150 + at(r + 2) && at(r + 5) > 1195 && at(r + 5) < 1205);

    /* paused, and on from there */
    pos.minute = r[5];
    pos.second = r[6];
    pos.sector = r[7];
    CdControlB(CdlPause, NULL, NULL);
    loud = 0;
    for (i = 0; i < 30; i++) {
        VSync(0);
    }
    CHECK(ends == 0 && heard[0] == 0 && loud < 1200);
    CHECK(CdSync(0, r) == CdlComplete && (r[0] & CdlStatPlay) == 0);
    CdControl(CdlPlay, (u8 *) &pos, NULL);
    for (i = 0; i < 230 && ends == 0; i++) {
        VSync(0);
    }
    CHECK(ends == 1 && i > 190 && i < 215); /* 250 sectors: 200 blanks */
    CdControlB(CdlNop, NULL, r);
    CHECK((r[0] & CdlStatPlay) == 0);
    for (i = 0; i < 30; i++) {
        VSync(0);
    }
    CHECK(ends == 1 && heard[0] == 0);
    CloseEvent(e);

    /* without CdlModeAP it goes on into the next, and ends with the disc */
    mode = CdlModeDA | CdlModeRept;
    CdReadyCallback(ready);
    CdControlB(CdlSetmode, &mode, NULL);
    CdIntToPos(1890 - 150, &pos);
    CdControl(CdlPlay, (u8 *) &pos, NULL);
    for (i = 0; i < 300 && data_ends == 0; i++) {
        VSync(0);
    }
    CHECK(data_ends == 1 && ntold == 33); /* 25:15 to 29:24: sectors 0, 10, ... 70 of each second */
    CHECK(told[0][1] == 0x03 && told[0][2] == 1 && told[1][1] == 0x04 && told[1][2] == 0); /* (its pregap) */
    for (i = 0; i < ntold; i++) {
        u8 msf[3] = { told[i][3], (u8) (told[i][4] & 0x7F), told[i][5] };
        int inside = told[i][4] >> 7, t = btoi(told[i][1]);
        int peak = told[i][6] | (told[i][7] & 0x7F) << 8, right = told[i][7] >> 7;

        CHECK((msf[2] & 0x0F) == 0 || inside);
        CHECK(told[i][2] == 0 || inside || at(msf) >= tracks[t][1]);
        CHECK(told[i][2] == 0 ? peak == 0 : peak == t * (right ? 0x200 : 0x100));
        CHECK(i == 0 || right != told[i - 1][7] >> 7);
    }
    printf(failed ? "%d failed\n" : "ok\n", failed);
    return failed != 0;
}
