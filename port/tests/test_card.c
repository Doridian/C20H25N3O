/* C20H25N3O: LIBCARD and the cards' files (psyq/libcard.c, bu.c) without the
   game, as N2O uses them: polled events, _card_info and _card_load, a file
   made, written, read back from its middle, a card formatted; at once, and
   with --card-timing in the console's vertical blanks. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libcard.h"
#include "psyq_more.h"
#include "port.h"

static u8 image[2][1024 * 128];
static int present[2];
static int flushed;

uint8_t *port_card_image(int slot) { return present[slot] ? image[slot] : NULL; }
void port_card_flush(int slot) { (void) slot; flushed++; }

static int failed;
#define CHECK(x) ((x) ? (void) 0 : (void) (failed++, printf("line %d: %s\n", __LINE__, #x)))

static s32 ev[2][4]; /* the software's, the hardware's: done, error, no card, new */

/* the event an operation ended in (0-3; -1: none), and the others seen */
static int ended(int hw) {
    int i, r = -1;

    for (i = 0; i < 4; i++) {
        if (TestEvent(ev[hw][i])) {
            CHECK(r < 0);
            r = i;
        }
    }
    return r;
}

/* _card_info's and _card_load's: the software's event, and the hardware's
   that the "bu" device made it of */
static int both(void) {
    int r = ended(0);

    CHECK(ended(1) == r);
    return r;
}

static s32 handled;
static s32 handler(u32 desc) {
    handled = (s32) desc;
    return 0;
}

static void all(int timing) {
    static const s32 specs[4] = { EvSpIOE, EvSpERROR, EvSpTIMOUT, EvSpNEW };
    u8 a[256], b[256];
    u32 at;
    s32 fd;
    int i;

    port_card_timing = timing;
    memset(image, 0, sizeof(image));
    present[0] = 1;
    present[1] = 0;
    port_card_changed(0);
    for (i = 0; i < 4; i++) {
        ev[0][i] = OpenEvent(SwCARD, specs[i], EvMdNOINTR, NULL);
        ev[1][i] = OpenEvent(HwCARD, specs[i], EvMdNOINTR, NULL);
        EnableEvent(ev[0][i]);
        EnableEvent(ev[1][i]);
    }
    for (i = 0; i < 256; i++) {
        a[i] = (u8) (i * 7);
    }

    /* a card not formatted, new until it is written to */
    _card_info(0x10);
    CHECK(both() == 2);
    _card_info(0);
    CHECK(both() == 3);
    _card_clear(0);
    CHECK(ended(1) == 0);
    _card_info(0);
    CHECK(both() == 0);
    _card_load(0);
    CHECK(both() == 3);
    CHECK(format("bu10:") == 0);
    CHECK(format("cd00:") == 0);
    _card_wait(0);
    CHECK(format("bu00:") == 1);
    _card_wait(0);
    CHECK(image[0][0] == 'M' && image[0][1] == 'C' && image[0][127] == ('M' ^ 'C') && image[0][128] == 0xA0);
    for (i = 0; i < 4; i++) {
        TestEvent(ev[1][i]); /* (format()'s own) */
    }
    _card_load(0);
    CHECK(both() == 0);

    /* frames */
    at = port_vblanks;
    _card_write(0, 100, a);
    CHECK(ended(1) == 0);
    _card_read(0, 100, b);
    CHECK(ended(1) == 0 && memcmp(a, b, 128) == 0);
    CHECK(port_vblanks - at == (timing ? 2 : 0));
    _card_read(0, 1024, b);
    CHECK(ended(1) == 1);

    /* a file of two blocks */
    CHECK(open("bu00:N2OTEST", FREAD) == -1);
    fd = open("bu00:N2OTEST", FCREAT | 2 << 16);
    CHECK(fd >= 0);
    CHECK(open("bu00:N2OTEST", FCREAT | 2 << 16) == -1);
    close(fd);
    fd = open("bu00:N2OTEST", FWRITE);
    CHECK(lseek(fd, 0x2000 - 128, 0) == 0x2000 - 128);
    flushed = 0;
    CHECK(write(fd, a, 256) == 256 && flushed == 1);
    CHECK(lseek(fd, -256, 1) == 0x2000 - 128);
    CHECK(lseek(fd, 0, 7) == -1);
    close(fd);
    CHECK(lseek(fd, 0, 0) == -1);
    fd = open("bu00:N2OTEST", FREAD);
    memset(b, 0, 256);
    CHECK(lseek(fd, 0x2000, 0) == 0x2000 && read(fd, b, 128) == 128 && memcmp(b, a + 128, 128) == 0);
    CHECK(lseek(fd, 0x3F80, 0) == 0x3F80 && read(fd, b, 256) == 128); /* (its end) */
    CHECK(lseek(fd, 0x5000, 0) == 0x5000 && read(fd, b, 128) == -1);
    CHECK(read(fd, b, 100) == -1);
    close(fd);
    CHECK(open("bu00:BIG", FCREAT | 14 << 16) == -1);
    fd = open("bu00:BIG", FCREAT | 13 << 16);
    CHECK(fd >= 0);
    port_card_changed(0); /* another card: the file is closed */
    CHECK(close(fd) == -1);

    for (i = 0; i < 4; i++) {
        CloseEvent(ev[0][i]);
        CloseEvent(ev[1][i]);
    }
    /* a handler gets the event's class (N2O's track-end one looks at it) */
    i = OpenEvent(0xF0000003, 0x40, EvMdINTR, (s32 (*)(void)) handler);
    handled = 0;
    DeliverEvent(0xF0000003, 0x40);
    CHECK(handled == 0);
    EnableEvent(i);
    DeliverEvent(0xF0000003, 0x20);
    CHECK(handled == 0);
    DeliverEvent(0xF0000003, 0x40);
    CHECK((handled & 0xFF) == 3 && !TestEvent(i));
    CloseEvent(i);
}

int main(void) {
    all(0);
    all(1);
    printf(failed ? "%d failed\n" : "ok\n", failed);
    return failed != 0;
}
