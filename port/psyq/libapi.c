/* C20H25N3O: LIBAPI (the kernel's interface) for the port, written from
   the library's documented interface (include/psyq/libapi.h): the critical
   section, the events, _boot() (the memory cards' files are bu.c's, Exec()
   is port/host/programs.c's). */
#include "common.h"
#include "psyq/libapi.h"
#include "psyq_more.h"
#include "card_int.h"
#include "port.h"

/* (nothing interrupts the port) */
void EnterCriticalSection(void) {
}

void ExitCriticalSection(void) {
}

void FlushCache(void) {
}

/* boot's watchdog's (it has given up on the disc) */
void _boot(void) {
    port_fatal("frame %u: the game started the console again (_boot)\n", port_vblanks);
}

/* ---- events: an event is its class (SwCARD, HwCARD, HwCdRom) and spec
   (EvSpIOE: done, EvSpERROR, EvSpTIMOUT: no card, EvSpNEW: a new card,
   EvSpDR...).  libcard.c and libcd.c deliver them; one opened with EvMdINTR
   calls its handler then, the others wait for TestEvent ---- */
#define MAX_EVENTS 32

static struct {
    u32 desc;
    s32 spec;
    s32 open;
    s32 enabled;
    s32 pending;
    PortEventHandler func; /* EvMdINTR's */
} events[MAX_EVENTS];

s32 OpenEvent(u32 desc, s32 spec, s32 mode, s32 (*func)(void)) {
    s32 i;

    for (i = 0; i < MAX_EVENTS; i++) {
        if (!events[i].open) {
            events[i].desc = desc;
            events[i].spec = spec;
            events[i].open = 1;
            events[i].enabled = 0;
            events[i].pending = 0;
            events[i].func = mode == EvMdINTR ? (PortEventHandler) (void *) func : NULL;
            return (s32) (0xF1000000u | (u32) i);
        }
    }
    return -1;
}

s32 CloseEvent(s32 event) {
    events[event & (MAX_EVENTS - 1)].open = 0;
    return 1;
}

/* (--card-timing: the card's events come as the game polls for them) */
s32 TestEvent(s32 event) {
    s32 i = event & (MAX_EVENTS - 1);
    uint32_t v;

    if (port_timing_call(PORT_T_TESTEVENT, 'R', -1, &v)) {
        if (v) { /* (the port's own came with the call: when, is the emulator's) */
            port_timing_same("an event", events[i].pending ? events[i].desc : 0, events[i].desc);
            events[i].pending = 0;
        }
        return (s32) v;
    }
    if (!events[i].pending) {
        port_card_wait();
    }
    if (events[i].pending) {
        events[i].pending = 0;
        return 1;
    }
    return 0;
}

s32 EnableEvent(s32 event) {
    events[event & (MAX_EVENTS - 1)].enabled = 1;
    return 1;
}

s32 DisableEvent(s32 event) {
    events[event & (MAX_EVENTS - 1)].enabled = 0;
    return 1;
}

void DeliverEvent(u32 ev1, u32 ev2) {
    s32 i;

    for (i = 0; i < MAX_EVENTS; i++) {
        if (events[i].open && events[i].enabled && events[i].desc == ev1 && events[i].spec == (s32) ev2) {
            if (events[i].func != NULL) {
                events[i].func(ev1);
            } else {
                events[i].pending = 1;
            }
        }
    }
}

void UnDeliverEvent(u32 ev1, u32 ev2) {
    s32 i;

    for (i = 0; i < MAX_EVENTS; i++) {
        if (events[i].open && events[i].desc == ev1 && events[i].spec == (s32) ev2) {
            events[i].pending = 0;
        }
    }
}
