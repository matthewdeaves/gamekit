/* gk_net.c -- see gk_net.h. From Crown and Tusk tests/test_net.c 7376174 and
 * Deep Ping tests/pretend_net.h 7a62e43. */
#include <string.h>
#include "gk_net.h"

static unsigned long Roll(GkNet *net, unsigned long n)
{
    net->dice = (net->dice * 1103515245UL + 12345UL) & 0xFFFFFFFFUL;
    return (net->dice >> 16) % n;
}

void GkNet_Open(GkNet *net, unsigned long delay, short loss, unsigned long seed)
{
    short i;

    memset(net, 0, sizeof(*net));
    net->delay = delay;
    net->loss = loss;
    net->dice = seed;
    for (i = 0; i < GK_NET_NODES; i++) {
        net->rate[i] = (unsigned char)(80 + Roll(net, 41));
        net->start[i] = Roll(net, 60000);
    }
    net->dice = seed;                   /* what is lost is as it always was */
    for (i = 0; i <= GK_NET_MOST; i++) net->turn[i] = i;
}

unsigned long GkNet_Clock(const GkNet *net, short node)
{
    const unsigned long rate = net->rate[node], since = net->now - net->began;

    return net->start[node] + since / 100 * rate + since % 100 * rate / 100;
}

void GkNet_Rate(GkNet *net, short node, short percent)
{
    const unsigned long was = GkNet_Clock(net, node);

    net->rate[node] = (unsigned char)percent;
    net->start[node] += was - GkNet_Clock(net, node);
}

/* Also when the clock went over its end in between */
static int Is_Before(unsigned long a, unsigned long b) { return (long)(a - b) < 0; }

static void Remove(GkNet *net, short i)
{
    const short which = net->turn[i];

    net->waiting--;
    memmove(&net->turn[i], &net->turn[i + 1], (size_t)(net->waiting - i) * sizeof(which));
    net->turn[net->waiting] = which;
}

void GkNet_Link(GkNet *net, short a, short b, int on)
{
    short i;

    if (!net->begun) net->began = net->now;
    net->begun = 1;
    /* nothing is under way to be behind of */
    if (on && !net->linked[a][b]) net->last[a][b] = net->last[b][a] = net->now;
    net->linked[a][b] = net->linked[b][a] = (unsigned char)(on != 0);
    for (i = net->waiting; i-- > 0;) {
        const GkPacket *p = &net->packet[net->turn[i]];

        if (!net->linked[p->from][p->to]) Remove(net, i);
    }
}

void GkNet_Loss(GkNet *net, short from, short to, short percent)
{
    net->loses[from][to] = (unsigned char)percent;
}

void GkNet_Still(GkNet *net, short node, int on)
{
    net->still[node] = (unsigned char)(on != 0);
}

static void Put(GkNet *net, const GkPacket *head, const void *bytes)
{
    GkPacket *p;

    if (head->len < 0 || head->len > GK_NET_BYTES || net->waiting == GK_NET_MOST) {
        net->overflow = 1;
        return;
    }
    p = &net->packet[net->turn[net->waiting++]];
    p->due = head->due;
    p->from = head->from;
    p->to = head->to;
    p->type = head->type;
    p->len = head->len;
    memcpy(p->bytes, bytes, (size_t)head->len);
}

void GkNet_Send(GkNet *net, short from, short to, short type,
                const void *bytes, short len, int fast)
{
    static GkPacket p;
    unsigned long loss;

    if (!net->linked[from][to]) return;
    p.from = from;
    p.to = to;
    p.type = type;
    p.len = len;
    p.due = net->now + net->delay;
    if (!fast) {                        /* never before an earlier one */
        if (Is_Before(p.due, net->last[from][to])) p.due = net->last[from][to];
        net->last[from][to] = p.due;
        Put(net, &p, bytes);
        return;
    }
    loss = (unsigned long)(net->loses[from][to] ? net->loses[from][to] : net->loss);
    if (Roll(net, 100) < loss) return;
    p.due += Roll(net, net->delay + 1);
    Put(net, &p, bytes);
    if (Roll(net, 100) >= loss) return;
    p.due += net->delay;
    Put(net, &p, bytes);
}

const GkPacket *GkNet_Next(GkNet *net)
{
    const GkPacket *out = 0;
    short i, first = 0, *turn = net->turn;

    for (i = 0; i < net->waiting; i++) {
        const GkPacket *p = &net->packet[turn[i]];

        if (Is_Before(net->now, p->due) || net->still[p->to]) continue;
        if (out && !Is_Before(p->due, out->due)) continue;
        out = p;
        first = i;
    }
    if (!out) return 0;
    Remove(net, first);
    turn[net->waiting] = turn[GK_NET_MOST];     /* the one before is free now */
    turn[GK_NET_MOST] = (short)(out - net->packet);
    return out;
}
