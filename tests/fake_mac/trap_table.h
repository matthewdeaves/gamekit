/* trap_table.h -- The table of traps, pretended. HAS_TRAP(trap): the system has it, if the
 * test says so before. Gestalt there is unless sNoGestalt, and GESTALT(what) is its
 * answer, 0 if it does not know. */
#ifndef FAKE_TRAPS_H
#define FAKE_TRAPS_H

#include "toolbox.h"

static char sExit;              /* the system's own ExitToShell */
static UniversalProcPtr sTrap = &sExit;
static int sNoGestalt;

#ifndef HAS_TRAP
#define HAS_TRAP(trap) 0
#endif
#ifndef GESTALT
#define GESTALT(what) 0L
#endif

UniversalProcPtr NGetTrapAddress(unsigned short trap, int type)
{
    static char here, missing;

    CHECK(type == (trap >= 0xA800 ? ToolTrap : OSTrap));
    if (trap == 0xA9F4) return sTrap;
    if (trap == 0xA1AD) return sNoGestalt ? &missing : &here;
    return HAS_TRAP(trap) ? &here : &missing;
}

OSErr Gestalt(OSType what, long *answer)
{
    const long known = GESTALT(what);

    CHECK(what && !sNoGestalt);
    *answer = known ? known : -1;       /* what is not known has no answer to read */
    return (OSErr)(known ? noErr : -5551);
}

#endif
