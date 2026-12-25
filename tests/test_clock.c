/* test_clock.c -- One time for machines whose clocks go wrong by a fifth. */
#include "check.h"
#include "gk_clock.h"

/* So many steps ahead is the other: so long is the next step but one. */
static void Pulls(void)
{
    static const struct { short apart, next; } kPull[] = {
        { 0, 200 }, { 1, 150 }, { -1, 250 }, { 2, 140 }, { -2, 260 }, { 300, 140 }, { -300, 260 }
    };
    GkClock c;
    unsigned i;

    for (i = 0; i < sizeof(kPull) / sizeof(kPull[0]); i++) {
        const unsigned long from = (unsigned long)-100;         /* it wraps on the way */
        const short next = kPull[i].next;

        GkClock_Open(&c, 200, from);
        GkClock_Apart(&c, kPull[i].apart);
        CHECK(!GkClock_Due(&c, from + 199) && GkClock_Due(&c, from + 200));
        CHECK(!GkClock_Due(&c, from + 199 + (unsigned long)next));
        CHECK(GkClock_Part(&c, from + 200 + (unsigned long)next / 2) == 128);
        CHECK(GkClock_Due(&c, from + 200 + (unsigned long)next));
        CHECK(c.ahead == kPull[i].apart * 200L - (200 - next));  /* so much is made good */
    }
}

static void Held_Up(void)
{
    GkClock c;
    short n;

    GkClock_Open(&c, 50, 1000);
    CHECK(c.ahead == 0);
    CHECK(GkClock_Part(&c, 1000) == 0 && GkClock_Part(&c, 1025) == 128);
    CHECK(GkClock_Part(&c, 1050) == 256 && GkClock_Part(&c, 9000) == 256);
    for (n = 0; GkClock_Due(&c, 1500); n++) { }
    CHECK(n == 10);                             /* so much is caught up */
    for (n = 0; GkClock_Due(&c, 2001); n++) { }
    CHECK(n == 1 && c.begun == 2001);           /* and more is let go */
    GkClock_Open(&c, 200, 1000);
    CHECK(GkClock_Part(&c, 1000 + 0x1000000UL) == 256);         /* 4.7 hours in a dialog */
}

/* One tells his steps every two seconds, and it takes 40 ms to get here. */
static void Agree(short percent)
{
    unsigned long told = 0, his_told = 0, ms;
    long mine = 0, his = 0, most = 0, apart;
    GkClock me, him;

    GkClock_Open(&me, 100, 0);
    GkClock_Open(&him, 100, 0);
    for (ms = 0; ms < 120000; ms += 20) {
        const unsigned long my_ms = ms * (unsigned long)percent / 100;

        while (GkClock_Due(&him, ms)) his++;
        while (GkClock_Due(&me, my_ms)) mine++;
        if (ms % 2000 == 0) his_told = (unsigned long)his, told = ms;
        if (ms == told + 40) GkClock_Apart(&me, (long)his_told - mine);
        apart = his > mine ? his - mine : mine - his;
        if (ms > 20000 && apart > most) most = apart;
    }
    CHECK(his >= 1199 && most <= 5);
}

TESTS(Clock)
{
    Pulls();
    Held_Up();
    Agree(80);
    Agree(100);
    Agree(120);
}
