/* C20H25N3O: LIBETC for the port, from the documented interface
   (include/psyq/libetc.h).  The vertical blank is the port's frame: VSync()
   waits for the next one (port_host_vblank: the picture shown, the input
   read, the pace kept), then runs what the interrupt would have, in the
   PlayStation's order (the controllers' buffers, then VSyncCallback's function). */
#include "common.h"
#include "psyq/libetc.h"
#include "port.h"
#include "libspu_port.h"

void port_libtap_vblank(void);

static void (*vsync_cb)(void);
static u32 vsync_last;

/* --timing: the emulator's call of VSyncCallback's function */
static void timing_vsync_cb(uint32_t a0, uint32_t a1) {
    (void) a0;
    (void) a1;
    if (vsync_cb != NULL) {
        vsync_cb();
    }
}

/* one vertical blank: what its interrupt does (with --timing, its callback
   comes when the emulator's did) */
static void vblank(void) {
    port_host_vblank();
    port_libtap_vblank();
    if (!port_timing_following()) {
        if (vsync_cb != NULL) {
            vsync_cb();
        }
    }
    port_vsync_hooks(); /* the sound and the CD drive (port/host/audio.c) */
}

/* mode 0: the next vertical blank; n > 1: the n-th since the last call
   (counting from the last VSync's); 1: no wait, the horizontal lines since
   the last (0 here: the port has no time within a frame); -1: the
   vertical blanks so far */
s32 VSync(s32 mode) {
    uint32_t v;

    /* --timing: to where the emulator's returned */
    if (port_timing_call(PORT_T_VSYNC, 'R', -1, &v)) {
        if (mode >= 0) {
            vsync_last = port_vblanks;
        }
        return (s32) v;
    }
    if (mode < 0) {
        return (s32) port_vblanks;
    }
    if (mode == 1) {
        return 0;
    }
    if (mode == 0) {
        vblank();
    } else {
        do {
            vblank();
        } while (port_vblanks - vsync_last < (u32) mode);
    }
    vsync_last = port_vblanks;
    return 0;
}

/* a busy wait's turn (port.h): the end of the sound transfer that
   is due, else the next vertical blank */
void port_idle(void) {
    if (port_timing_idle()) {
        return;
    }
    if (libspu_port_poll()) {
        return;
    }
    vblank();
}

s32 port_idle_turns(s32 timeout, s32 turns) {
    u32 before = port_vblanks;

    if (port_timing_following()) {
        if (port_timing_went_on()) {
            return 0;
        }
        port_idle();
        return timeout;
    }
    port_idle();
    turns *= (s32) (port_vblanks - before);
    return timeout > turns ? timeout - turns : 0;
}

void port_vblank(void) {
    vblank();
}

void (*VSyncCallback(void (*func)(void)))(void) {
    void (*old)(void) = vsync_cb;

    vsync_cb = func;
    port_timing_set_callback(PORT_T_VSYNC_CB, timing_vsync_cb);
    return old;
}

/* resets the
   callbacks the first time only, until StopCallback().  So DecDCTReset(0),
   which calls it, leaves libpress's callbacks. */
static int callbacks_on;

s32 ResetCallback(void) {
    if (callbacks_on) {
        return 0;
    }
    callbacks_on = 1;
    vsync_cb = NULL;
    /* a program's LIBETC counts the vertical blanks from here: its first
       VSync(n) takes none of the program before (eu's new, VSync(150)) */
    vsync_last = port_vblanks;
    return 1;
}

s32 StopCallback(void) {
    callbacks_on = 0;
    vsync_cb = NULL;
    return 0;
}

/* (SetVideoMode and GetVideoMode: port/gpu/libgpu.c has them) */
