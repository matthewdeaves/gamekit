/*
 * gk_mac.h -- What only a Mac program needs of the platform: its window, for
 * dialogs in front of it; and what the files here tell each other.
 */
#ifndef GK_MAC_H
#define GK_MAC_H

#include <Windows.h>
#include "gk_snd.h"

WindowPtr GkMac_Window(void);

/* From gk_input.c to gk_app.c: the id of the Apple menu, 0: none */
short GkMac_Apple(void);

/* and to gk_screen.c */
void GkMac_Exposed(void);               /* the system wants the window again */
void GkMac_Suspend(int away);           /* another program came or went */
void GkMac_ToPicture(Point *p);         /* from the screen's coordinates */
void GkMac_Mouse(Point *p);             /* where it is now, in the picture's */

/* A fixed address, which the compiler would take for a mistake */
#ifndef LowMem                          /* the tests have their own */
static __inline__ Ptr LowMem(long address)
{
    __asm__ ("" : "+r" (address));
    return (Ptr)address;
}
#endif

/* From gk_speaker.c to the music */
int GkMac_Manager(void);                /* Sound Manager 3 is here */
/* The music has the driver of an old Mac: effects are lent to it, one at a
 * time, and it plays them itself. What is `length` 0 is over. */
void GkMac_Lend(int on);
volatile GkSnd *GkMac_Lent(void);

#endif
