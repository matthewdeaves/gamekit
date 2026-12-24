/*
 * gk_leave.c -- see gk_music.h. ExitToShell is patched because everything ends
 * there: Quit, a library that gives up, "Force Quit" of Mac OS and the button
 * of a debugger. The memory of the program is then given away, and an interrupt
 * that still comes for our music would run whatever lies there next. A Mac that
 * stops with a bomb starts anew, and needs nothing from us.
 */
#include <MixedMode.h>
#include <OSUtils.h>
#include <Patches.h>
#include <Processes.h>
#include "gk_music.h"

#define EXIT 0xA9F4             /* the trap */

static UniversalProcPtr sWas, sOurs;    /* sWas NULL: it is as it was */
static void (*sUndo)(void);

static pascal void Leave(void)
{
    (void)SetCurrentA5();
    GkLeave_Close();
    (*sUndo)();
    ExitToShell();
}

void GkLeave_Open(void (*undo)(void))
{
    sUndo = undo;
    if (sOurs == NULL)
        sOurs = (UniversalProcPtr)NewRoutineDescriptor((ProcPtr)Leave,
            kPascalStackBased, GetCurrentArchitecture());
    if (sWas || sOurs == NULL) return;
    sWas = NGetTrapAddress(EXIT, ToolTrap);
    NSetTrapAddress(sOurs, EXIT, ToolTrap);
}

void GkLeave_Close(void)
{
    if (sWas) NSetTrapAddress(sWas, EXIT, ToolTrap);
    sWas = NULL;
}
