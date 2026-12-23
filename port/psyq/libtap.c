/* C20H25N3O: LIBTAP (the controllers) for the port, from the documented
   interface: InitTAP()'s two buffers, filled at each vertical blank
   (port_libtap_vblank) as the controller in each port answers, and
   SendTAP()'s, whose bytes it is sent then.

   A buffer's first byte is 0 when something answered, else 0xFF with the
   rest left as it was; the second the controller's kind and halfwords (0x41
   the digital pad, 0x73 a DualShock in its analog mode, 0x53 the analog
   joystick), then its two bytes of buttons, active low, and the sticks, RX
   RY LX LY.  A multitap (0x80 and four controllers' 8 bytes each) is never
   there: N2O reads only the kinds 4 and 7 of the buffer itself, so it has
   two players and no multitap.

   What N2O sends is the way of the first vibrating controllers: the first
   two bytes after the poll's, 0x40 to 0x7F and one with bit 0 set, turn the
   small motor on, anything else turns it off (psx-spx, "Rumble": the
   DualShock takes it too while its motors aren't mapped, which N2O never
   does). */
#include <string.h>

#include "common.h"
#include "psyq/libtap.h"
#include "port.h"

static struct {
    u8 *buf;
    s32 len;
    u8 *send;
    s32 send_len;
} taps[2];
static int started;

/* the first word of a buffer as the emulator's had it, when it changed (a0) */
static void timing_pad(int port, uint32_t word) {
    if (taps[port].buf != NULL && taps[port].len >= 4) {
        memcpy(taps[port].buf, &word, 4);
    }
}

static void timing_pad1(uint32_t a0, uint32_t a1) {
    (void) a1;
    timing_pad(0, a0);
}

static void timing_pad2(uint32_t a0, uint32_t a1) {
    (void) a1;
    timing_pad(1, a0);
}

void InitTAP(u8 *bufA, s32 lenA, u8 *bufB, s32 lenB) {
    s32 i;

    port_timing_set_callback(PORT_T_PAD + 0, timing_pad1);
    port_timing_set_callback(PORT_T_PAD + 1, timing_pad2);
    taps[0].buf = bufA;
    taps[0].len = lenA;
    taps[1].buf = bufB;
    taps[1].len = lenB;
    for (i = 0; i < 2; i++) {
        s32 k;

        taps[i].send = NULL;
        for (k = 0; k < taps[i].len; k++) {
            taps[i].buf[k] = 0;
        }
    }
}

void StartTAP(void) {
    started = 1;
}

void StopTAP(void) {
    started = 0;
    port_pad_motors(0, 0, 0);
    port_pad_motors(1, 0, 0);
}

void SendTAP(u8 *bufA, s32 lenA, u8 *bufB, s32 lenB) {
    taps[0].send = bufA;
    taps[0].send_len = lenA;
    taps[1].send = bufB;
    taps[1].send_len = lenB;
}

void port_libtap_vblank(void) {
    s32 i;

    if (!started || port_timing_following()) {
        return;
    }
    for (i = 0; i < 2; i++) {
        u8 *b = taps[i].buf;
        const u8 *s = taps[i].send;
        uint8_t sticks[4];
        u16 buttons;
        int kind, k;

        if (b == NULL || taps[i].len < 4) {
            continue;
        }
        if (!port_pad_present(i)) {
            b[0] = 0xFF;
            port_pad_motors(i, 0, 0);
            continue;
        }
        port_pad_motors(i, s != NULL && taps[i].send_len >= 3 && s[0] != 0 && (s[1] & 0xC0) == 0x40 && (s[2] & 1), 0);
        buttons = port_pad_buttons(i);
        kind = port_pad_analog(i, sticks);
        b[0] = 0;
        b[1] = (u8) (kind ? kind : 0x41);
        b[2] = (u8) buttons;
        b[3] = (u8) (buttons >> 8);
        for (k = 0; kind && k < 4 && 4 + k < taps[i].len; k++) {
            b[4 + k] = sticks[k];
        }
    }
}
