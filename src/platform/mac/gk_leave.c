/*
 * gk_leave.c -- see gk_leave.h. From PeerChess mac/leave.c b16b04a. The system
 * keeps a patch of this trap for the program alone, but the memory of the
 * program is given away behind it: an interrupt that still comes for us would
 * run whatever lies there next.
 */
#include <MixedMode.h>
#include <OSUtils.h>
#include <Patches.h>
#include <Processes.h>
#include <stddef.h>
#include "gk_leave.h"

#define EXIT 0xA9F4             /* the trap */
#define MOST 6

static UniversalProcPtr sWas, sOurs;    /* sWas NULL: it is as it was */
static void (*sUndo[MOST])(void);
static short sMany;

static void Put_Back(void)
{
    if (sWas) NSetTrapAddress(sWas, EXIT, ToolTrap);
    sWas = NULL;
}

static pascal void Leave(void)
{
    (void)SetCurrentA5();
    Put_Back();                 /* first: what fails in there leaves too */
    while (sMany > 0) (*sUndo[--sMany])();
    ExitToShell();
}

void GkLeave_Do(void (*undo)(void))
{
    GkLeave_Forget(undo);
    if (sMany < MOST) sUndo[sMany++] = undo;
    if (sOurs == NULL)
        sOurs = (UniversalProcPtr)NewRoutineDescriptor((ProcPtr)Leave,
            kPascalStackBased, GetCurrentArchitecture());
    if (sWas || sOurs == NULL) return;
    sWas = NGetTrapAddress(EXIT, ToolTrap);
    NSetTrapAddress(sOurs, EXIT, ToolTrap);
}

void GkLeave_Forget(void (*undo)(void))
{
    short i, kept = 0;

    for (i = 0; i < sMany; i++)
        if (sUndo[i] != undo) sUndo[kept++] = sUndo[i];
    sMany = kept;
    /* not from under another patch: Leave then has nothing to undo */
    if (sMany == 0 && NGetTrapAddress(EXIT, ToolTrap) == sOurs) Put_Back();
}
