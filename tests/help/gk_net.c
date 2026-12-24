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
    memset(net, 0, sizeof(*net));
    net->delay = delay;
    net->loss = loss;
    net->dice = seed;
}

static void Remove(GkNet *net, short i)
{
    net->waiting--;
    memmove(&net->packet[i], &net->packet[i + 1],
            (size_t)(net->waiting - i) * sizeof(net->packet[0]));
}

void GkNet_Link(GkNet *net, short a, short b, int on)
{
    short i;

    net->linked[a][b] = net->linked[b][a] = (unsigned char)(on != 0);
    for (i = net->waiting; i-- > 0;) {
        const GkPacket *p = &net->packet[i];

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

    if (head->len > GK_NET_BYTES || net->waiting == GK_NET_MOST) {
        net->overflow = 1;
        return;
    }
    p = &net->packet[net->waiting++];
    *p = *head;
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
        if (p.due < net->last[from][to]) p.due = net->last[from][to];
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
    GkPacket *out = &net->packet[GK_NET_MOST];
    short i, first = -1;

    for (i = 0; i < net->waiting; i++)
        if (net->packet[i].due <= net->now && !net->still[net->packet[i].to]
            && (first < 0 || net->packet[i].due < net->packet[first].due)) first = i;
    if (first < 0) return 0;
    *out = net->packet[first];
    Remove(net, first);
    return out;
}
