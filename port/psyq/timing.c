/* C20H25N3O: the hooks by which the libraries would follow an emulator's
   timing (port/include/port.h): none is followed.  port/host/timing.c is
   in its place in a build with PORT_TIMING. */
#include "port.h"

int port_timing_following(void) {
    return 0;
}

int port_timing_call(int hook, char kind, long key, uint32_t *value) {
    (void) hook;
    (void) kind;
    (void) key;
    (void) value;
    return 0;
}

const uint32_t *port_timing_words(int hook, uint32_t *n) {
    (void) hook;
    *n = 0;
    return NULL;
}

void port_timing_set_callback(int hook, void (*fn)(uint32_t a0, uint32_t a1)) {
    (void) hook;
    (void) fn;
}

void port_timing_same(const char *what, uint32_t ours, uint32_t theirs) {
    (void) what;
    (void) ours;
    (void) theirs;
}

int32_t port_unset(const void *to) {
    (void) to;
    return 0;
}

int port_timing_idle(void) {
    return 0;
}

int port_timing_went_on(void) {
    return 0;
}
