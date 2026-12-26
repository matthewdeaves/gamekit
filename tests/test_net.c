/* test_net.c -- What the pretended network of tests/help promises to a game's test. */
#include <string.h>
#include "check.h"
#include "gk_net.h"

static GkNet sNet;

static void Send(int from, int to, int number, int fast)
{
    unsigned char b[3];

    b[0] = (unsigned char)(number >> 8);
    b[1] = (unsigned char)number;
    b[2] = 9;
    GkNet_Send(&sNet, (short)from, (short)to, 5, b, 3, fast);
}

static int Number(const GkPacket *p) { return p ? p->bytes[0] << 8 | p->bytes[1] : -1; }

static void Delayed(void)
{
    const GkPacket *p;

    GkNet_Open(&sNet, 40, 0, 1);
    Send(0, 1, 1, 0);                   /* not linked */
    CHECK(sNet.waiting == 0);
    GkNet_Link(&sNet, 0, 1, 1);
    GkNet_Link(&sNet, 1, 2, 1);
    Send(0, 1, 1, 0);
    Send(1, 0, 2, 0);
    Send(2, 0, 3, 0);
    CHECK(sNet.waiting == 2);
    sNet.now = 39;
    CHECK(!GkNet_Next(&sNet));
    sNet.now = 40;
    p = GkNet_Next(&sNet);
    CHECK(p && p->from == 0 && p->to == 1 && p->type == 5 && p->len == 3);
    CHECK(Number(p) == 1 && p->bytes[2] == 9);
    CHECK(Number(GkNet_Next(&sNet)) == 2 && !GkNet_Next(&sNet));
    Send(0, 1, 4, 0);
    Send(2, 1, 5, 0);
    Send(1, 0, 6, 0);
    GkNet_Link(&sNet, 1, 0, 0);         /* what was under way goes too */
    sNet.now += 40;
    CHECK(Number(GkNet_Next(&sNet)) == 5 && !GkNet_Next(&sNet));
}

/* Also when the way becomes shorter in between */
static void In_Order(void)
{
    int i;

    GkNet_Open(&sNet, 100, 50, 1);
    GkNet_Link(&sNet, 0, 1, 1);
    for (i = 0; i < 200; i++) {
        sNet.delay = (unsigned long)Roll(100);
        sNet.now += (unsigned long)Roll(10);
        Send(0, 1, i, 0);
    }
    sNet.now += 200;
    for (i = 0; i < 200; i++) CHECK(Number(GkNet_Next(&sNet)) == i);
    CHECK(!GkNet_Next(&sNet));
}

/* The clock goes over its end. */
static void Over_The_End(void)
{
    GkNet_Open(&sNet, 40, 0, 1);
    sNet.now = 0UL - 100;
    GkNet_Link(&sNet, 0, 1, 1);
    Send(0, 1, 1, 0);                   /* due 60 before the end */
    CHECK(!GkNet_Next(&sNet));
    sNet.now += 40;
    CHECK(Number(GkNet_Next(&sNet)) == 1);
    sNet.now += 50;                     /* 10 before it */
    Send(0, 1, 2, 0);                   /* due 30 behind it */
    CHECK(!GkNet_Next(&sNet));
    GkNet_Link(&sNet, 0, 1, 1);         /* it is, already */
    sNet.delay = 5;
    Send(0, 1, 3, 0);                   /* would be there first */
    sNet.now += 39;
    CHECK(!GkNet_Next(&sNet));
    sNet.now++;
    CHECK(Number(GkNet_Next(&sNet)) == 2 && Number(GkNet_Next(&sNet)) == 3);
    GkNet_Open(&sNet, 40, 0, 1);
    sNet.now = 0UL - 10;
    GkNet_Link(&sNet, 0, 1, 1);
    Send(0, 1, 4, 0);
    GkNet_Link(&sNet, 0, 1, 0);         /* lost, and what comes next need not wait for it */
    GkNet_Link(&sNet, 0, 1, 1);
    sNet.delay = 1;
    Send(0, 1, 5, 0);
    sNet.now++;
    CHECK(Number(GkNet_Next(&sNet)) == 5);
}

/* The same, for what is under way on both sides of it, and for the machines' own clocks */
static void Both_Sides(void)
{
    unsigned long was[GK_NET_NODES], at;
    short i;

    GkNet_Open(&sNet, 25, 0, 1);
    sNet.now = 0UL - 20;
    GkNet_Link(&sNet, 0, 1, 1);
    Send(0, 1, 1, 0);                   /* due 5 behind the end */
    sNet.delay = 5;
    Send(1, 0, 2, 0);                   /* 15 before it: the way back is another */
    sNet.now += 5;
    CHECK(Number(GkNet_Next(&sNet)) == 2);
    Send(1, 0, 3, 0);                   /* 10 before it */
    sNet.now += 25;
    CHECK(Number(GkNet_Next(&sNet)) == 3 && Number(GkNet_Next(&sNet)) == 1);
    GkNet_Open(&sNet, 25, 0, 1);
    sNet.now = 0UL - 20;
    GkNet_Link(&sNet, 0, 1, 1);
    for (i = 0; i < GK_NET_NODES; i++) was[i] = GkNet_Clock(&sNet, i);
    GkNet_Rate(&sNet, 1, 50);
    for (; sNet.now != 100; sNet.now++) {
        if (sNet.now == 50) GkNet_Link(&sNet, 1, 2, 1);         /* only the first begins it */
        for (i = 0; i < GK_NET_NODES; i++) {
            at = GkNet_Clock(&sNet, i);
            CHECK(at - was[i] <= 2);
            was[i] = at;
        }
    }
}

/* How 1,000 fast ones arrive: of each number how many, and how many too late */
static void Fast(short loss, int *none, int *twice, int *late)
{
    static unsigned char came[1000];
    unsigned long began;
    int i, n, before = -1;

    *none = *twice = *late = 0;
    memset(came, 0, sizeof(came));
    GkNet_Open(&sNet, 40, loss, 7);
    GkNet_Link(&sNet, 0, 1, 1);
    for (i = 0; i < 1000; i++) {
        Send(0, 1, i, 1);
        sNet.now += 10;
    }
    began = sNet.now;
    for (sNet.now = 0; sNet.now < began + 200; sNet.now++)
        while ((n = Number(GkNet_Next(&sNet))) >= 0) {
            CHECK(n < 1000 && sNet.now >= n * 10UL + 40);
            CHECK(sNet.now <= n * 10UL + (came[n] ? 120 : 80));
            came[n]++;
            *late += n < before;
            before = n;
        }
    for (i = 0; i < 1000; i++) {
        *none += came[i] == 0;
        *twice += came[i] == 2;
        CHECK(came[i] <= 2);
    }
}

static void Lost_And_Found(void)
{
    int none, twice, late;

    Fast(0, &none, &twice, &late);
    CHECK(none == 0 && twice == 0 && late > 100);
    Fast(20, &none, &twice, &late);
    CHECK(none > 150 && none < 250 && twice > 110 && twice < 210);
    Fast(100, &none, &twice, &late);
    CHECK(none == 1000);
}

static void Too_Much(void)
{
    static unsigned char much[GK_NET_BYTES + 1];
    int i;

    GkNet_Open(&sNet, 1, 0, 1);
    GkNet_Link(&sNet, 0, 1, 1);
    GkNet_Send(&sNet, 0, 1, 5, much, GK_NET_BYTES, 0);
    CHECK(!sNet.overflow);
    GkNet_Send(&sNet, 0, 1, 5, much, GK_NET_BYTES + 1, 0);
    CHECK(sNet.overflow && sNet.waiting == 1);
    sNet.overflow = 0;
    for (i = 1; i < GK_NET_MOST; i++) Send(0, 1, i, 0);
    CHECK(!sNet.overflow);
    Send(0, 1, i, 0);
    CHECK(sNet.overflow && sNet.waiting == GK_NET_MOST);
    GkNet_Open(&sNet, 1, 0, 0);
    GkNet_Link(&sNet, 0, 1, 1);
    GkNet_Send(&sNet, 0, 1, 1, "", -1, 0);
    CHECK(sNet.overflow);
}

/* The last of 16 machines hears poorly, and tells well; then it stands still. */
static void Poor_And_Still(void)
{
    const int last = GK_NET_NODES - 1;
    int i, there = 0, back = 0, n;

    GkNet_Open(&sNet, 1, 0, 3);
    GkNet_Link(&sNet, 0, (short)last, 1);
    GkNet_Loss(&sNet, 0, (short)last, 60);
    for (i = 0; i < 1000; i++) {
        Send(0, last, 1, 1);
        Send(last, 0, 2, 1);
    }
    for (sNet.now = 9; (n = Number(GkNet_Next(&sNet))) >= 0;) there += n == 1, back += n == 2;
    CHECK(there > 500 && there < 780 && back == 1000);  /* 40 % and what came twice */
    GkNet_Loss(&sNet, 0, (short)last, 0);
    GkNet_Still(&sNet, (short)last, 1);
    Send(0, last, 3, 1);
    Send(last, 0, 4, 1);
    sNet.now += 50;
    CHECK(Number(GkNet_Next(&sNet)) == 4 && !GkNet_Next(&sNet));
    GkNet_Still(&sNet, (short)last, 0);
    CHECK(Number(GkNet_Next(&sNet)) == 3 && !GkNet_Next(&sNet));
}

/* Every machine has a clock of its own, and none is right. */
static void Clocks(void)
{
    unsigned long began[GK_NET_NODES], went;
    int i, wrong = 0, alike = 0, slow = 0, fast = 0;

    GkNet_Open(&sNet, 1, 0, 3);
    for (i = 0; i < GK_NET_NODES; i++) began[i] = GkNet_Clock(&sNet, (short)i);
    sNet.now = 100000;
    for (i = 0; i < GK_NET_NODES; i++) {
        went = GkNet_Clock(&sNet, (short)i) - began[i];
        wrong += went < 80000 || went > 120000;
        slow += went < 95000;
        fast += went > 105000;
        alike += i > 0 && began[i] == began[i - 1];
    }
    CHECK(!wrong && slow && fast && !alike);
    GkNet_Rate(&sNet, 2, 100);
    went = GkNet_Clock(&sNet, 2);
    sNet.now += 1050;
    CHECK(GkNet_Clock(&sNet, 2) == went + 1050);
    GkNet_Rate(&sNet, 2, 90);
    CHECK(GkNet_Clock(&sNet, 2) == went + 1050);        /* no leap */
    sNet.now += 1050;
    CHECK(GkNet_Clock(&sNet, 2) == went + 1050 + 945);
}

TESTS(Net)
{
    Clocks();
    Delayed();
    In_Order();
    Over_The_End();
    Both_Sides();
    Lost_And_Found();
    Too_Much();
    Poor_And_Still();
}
