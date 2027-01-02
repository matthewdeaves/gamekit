/* test_mac_stack.c -- How deep it goes: the real stack, with a floor pretended some way down. */
#include "check.h"
#include "gk_stack.h"
#include "toolbox.h"

#define DEEP 40000L

static char *sLimit, *sBase;

Ptr  GetApplLimit(void) { return sLimit; }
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

TESTS(Mac_Stack)
{
    char here[512];                     /* the base lies in a caller's frame */

    sBase = (char *)(((unsigned long)here + 511) & ~255UL);
    sLimit = sBase - DEEP;
    Depth();
}
