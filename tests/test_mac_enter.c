/* test_mac_enter.c -- A 68000 program's first look at its memory. */
#include "check.h"
#include "toolbox.h"

void GkEnter(void);
void _start(void);

static char sMemory[2048];
static long sRoom;              /* in units of 1024, but for sLess bytes */
static int sLess, sBegun, sBoxes, sLeft, sNone, sUnloaded, sReady;

Ptr LMGetApplZone(void) { return sMemory; }
/* far beyond the 2 KB there are: a number, and never looked at */
Ptr LMGetCurrentA5(void) { return (Ptr)((unsigned long)sMemory + (unsigned long)(sRoom * 1024 - sLess)); }

Handle GetResource(ResType type, short id)
{
    /* flags, 1.5 MB, 384 KB and 9 bytes */
    static short size[5] = { 0x5880, 0x18, 0, 6, 9 };
    static Ptr at = (Ptr)size, empty;

    CHECK(type == 'SIZE' && id == -1);
    if (sUnloaded) return &empty;       /* there, but no room to load it */
    return sNone ? NULL : &at;
}

/* Inside Macintosh's order, for the first box of a program */
static void Next(int step) { CHECK(sReady++ == step); }
void InitGraf(void *port) { Next(port ? 0 : -1); }
void InitFonts(void) { Next(1); }
void InitWindows(void) { Next(2); }
void TEInit(void) { Next(3); }
void InitDialogs(void *resume) { Next(resume ? -1 : 4); }
void InitCursor(void) { Next(5); }

short StopAlert(short id, void *filter)
{
    CHECK(id == 128 && !filter && !sBegun && sReady == 6);
    sBoxes++;
    return 1;
}

void ExitToShell(void) { sLeft++; }             /* and comes back, here alone */
void _start(void) { sBegun++; }                 /* CMake gives it a name that a PC has not */

/* With so much room, does it say that this is too little? */
static int Refused(long room, int less)
{
    sRoom = room;
    sLess = less;
    sBegun = sBoxes = sLeft = sReady = 0;
    GkEnter();
    CHECK(sBegun == 1 && sLeft == sBoxes);
    return sBoxes;
}

TESTS(Mac_Enter)
{
    CHECK(Refused(200, 0) == 1);
    CHECK(Refused(352, -8) == 1);       /* 32 KB may lie above A5 */
    CHECK(Refused(352, -9) == 0);
    CHECK(Refused(4000, 0) == 0);
    sUnloaded = 1;
    CHECK(Refused(1, 0) == 0);
    sUnloaded = 0;
    sNone = 1;
    CHECK(Refused(1, 0) == 0);
}
