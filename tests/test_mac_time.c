/* test_mac_time.c -- The Mac's clock over a pretended Toolbox. */
#include "check.h"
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

TESTS(Mac_Time)
{
    Milliseconds();
#ifdef OLD_MAC
    Microtime(1);
#else
    Microtime(0);
#endif
}
