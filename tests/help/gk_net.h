/*
 * gk_net.h -- A network inside one test program: up to 16 machines, each with
 * its own session. It delays everything, loses and repeats what a datagram
 * may, brings it out of order, and keeps the rest whole and in order: what
 * PeerTalk promises. The same seed gives the same network. For tests only.
 *
 *   GkNet_Open(&net, 40, 20, 1);           40 ms, 20 % of the fast ones lost
 *   GkNet_Link(&net, 0, 1, 1);
 *   GkNet_Send(&net, 0, 1, type, bytes, len, fast);    from a session's send
 *   for (net.now += 20; (p = GkNet_Next(&net)) != 0;)  each pass of the test
 *       Session_Message(&session[p->to], p->from, p->type, p->bytes, p->len);
 *   Session_Poll(&session[i], GkNet_Clock(&net, i));
 */
#ifndef GK_NET_H
#define GK_NET_H

#define GK_NET_NODES 16
#define GK_NET_MOST  4000               /* on their way at once */
#define GK_NET_BYTES 1500               /* the longest message */

typedef struct {
    unsigned long due;
    short from, to, type, len;
    unsigned char bytes[GK_NET_BYTES];
} GkPacket;

typedef struct {
    unsigned long now;                  /* the test's clock, in its own steps; set it before
                                           the first link, and only forward from then on */
    unsigned long delay;                /* these two may change at any time */
    short loss;                         /* percent */
    short waiting;
    int overflow;                       /* one too long or too many: check it */
    unsigned long dice;
    unsigned char linked[GK_NET_NODES][GK_NET_NODES];
    unsigned char loses[GK_NET_NODES][GK_NET_NODES];    /* percent; 0: as `loss` */
    unsigned char still[GK_NET_NODES];
    unsigned char rate[GK_NET_NODES];                   /* percent: how fast its clock goes */
    unsigned long start[GK_NET_NODES], began;           /* `now` at the first link */
    unsigned char begun;
    unsigned long last[GK_NET_NODES][GK_NET_NODES];     /* the latest reliable one */
    short turn[GK_NET_MOST + 1];        /* which packets wait, in the order sent, then
                                           the free ones, and last the one given out */
    GkPacket packet[GK_NET_MOST + 1];
} GkNet;

/* No machine is linked yet. Make the GkNet static: it is large. */
void GkNet_Open(GkNet *net, unsigned long delay, short loss, unsigned long seed);

/* What the machine's own clock says. Each goes wrong by up to a fifth, 80 to 120
 * percent, and begins anywhere: real ones do, an emulated Mac on a busy PC
 * above all, and with one perfect clock for all no test sees what comes of it. */
unsigned long GkNet_Clock(const GkNet *net, short node);
void GkNet_Rate(GkNet *net, short node, short percent);     /* from now on */

/* on 0: what is on its way between the two is lost. */
void GkNet_Link(GkNet *net, short a, short b, int on);

/* A poor link: from one to the other, this way alone, so much is lost and not
 * net.loss; 0: as all others. */
void GkNet_Loss(GkNet *net, short from, short to, short percent);

/* on: the machine takes nothing, as while its menu is held down. Then it all
 * comes at once. */
void GkNet_Still(GkNet *net, short node, int on);

/* fast: it may be lost, come twice, or up to twice as late. */
void GkNet_Send(GkNet *net, short from, short to, short type,
                const void *bytes, short len, int fast);

/* The next message that is due, or 0; good until the next call. */
const GkPacket *GkNet_Next(GkNet *net);

#endif
