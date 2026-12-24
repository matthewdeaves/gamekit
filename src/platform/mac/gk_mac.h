/*
 * gk_mac.h -- What only a Mac program needs of the platform: its window, for
 * dialogs in front of it; and what the files here tell each other.
 */
#ifndef GK_MAC_H
#define GK_MAC_H

#include <Windows.h>

WindowPtr GkMac_Window(void);

/* From gk_input.c to gk_app.c: the id of the Apple menu, 0: none */
short GkMac_Apple(void);

/* and to gk_screen.c */
void GkMac_Exposed(void);               /* the system wants the window again */
void GkMac_Suspend(int away);           /* another program came or went */
void GkMac_ToPicture(Point *p);         /* from the screen's coordinates */
void GkMac_Mouse(Point *p);             /* where it is now, in the picture's */

#endif
