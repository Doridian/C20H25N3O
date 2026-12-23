/* C20H25N3O: link.h's. */
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "link.h"
#include "port.h"
#include "rtc.h"

/* (a page has no UDP; Windows' sockets aren't written for) */
#if !defined(__EMSCRIPTEN__) && !defined(_WIN32)
#define HAVE_UDP
#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>
#endif

int nl_sim_parse(const char *text, NetSim *sim) {
    double v[5] = { 0, 0, 0, 0, 0 };
    int n = 0, i;
    const char *p = text;

    for (;;) {
        char *end;

        if (n == 5) {
            return 0;
        }
        v[n] = strtod(p, &end);
        if (end == p || !(v[n] >= 0) || (*end != ',' && *end != 0)) {
            return 0;
        }
        n++;
        if (*end == 0) {
            break;
        }
        p = end + 1;
    }
    for (i = 0; i < 2; i++) {
        if (v[i] > 10000 || v[2 + i] > 100) {
            return 0;
        }
    }
    if (n < 3 || v[4] > 4294967295.0) {
        return 0;
    }
    sim->latency = v[0] / 1000;
    sim->jitter = v[1] / 1000;
    sim->loss = v[2] / 100;
    sim->twice = v[3] / 100;
    sim->seed = (uint32_t) v[4];
    return 1;
}

/* a message that has come and isn't due yet */
typedef struct Late {
    struct Late *next;
    double due;
    int who;
    size_t size;
    uint8_t data[NL_MESSAGE_MAX];
} Late;

struct NetLink {
    NetTransport *room; /* NULL: the loopback */
    int chosen;         /* -1: none yet */
    int others;
    int joined;
    char broken[200];
#ifdef HAVE_UDP
    int fd;
    int known; /* the other's address */
    struct sockaddr_in to;
#endif
    NetSim sim;
    uint32_t random;
    Late *late; /* by when they are due */
    unsigned long came, lost;
};

static double now_s(void) {
    struct timespec ts;

    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (double) ts.tv_sec + (double) ts.tv_nsec * 1e-9;
}

/* 0 to 1 (xorshift32; nothing of the game's) */
static double chance(NetLink *l) {
    l->random ^= l->random << 13;
    l->random ^= l->random >> 17;
    l->random ^= l->random << 5;
    return l->random / 4294967296.0;
}

static NetLink *link_new(const NetSim *sim, char *err, size_t errlen) {
    NetLink *l = calloc(1, sizeof(*l));

    if (!l) {
        snprintf(err, errlen, "out of memory");
        return NULL;
    }
    if (sim) {
        l->sim = *sim;
    }
    l->random = l->sim.seed ? l->sim.seed : (uint32_t) (uint64_t) (now_s() * 1e6) * 2 + 1;
    l->chosen = -1;
#ifdef HAVE_UDP
    l->fd = -1;
#endif
    return l;
}

static void keep(NetLink *l, int who, const void *data, size_t size, double now) {
    Late *m = malloc(sizeof(*m)), **at = &l->late;

    if (!m) {
        return;
    }
    m->due = now + l->sim.latency + l->sim.jitter * chance(l);
    m->who = who;
    m->size = size;
    memcpy(m->data, data, size);
    while (*at && (*at)->due <= m->due) {
        at = &(*at)->next;
    }
    m->next = *at;
    *at = m;
}

/* one that has come, as --net-sim would have it */
static void came(NetLink *l, int who, const void *data, size_t size, double now) {
    l->came++;
    if (chance(l) < l->sim.loss) {
        l->lost++;
        return;
    }
    keep(l, who, data, size, now);
    if (chance(l) < l->sim.twice) {
        keep(l, who, data, size, now);
    }
}

/* ---- between two processes ---- */

#ifdef HAVE_UDP
NetLink *nl_loopback(int is_host, int port, const NetSim *sim, char *err, size_t errlen) {
    NetLink *l = link_new(sim, err, errlen);
    struct sockaddr_in at;

    if (!l) {
        return NULL;
    }
    l->others = l->joined = 1;
    l->chosen = 0;
    l->fd = socket(AF_INET, SOCK_DGRAM, 0);
    memset(&at, 0, sizeof(at));
    at.sin_family = AF_INET;
    at.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    at.sin_port = htons((uint16_t) port);
    l->to = at;
    l->known = !is_host;
    if (!is_host) {
        at.sin_port = 0;
    }
    if (l->fd < 0 || bind(l->fd, (struct sockaddr *) &at, sizeof(at)) != 0 || fcntl(l->fd, F_SETFL, O_NONBLOCK) != 0) {
        snprintf(err, errlen, "127.0.0.1:%d: %s", port, strerror(errno));
        nl_close(l);
        return NULL;
    }
    return l;
}

static void udp_poll(NetLink *l, double now) {
    uint8_t data[NL_MESSAGE_MAX];
    struct sockaddr_in from;

    for (;;) {
        socklen_t len = sizeof(from);
        ssize_t n = recvfrom(l->fd, data, sizeof(data), 0, (struct sockaddr *) &from, &len);

        if (n < 0 && errno == ECONNREFUSED) {
            continue; /* (nobody was there yet for one sent before) */
        }
        if (n <= 0) {
            break;
        }
        if (!l->known) { /* (the first to speak is who joins) */
            l->to = from;
            l->known = 1;
        }
        if (from.sin_port == l->to.sin_port && from.sin_addr.s_addr == l->to.sin_addr.s_addr) {
            came(l, 0, data, (size_t) n, now);
        }
    }
}
#else
NetLink *nl_loopback(int is_host, int port, const NetSim *sim, char *err, size_t errlen) {
    (void) is_host;
    (void) port;
    (void) sim;
    snprintf(err, errlen, "this build has no link between two processes");
    return NULL;
}
#endif

/* ---- a room ---- */

int nl_rooms(void) {
#ifdef PORT_HAVE_RTC
    return 1;
#else
    return 0;
#endif
}

int nl_selftest(double seconds) {
    return nt_selftest(seconds);
}

NetLink *nl_room(const NetRoom *room, const NetSim *sim, char *err, size_t errlen) {
    NetLink *l;
    char url[600];
    size_t n = strlen(room->server);

    if (!nl_rooms()) {
        snprintf(err, errlen, "this build can't play online (PORT_NETPLAY; FutureTankSR's docs/NETPLAY.md)");
        return NULL;
    }
    if ((strncmp(room->server, "ws://", 5) != 0 && strncmp(room->server, "wss://", 6) != 0) || n > 400) {
        snprintf(err, errlen, "%.80s: a signaling server's address is ws://HOST:PORT or wss://HOST", room->server);
        return NULL;
    }
    l = link_new(sim, err, errlen);
    if (!l) {
        return NULL;
    }
    snprintf(url, sizeof(url), "%s%s%s", room->server, room->server[n - 1] == '/' ? "" : "/", room->name);
    nt_relay_only = room->relay;
    l->room = nt_open(url, room->ice, room->nice, room->log ? 5 : 2);
    if (!l->room) {
        snprintf(err, errlen, "%.300s: not an address of a signaling server", room->server);
        nl_close(l);
        return NULL;
    }
    return l;
}

static void room_poll(NetLink *l, double now) {
    NtEvent ev;

    while (nt_poll(l->room, &ev) != NT_EV_NONE) {
        switch (ev.type) {
        case NT_EV_ID:
            l->joined = 1;
            break;
        case NT_EV_OPEN:
            l->others = ev.link >= l->others ? ev.link + 1 : l->others;
            break;
        case NT_EV_CLOSED:
            l->others = ev.link >= l->others ? ev.link + 1 : l->others;
            break;
        case NT_EV_MESSAGE:
            if (ev.size <= NL_MESSAGE_MAX) {
                came(l, ev.link, ev.data, ev.size, now);
            }
            break;
        case NT_EV_ERROR:
            snprintf(l->broken, sizeof(l->broken), "%.*s", (int) ev.size, ev.data);
            break;
        }
    }
}

/* ---- both ---- */

void nl_close(NetLink *l) {
    if (!l) {
        return;
    }
    while (l->late) {
        Late *m = l->late;

        l->late = m->next;
        free(m);
    }
    nt_close(l->room);
#ifdef HAVE_UDP
    if (l->fd >= 0) {
        close(l->fd);
    }
#endif
    free(l);
}

int nl_others(const NetLink *l) {
    return l->others;
}

int nl_open(const NetLink *l, int who) {
#ifdef HAVE_UDP
    if (!l->room) {
        return l->known;
    }
#endif
    return nt_link_state(l->room, who) == 1;
}

int nl_gone(const NetLink *l, int who) {
    return l->room && nt_link_state(l->room, who) == 2;
}

void nl_choose(NetLink *l, int who) {
    l->chosen = who;
}

int nl_joined(const NetLink *l) {
    return l->joined;
}

const char *nl_broken(const NetLink *l) {
    return l->broken[0] ? l->broken : NULL;
}

void nl_send_to(NetLink *l, int who, const void *data, size_t size) {
    if (size > NL_MESSAGE_MAX || !nl_open(l, who)) {
        return;
    }
    if (l->room) {
        nt_send(l->room, who, data, size);
        return;
    }
#ifdef HAVE_UDP
    /* (one that can't go is one lost) */
    (void) !sendto(l->fd, data, size, 0, (struct sockaddr *) &l->to, sizeof(l->to));
#endif
}

void nl_send(NetLink *l, const void *data, size_t size) {
    if (l->chosen >= 0) {
        nl_send_to(l, l->chosen, data, size);
    }
}

size_t nl_receive(NetLink *l, uint8_t *buf, int *who) {
    double now = now_s();

    if (l->room) {
        room_poll(l, now);
    }
#ifdef HAVE_UDP
    if (!l->room) {
        udp_poll(l, now);
    }
#endif
    if (l->late && l->late->due <= now) {
        Late *m = l->late;
        size_t size = m->size;

        l->late = m->next;
        memcpy(buf, m->data, size);
        *who = m->who;
        free(m);
        return size;
    }
    return 0;
}

void nl_wait(NetLink *l, int ms) {
    double due = l->late ? (l->late->due - now_s()) * 1000 : ms;

    ms = due <= 0 ? 0 : due < ms ? (int) due + 1 : ms;
    if (l->room) {
        nt_wait(l->room, ms);
        return;
    }
#ifdef HAVE_UDP
    {
        struct timeval tv = { ms / 1000, ms % 1000 * 1000 };
        fd_set in;

        FD_ZERO(&in);
        FD_SET(l->fd, &in);
        select(l->fd + 1, &in, NULL, NULL, &tv);
    }
#endif
}

void nl_counts(const NetLink *l, unsigned long *came_, unsigned long *lost) {
    *came_ = l->came;
    *lost = l->lost;
}
