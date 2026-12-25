/* gk_trap.c -- See gk_mac.h. A call that the system has not got stops the Mac. */
#include <Gestalt.h>
#include <Patches.h>
#include <Traps.h>
#include "gk_mac.h"

#define GESTALT 0xA1AD
#define OF_THE_TOOLBOX 0x800    /* in a trap's number */

int GkMac_Has(unsigned short trap)
{
    return NGetTrapAddress(trap, trap & OF_THE_TOOLBOX ? ToolTrap : OSTrap)
        != NGetTrapAddress(_Unimplemented, ToolTrap);
}

long GkMac_Gestalt(OSType what)
{
    long answer;

    return GkMac_Has(GESTALT) && Gestalt(what, &answer) == noErr ? answer : 0;
}
