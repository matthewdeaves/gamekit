/* gk_stack.c -- see gk_stack.h. Make from Deep Ping mac/main.c 8a3c798, the
 * rest from PeerChess mac/stack.c 7443e67. */
#include <LowMem.h>
#include <Memory.h>
#include "gk_stack.h"

#define PATTERN 0xC4E55C4EU
#define ABOVE_LIMIT 16          /* the Memory Manager writes just over it */
#define BELOW_ME 512            /* for this function and interrupts in it */

typedef unsigned int Cell;      /* 4 bytes */

static Cell *Floor(void)
{
    return (Cell *)(((unsigned long)GetApplLimit() + ABOVE_LIMIT + 3) & ~3UL);
}

void GkStack_Make(long bytes)
{
    char *base = (char *)LMGetCurStackBase();

    /* mull-ignore-next: cxx_lt_to_le, to where it is */
    if (base - (char *)GetApplLimit() < bytes) SetApplLimit(base - bytes);
    MaxApplZone();
}

long GkStack_Size(void)
{
    return (long)((char *)LMGetCurStackBase() - (char *)Floor());
}

void GkStack_Fill(void)
{
    volatile char here;
    Cell *p = Floor(), *end = (Cell *)(((unsigned long)&here - BELOW_ME) & ~3UL);

    while (p < end) *p++ = PATTERN;             /* mull-ignore: cxx_lt_to_le, 4 of BELOW_ME */
}

long GkStack_Used(long *written)
{
    const Cell *p = Floor(), *base = (const Cell *)LMGetCurStackBase(), *low;

    /* mull-ignore-next: cxx_lt_to_le, only if nothing at all was used */
    while (p < base && *p == PATTERN) p++;
    for (low = p, *written = 0; p < base; p++)
        if (*p != PATTERN) *written += (long)sizeof(Cell);
    return (long)((const char *)base - (const char *)low);
}
