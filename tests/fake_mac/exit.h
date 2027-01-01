/* exit.h -- ExitToShell, pretended, and that the table of traps leads to it. */
#ifndef FAKE_EXIT_H
#define FAKE_EXIT_H

#include "trap_table.h"

static int sExits, sA5;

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
