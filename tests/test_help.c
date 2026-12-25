/* test_help.c -- The help for other programs' tests: what the pretended network
 * promises, and what the look at a picture finds. */
#include <stdio.h>
#include <string.h>
#include "check.h"
#include "gk_look.h"
#include "gk_net.h"
#include "gk_odds.h"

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

/* ---- Pictures ---- */

static void Differences(int deep)
{
    static unsigned char bits[2][16 * 9];
    static const GkArea kPart = { 3, 2, 4, 5 };
    GkPic a = { 0, 16, 16, 9, 0 }, b;
    int x = -1, y = -1;

    memset(bits, 0, sizeof(bits));
    a.deep = (short)deep;
    b = a;
    a.bits = bits[0];
    b.bits = bits[1];
    GkPic_Fill(&a, 3, 2, 4, 5, GK_BLACK);
    CHECK(GkLook_Dot(&a, 3, 2) == GK_BLACK && GkLook_Dot(&a, 2, 2) == GK_WHITE);
    CHECK(GkLook_Dot(&a, 6, 6) == GK_BLACK && GkLook_Dot(&a, 7, 6) == GK_WHITE);
    CHECK(GkLook_Differ(&a, &b, NULL, &x, &y) == 20 && x == 3 && y == 2);
    GkPic_Fill(&b, 0, 0, 16, 9, GK_BLACK);
    CHECK(GkLook_Differ(&a, &b, &kPart, &x, &y) == 0);
    CHECK(GkLook_Differ(&a, &b, NULL, &x, &y) == 16 * 9 - 20 && x == 0 && y == 0);
}

static int Saved(const GkPic *p, const unsigned char (*rgb)[3], const char *want, size_t n)
{
    char got[40];
    FILE *f;
    size_t size;

    CHECK(GkLook_Save(p, rgb, "look.ppm"));
    f = fopen("look.ppm", "rb");
    if (!f) return 0;
    size = fread(got, 1, sizeof(got), f);
    fclose(f);
    remove("look.ppm");
    return size == n && !memcmp(got, want, n);
}

static void Files(void)
{
    static const unsigned char kRgb[3][3] = { { 1, 2, 3 }, { 4, 5, 6 }, { 7, 8, 9 } };
    unsigned char two[2] = { 0x40, 0 }, deep[2] = { 2, 1 };
    GkPic p = { 0, 2, 2, 1, 0 };

    p.bits = two;
    CHECK(Saved(&p, NULL, "P6 2 1 255\n\xFF\xFF\xFF\0\0\0", 17));
    p.deep = 1;
    p.bits = deep;
    CHECK(Saved(&p, kRgb, "P6 2 1 255\n\7\10\11\4\5\6", 17));
    CHECK(!GkLook_Save(&p, kRgb, "no such folder/look.ppm"));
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

/* A game of dice: each seat draws a lot, the one with a habit has `habit` lots. Below
 * 0 nobody ever wins; at 0 seat 0 always does. */
static long sPlayed, sOrder;

static int Dice(unsigned long seed, short seats, short who, short habit)
{
    int lot;

    sOrder += seed != (unsigned long)(sPlayed / seats + 1) || who != sPlayed % seats;
    sPlayed++;
    if (habit <= 0) return habit;
    if (Roll(3) == 0) return -1;
    lot = Roll(seats - 1 + habit);
    if (lot < habit) return who;
    return (who + 1 + lot - habit) % seats;
}

static void Odds(void)
{
    static GkOdds odds;
    int i;

    GkOdds_Run(&odds, Dice, 2, 1, 5);
    CHECK(sOrder == 0 && odds.rounds - odds.drawn >= 3600 && odds.rounds - odds.drawn <= 3601);
    CHECK(odds.rounds == sPlayed && odds.rounds % 2 == 0 && odds.drawn > 1500);
    CHECK(GkOdds_Share(&odds) > 100 - odds.within && GkOdds_Share(&odds) < 100 + odds.within);
    sPlayed = 0;
    GkOdds_Run(&odds, Dice, 4, 2, 10);          /* two lots of five: 160 */
    CHECK(sOrder == 0 && odds.rounds - odds.drawn >= 2700 && odds.rounds - odds.drawn < 2704);
    CHECK(GkOdds_Share(&odds) > 150 && GkOdds_Share(&odds) < 170);
    for (i = 0; i < 4; i++) CHECK(GkOdds_Seat(&odds, (short)i) > 90 && GkOdds_Seat(&odds, (short)i) < 110);
}

static void Odds_At_The_Ends(void)
{
    static GkOdds odds;

    sPlayed = 0;
    GkOdds_Run(&odds, Dice, 3, 0, 30);          /* the first seat wins it */
    CHECK(odds.rounds == 201 && !odds.drawn && GkOdds_Share(&odds) == 100);
    CHECK(GkOdds_Seat(&odds, 0) == 300 && GkOdds_Seat(&odds, 1) == 0);
    sPlayed = 0;
    GkOdds_Run(&odds, Dice, 2, -1, 30);
    CHECK(odds.rounds == 400 && odds.drawn == 400 && GkOdds_Share(&odds) == 0);
}

TESTS(Help)
{
    Odds();
    Odds_At_The_Ends();
    Clocks();
    Delayed();
    In_Order();
    Lost_And_Found();
    Too_Much();
    Differences(0);
    Differences(1);
    Files();
    Poor_And_Still();
}
