/*
 * gk_enter.c -- The very first code of a program for a 68000, before Retro68's own.
 * That copies the program's data through the heap and does not look for room: with too
 * little the player saw a system error, and no main ever ran.
 * cmake/enter.cmake puts it into a game.
 *
 * Nothing is relocated yet: only locals, the Toolbox and resources, no global and no
 * string.
 */
#include <Dialogs.h>
#include <Fonts.h>
#include <LowMem.h>
#include <Memory.h>
#include <Quickdraw.h>
#include <Resources.h>
#include <TextEdit.h>
#include <Windows.h>

#define ALERT 128               /* the game's ALRT: the sentence */
#define ABOVE (32 * 1024L)      /* the most that lies above A5, or is the system's */

/* The one place in the first segment that a program's own file can name */
#ifdef __MACH__                 /* the test on a new Mac, which has no such names */
#define FIRST __attribute__((used, noinline))
#else
#define FIRST __attribute__((section(".relocvars"), used, noinline))
#endif

extern void _start(void);

FIRST static void Say_Too_Small(void)
{
    QDGlobals own;

    InitGraf(&own.thePort);
    InitFonts();
    InitWindows();
    TEInit();
    InitDialogs(NULL);
    InitCursor();
    (void)StopAlert(ALERT, NULL);
    ExitToShell();
}

/* From the heap's start to A5 is what the program has. The least it wants, the last
 * long of its 'SIZE', only MultiFinder looks at. */
/* cppcheck-suppress unusedFunction ; the linker names it */
FIRST void GkEnter(void)
{
    Handle size = GetResource('SIZE', -1);

    if (size != NULL && *size != NULL
        && (long)LMGetCurrentA5() - (long)LMGetApplZone() + ABOVE
                        < ((const short *)*size)[3] * 65536L + ((const unsigned short *)*size)[4]) Say_Too_Small();
    _start();
}
