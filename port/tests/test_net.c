/* C20H25N3O: the online match's session and link without the game
   (port/net/session.c, link.c): two ends in one process, over 127.0.0.1
   made bad, each playing frames of a made-up state that takes in both
   pads.  Both have to play the same pads, each its own and the other's,
   and a state that differs has to be found at its frame. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "../net/link.h"
#include "../net/session.h"

#define FRAMES 3000
#define DELAY 4

static int failed;
#define CHECK(x) ((x) ? (void) 0 : failed++ > 9 ? (void) 0 : (void) printf("line %d: %s\n", __LINE__, #x))

typedef struct End {
    NetLink *link;
    NetSession *session;
    uint32_t frame;
    uint64_t state;
} End;

static NsPad pad_of(int player, uint32_t frame) {
    NsPad p;

    memset(&p, 0, sizeof(p));
    if (frame >= DELAY) {
        p.buttons = (uint16_t) (frame * 40503u + (uint32_t) player * 977u);
        p.kind = frame % 100 < 50 ? 0x73 : 0;
        p.sticks[2] = (uint8_t) (frame * 7 + (uint32_t) player);
    }
    return p;
}

/* (by field: the struct has a byte of padding) */
static int same(const NsPad *a, const NsPad *b) {
    return a->buttons == b->buttons && a->kind == b->kind && memcmp(a->sticks, b->sticks, 4) == 0;
}

/* a match; the second's state is changed at frame `nudge` (0: not): the
   first frame that differed, 0 for none */
static uint32_t match(const char *link, uint32_t nudge) {
    End e[2];
    char err[200];
    NetSim sim;
    uint32_t at[2] = { 0, 0 };
    unsigned long came, lost;
    long turns = 0;
    int i, port;

    memset(e, 0, sizeof(e));
    CHECK(nl_sim_parse(link, &sim));
    for (port = 20000 + (int) (getpid() % 20000), i = 0; i < 50 && !e[0].link; i++, port++) {
        e[0].link = nl_loopback(1, port, &sim, err, sizeof(err));
    }
    e[1].link = nl_loopback(0, port - 1, &sim, err, sizeof(err));
    if (!e[0].link || !e[1].link) {
        printf("no link: %s\n", err);
        exit(1);
    }
    for (i = 0; i < 2; i++) {
        e[i].session = ns_new(2, i, DELAY);
    }
    while ((e[0].frame < FRAMES || e[1].frame < FRAMES || ns_compared(e[0].session) < FRAMES ||
            ns_compared(e[1].session) < FRAMES) && ++turns < 400000 && !(at[0] && at[1])) {
        for (i = 0; i < 2; i++) {
            End *x = &e[i];
            uint8_t b[NS_PACKET_MAX > NL_MESSAGE_MAX ? NS_PACKET_MAX : NL_MESSAGE_MAX];
            NsPad pads[NS_MAXP];
            size_t n;
            int who;

            while ((n = nl_receive(x->link, b, &who)) != 0) {
                ns_receive(x->session, 1 - i, b, n);
            }
            if (x->frame < FRAMES) {
                if (ns_next_local(x->session) <= x->frame + DELAY) {
                    ns_hash(x->session, x->frame, x->state);
                    while (ns_next_local(x->session) <= x->frame + DELAY) {
                        ns_local(x->session, ns_next_local(x->session), pad_of(i, ns_next_local(x->session)));
                    }
                }
                if (ns_ready(x->session, x->frame)) {
                    NsPad want[2] = { pad_of(0, x->frame), pad_of(1, x->frame) };

                    ns_pads(x->session, x->frame, pads);
                    CHECK(same(&pads[0], &want[0]) && same(&pads[1], &want[1]));
                    ns_played(x->session, x->frame);
                    x->state = (x->state ^ pads[0].buttons ^ (uint64_t) pads[1].buttons << 20) * 0x100000001b3ull;
                    x->frame++;
                    if (i == 1 && nudge && x->frame == nudge) {
                        x->state ^= 1;
                    }
                }
            }
            if (turns % 4 == i) {
                nl_send(x->link, b, ns_packet(x->session, 1 - i, b));
            }
            if (!at[i] && ns_desync(x->session, &at[i], NULL) && at[i] == 0) {
                CHECK(!"a difference at frame 0");
            }
        }
        if (turns % 4 == 0) {
            struct timespec ts = { 0, 200000 };

            nanosleep(&ts, NULL);
        }
    }
    nl_counts(e[0].link, &came, &lost);
    printf("%s, changed at %u: %u and %u frames, %lu and %lu digests compared, different from %u and %u; %lu messages, "
           "%lu lost\n", link, nudge, e[0].frame, e[1].frame, ns_compared(e[0].session), ns_compared(e[1].session), at[0],
           at[1], came, lost);
    CHECK(sim.loss == 0 || lost > 0);
    CHECK(nudge || (e[0].frame == FRAMES && e[1].frame == FRAMES));
    CHECK(at[0] == at[1]);
    for (i = 0; i < 2; i++) {
        ns_free(e[i].session);
        nl_close(e[i].link);
    }
    return at[0];
}

int main(void) {
    NetSim sim;

    CHECK(!nl_sim_parse("", &sim) && !nl_sim_parse("1,2", &sim) && !nl_sim_parse("1,2,101", &sim));
    CHECK(!nl_sim_parse("1,2,3,4,5,6", &sim) && !nl_sim_parse("1,x,3", &sim) && !nl_sim_parse("-1,2,3", &sim));
    CHECK(match("0,0,0,0,1", 0) == 0);
    CHECK(match("3,4,30,20,7", 0) == 0);
    CHECK(match("3,4,30,20,9", 1234) == 1234);
    printf("%s\n", failed ? "FAILED" : "ok");
    return failed != 0;
}
