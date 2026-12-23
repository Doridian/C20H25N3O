/* C20H25N3O: how a match's messages get to the other player
   (FutureTankSR's docs/NETPLAY.md, "The link"): whole messages, which may be lost, come
   late, twice or out of order.  What needs more than that repeats itself
   (session.c).

   Two kinds: a room on a signaling server, whose players are connected to
   each other by WebRTC (rtc.c); and for the tests, UDP between two processes
   of this machine (127.0.0.1 and nothing else).  --net-sim makes either as
   bad as an internet connection. */
#ifndef NET_LINK_H
#define NET_LINK_H

#include <stddef.h>
#include <stdint.h>

#define NL_MESSAGE_MAX 1200

typedef struct NetLink NetLink;

/* what is done to each message that arrives */
typedef struct NetSim {
    double latency; /* seconds it comes later */
    double jitter;  /* and up to so many more, each its own: so out of order too */
    double loss;    /* the part of them lost, 0 to 1 */
    double twice;   /* the part that comes twice */
    uint32_t seed;  /* which ones: 0, by the clock */
} NetSim;

/* "LATENCY,JITTER,LOSS[,TWICE[,SEED]]": milliseconds and per cent; 0 if it isn't */
int nl_sim_parse(const char *text, NetSim *sim);

/* the host's end, on 127.0.0.1:port, or the one that joins it there; NULL
   and why in err */
NetLink *nl_loopback(int is_host, int port, const NetSim *sim, char *err, size_t errlen);

/* a room on a signaling server */
#define NL_ICE_MAX 8
typedef struct NetRoom {
    const char *server;          /* ws://HOST[:PORT] or wss://... */
    const char *name;
    const char *ice[NL_ICE_MAX]; /* STUN and TURN servers; none: the players' own addresses only */
    int nice;
    int relay;                   /* only through a TURN server */
    int log;                     /* libdatachannel's own log */
} NetRoom;
/* whether this build has them */
int nl_rooms(void);
/* two ends of a data channel in this process: 0 if a message went each way */
int nl_selftest(double seconds);
NetLink *nl_room(const NetRoom *room, const NetSim *sim, char *err, size_t errlen);

void nl_close(NetLink *l);

/* Who is at the other end: numbered from 0, below nl_others() (always one
   over the loopback).  Until one is chosen there may be several in a room,
   and messages come from all of them. */
int nl_others(const NetLink *l);
/* whether a message can go to that one, */
int nl_open(const NetLink *l, int who);
/* and whether it was there, or almost, and is gone for good */
int nl_gone(const NetLink *l, int who);
/* the player of this match: nl_send()'s, and --net-sim's */
void nl_choose(NetLink *l, int who);

/* how the room is: joined yet; why it can't be (NULL: it can) */
int nl_joined(const NetLink *l);
const char *nl_broken(const NetLink *l);

/* (one that can't go is lost: before the other's first message the
   loopback's host has nowhere to send) */
void nl_send(NetLink *l, const void *data, size_t size);
void nl_send_to(NetLink *l, int who, const void *data, size_t size);
/* the next message, into buf (NL_MESSAGE_MAX bytes), and whose: its size, 0:
   none now */
size_t nl_receive(NetLink *l, uint8_t *buf, int *who);
/* until something may have come, or about ms from now */
void nl_wait(NetLink *l, int ms);
/* the messages that came, and those --net-sim lost */
void nl_counts(const NetLink *l, unsigned long *came, unsigned long *lost);

#endif /* NET_LINK_H */
