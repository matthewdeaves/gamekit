/* odd.c -- Of the simulator: a long at an odd address, as a 68020 takes it. */
#include "check.h"

static unsigned char sBytes[8] = { 0, 1, 2, 3, 4, 5, 6, 7 };

TESTS(Odd)
{
    unsigned char *volatile at = sBytes + 1;
    unsigned long got;

    __asm__("move.l (%1),%0" : "=d" (got) : "a" (at) : "memory");
    CHECK(got == 0x01020304UL);
    __asm__("move.l %0,2(%1)" : : "d" (got), "a" (at) : "memory");
    CHECK(sBytes[3] == 1 && sBytes[6] == 4 && sBytes[7] == 7);
}
