/* C20H25N3O: LIBTAP's buffers (psyq/libtap.c) as controllers fill them. */
#include <stdio.h>
#include <string.h>

#include "common.h"
#include "psyq/libtap.h"
#include "port.h"

static uint16_t buttons[2] = { 0xFFFF, 0xFFFF };
static int there[2] = { 1, 0 }, kind[2], motor[2];
static uint8_t sticks[4] = { 1, 2, 3, 4 };

uint16_t port_pad_buttons(int port) { return buttons[port]; }
int port_pad_present(int port) { return there[port]; }
int port_pad_analog(int port, uint8_t s[4]) { memcpy(s, sticks, 4); return kind[port]; }
void port_pad_motors(int port, int fast, int slow) { motor[port] = fast | slow << 8; }
void port_libtap_vblank(void);

static int failed;
#define CHECK(x) ((x) ? (void) 0 : (void) (failed++, printf("line %d: %s\n", __LINE__, #x)))

int main(void) {
    u8 a[0x22], b[0x22], on[7] = { 1, 0x73, 1 }, off[7] = { 0 };
    static const u8 zeros[0x22], digital[8] = { 0, 0x41, 0xF7, 0xBF };
    static const u8 dualshock[8] = { 0, 0x73, 0xF7, 0xBF, 1, 2, 3, 4 };

    memset(a, 0xEE, sizeof(a));
    memset(b, 0xEE, sizeof(b));
    InitTAP(a, sizeof(a), b, sizeof(b));
    CHECK(memcmp(a, zeros, sizeof(a)) == 0);
    port_libtap_vblank();
    CHECK(memcmp(a, zeros, sizeof(a)) == 0); /* (not started) */
    StartTAP();
    buttons[0] = (uint16_t) ~(1 << 3 | 1 << 14); /* START, CROSS */
    port_libtap_vblank();
    CHECK(memcmp(a, digital, 8) == 0 && b[0] == 0xFF && b[1] == 0);
    kind[0] = 0x73;
    port_libtap_vblank();
    CHECK(memcmp(a, dualshock, 8) == 0);
    SendTAP(on, 7, off, 7);
    port_libtap_vblank();
    CHECK(motor[0] == 1 && motor[1] == 0);
    on[2] = 0;
    port_libtap_vblank();
    CHECK(motor[0] == 0);
    on[2] = 1;
    on[1] = 0x33;
    port_libtap_vblank();
    CHECK(motor[0] == 0);
    on[1] = 0x73;
    port_libtap_vblank();
    CHECK(motor[0] == 1);
    there[0] = 0;
    port_libtap_vblank();
    CHECK(motor[0] == 0 && a[0] == 0xFF && a[1] == 0x73); /* (the rest as it was) */
    there[0] = there[1] = 1;
    port_libtap_vblank();
    CHECK(a[0] == 0 && b[0] == 0 && b[1] == 0x41 && motor[0] == 1);
    StopTAP();
    CHECK(motor[0] == 0);
    printf(failed ? "%d failed\n" : "ok\n", failed);
    return failed != 0;
}
