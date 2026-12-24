/* test_mac_time.c -- The Mac's clock and stack over a pretended Toolbox. */
#include "check.h"
#include "gk_stack.h"
#include "gk_time.h"
#include "toolbox.h"

/* ---- The clock ---- */

static UInt32 sTicks, sMicros;
static int sOld;                        /* a Mac without the trap */

UInt32 LMGetTicks(void) { return sTicks; }

UniversalProcPtr NGetTrapAddress(unsigned short trap, int type)
{
    static char here, missing;

    CHECK(type == (trap == 0xA193 ? OSTrap : ToolTrap));
    return trap == _Unimplemented || sOld ? &missing : &here;
}

void Microseconds(UnsignedWide *now)
{
    CHECK(!sOld);
    now->hi = 7;
    now->lo = sMicros;
}

/* Thirds of a millisecond are not lost, however often it is asked. */
static void Milliseconds(void)
{
    unsigned long from, last, now;
    int i, steady = 1;

    sTicks = 1000;
    last = from = GkTime_Ms();
    for (i = 0; i < 600; i++) {
        sTicks++;
        now = GkTime_Ms();
        steady &= now - last == 16 || now - last == 17;
        last = now;
    }
    CHECK(steady);
    CHECK(last - from == 10000);
    sTicks += 6000;
    CHECK(GkTime_Ms() - last == 100000);
    CHECK(GkTime_Ticks() == 7600);
}

/* which of the two a Mac has is asked once; a test run is one kind of Mac */
static void Microtime(int old)
{
    unsigned long from;

    sOld = old;
    sMicros = 5000;
    sTicks = 100;
    from = GkTime_Micros();
    sMicros += 123;
    sTicks += 2;
    CHECK(GkTime_Micros() - from == (old ? 33252UL : 123UL));
}

/* ---- The stack: the real one, with a floor pretended some way down ---- */

#define DEEP 40000L

static char *sLimit, *sBase;
static int sZone;

Ptr  GetApplLimit(void) { return sLimit; }
void SetApplLimit(void *limit) { CHECK(!sZone); sLimit = (char *)limit; }
void MaxApplZone(void) { sZone = 1; }
Ptr  LMGetCurStackBase(void) { return sBase; }

static __attribute__((noinline)) int Go_Down(int bytes)
{
    volatile char used[6000];

    used[0] = 1;
    while (--bytes > 0) used[bytes] = 1;
    return used[0];
}

static __attribute__((noinline)) void Depth(void)
{
    long written, all, before;

    CHECK(GkStack_Size() == DEEP - 16);
    GkStack_Fill();
    before = GkStack_Used(&written);
    CHECK(before < 5000 && written <= before);
    (void)Go_Down(6000);
    all = GkStack_Used(&written);
    CHECK(all >= 6000 && all < 15000);
    CHECK(written >= 6000 && written <= all);
    sLimit[20] ^= 1;                    /* one byte, all the way down */
    CHECK(GkStack_Used(&written) == GkStack_Size() - 4 + (long)((unsigned long)sLimit & 3));
    CHECK(written < 15000);
}

static __attribute__((noinline)) void Stack(void)
{
    char here[512];                     /* the base lies in a caller's frame */

    sBase = (char *)(((unsigned long)here + 511) & ~255UL);
    sLimit = sBase - 100;
    GkStack_Make(DEEP);
    CHECK(sZone && sBase - sLimit == DEEP);
    Depth();
    sZone = 0;
    GkStack_Make(DEEP / 2);             /* never less than it had */
    CHECK(sZone && sBase - sLimit == DEEP);
}

TESTS(Mac_Time)
{
    Milliseconds();
#ifdef OLD_MAC
    Microtime(1);
#else
    Microtime(0);
#endif
    Stack();
}
