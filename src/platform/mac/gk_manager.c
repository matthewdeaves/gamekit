/* gk_manager.c -- see gk_mac.h. Of the Sound Manager. Apart, so that a program that has
 * music and its own way to the speaker of an SE links no gk_speaker.c and no gk_se.c. */
#include <Sound.h>
#include <Traps.h>
#include "gk_mac.h"

/* Not SndSoundManagerVersion() on a 68k Mac. It returns a 4-byte struct, which
 * the trap leaves on the stack as Pascal does, but which the compiler expects
 * at an address of its own: it leaves no room, and the trap then writes over
 * the first register the caller saved. The same four bytes as a long are safe. */
#if defined(__powerpc__) || defined(__ppc__)
#define MANAGER_VERSION() SndSoundManagerVersion().majorRev
#else
pascal long Version_Long(void) FOURWORDINLINE(0x203C, 0x000C, 0x0008, 0xA800);
#define MANAGER_VERSION() ((Version_Long() >> 24) & 0xFF)
#endif

int GkMac_Manager(void)
{
    return GkMac_Has(_SoundDispatch) && MANAGER_VERSION() >= 3;
}

void GkMac_Command(SndChannelPtr channel, unsigned short what, long at)
{
    SndCommand c;

    c.cmd = what;
    c.param1 = 0;               /* leave-out: the system does not look at it */
    c.param2 = at;
    (void)SndDoImmediate(channel, &c);
}
