/*
 * gk_mac.h -- What only a Mac program needs of the platform: its window, for
 * dialogs in front of it; and what the files here tell each other.
 */
#ifndef GK_MAC_H
#define GK_MAC_H

#include <Sound.h>
#include <Windows.h>
#include "gk_snd.h"

WindowPtr GkMac_Window(void);

/* From gk_input.c to gk_app.c: 1: the item was the system's, a desk accessory or
 * Edit for one, and it has been done */
int GkMac_System(short menu, short item);

/* and to gk_screen.c */
int  GkMac_Exposed(void);               /* the window is wanted again; 1: by the game */
void GkMac_Mend(void);                  /* after EndUpdate */
void GkMac_Suspend(int away);           /* another program came or went */
void GkMac_ToPicture(Point *p);         /* from the screen's coordinates */
void GkMac_Mouse(Point *p);             /* where it is now, in the picture's */
void GkMac_Bar(int busy);               /* the menu bar comes to the pointer */

/* A fixed address, which the compiler would take for a mistake */
#ifndef LowMem                          /* the tests have their own */
static __inline__ Ptr LowMem(long address)
{
    __asm__ ("" : "+r" (address));
    return (Ptr)address;
}
#endif

/* From gk_input.c to gk_app.c: what GkInput_Meanwhile was given is done once, if anything */
void GkMac_Work(void);

/* From gk_trap.c to all: the system has this trap; and what its Gestalt answers, 0 if
 * it does not know, as before System 6.0.4, where there is no Gestalt */
int GkMac_Has(unsigned short trap);
long GkMac_Gestalt(OSType what);

/* From gk_manager.c to the sounds and the music */
int  GkMac_Manager(void);               /* Sound Manager 3 is here */

/* From gk_channel.c: the one channel for sounds and music, with Sound Manager 3. Each who
 * has opened it closes it, his sounds ended. The larger tick of two holds. 0: it is not there. */
int  GkChannel_Open(short samples);
void GkChannel_Close(void);
/* In place of the voice's last sound. NULL: that one ends. The hum is voice GK_VOICES, a
 * tick and its first sample once more: it goes round. */
void GkChannel_Mix(short voice, const GkSnd *s);

#endif
