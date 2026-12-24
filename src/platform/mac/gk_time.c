/* gk_time.c -- see gk_time.h. Ms from PeerChess mac/main.c b16b04a; Micros was
 * in the timing builds of all four games. */
#include <LowMem.h>
#include <Patches.h>
#include <Timer.h>
#include <Traps.h>
#include "gk_time.h"

#define MICROSECONDS 0xA193     /* the trap: from System 7 on */
#define A_TICK 16626UL          /* microseconds */

/* The system's counter itself: TickCount() is a trap, and this is asked for in
 * every pass of a game. */
unsigned long GkTime_Ticks(void)
{
    return LMGetTicks();
}

unsigned long GkTime_Ms(void)
{
    static unsigned long last, ms, rest;
    unsigned long now = LMGetTicks(), thirds;

    thirds = (now - last) * 50 + rest;  /* 60 ticks are 1000 ms */
    last = now;
    ms += thirds / 3;
    rest = thirds % 3;
    return ms;
}

unsigned long GkTime_Micros(void)
{
    static short has;
    UnsignedWide now;

    if (!has) {
        has = (short)(NGetTrapAddress(MICROSECONDS, OSTrap)
                      != NGetTrapAddress(_Unimplemented, ToolTrap) ? 1 : -1);
    }
    /* mull-ignore-next: cxx_lt_to_le, it is never 0 here */
    if (has < 0) return LMGetTicks() * A_TICK;
    Microseconds(&now);
    return now.lo;
}
