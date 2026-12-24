/* exit.h -- ExitToShell and the table of traps, pretended. OTHER_TRAP(trap) is
 * what stands there for any other trap, if the test says so before. */
#ifndef FAKE_EXIT_H
#define FAKE_EXIT_H

#include "toolbox.h"

static char sExit;              /* the system's own */
static UniversalProcPtr sTrap = &sExit;
static int sExits, sA5;

#ifndef OTHER_TRAP
#define OTHER_TRAP(trap) NULL
#endif

UniversalProcPtr NGetTrapAddress(unsigned short trap, int type)
{
    CHECK(type == ToolTrap);
    return trap == 0xA9F4 ? sTrap : OTHER_TRAP(trap);
}

void NSetTrapAddress(UniversalProcPtr to, unsigned short trap, int type)
{
    CHECK(trap == 0xA9F4 && type == ToolTrap);
    sTrap = to;
}

UniversalProcPtr NewRoutineDescriptor(ProcPtr p, int kind, int cpu)
{
    CHECK(kind == kPascalStackBased && cpu == 0);
    return (UniversalProcPtr)p;
}

long SetCurrentA5(void) { sA5++; return 0; }

void ExitToShell(void)
{
    if (sTrap == &sExit) sExits++;
    else ((void (*)(void))sTrap)();
}

#endif
