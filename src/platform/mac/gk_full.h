/*
 * gk_full.h -- The whole screen on a classic Mac: the menu bar and the
 * monitor's size. gk_screen.h does all this by itself; here for a game with
 * windows of its own, and around dialogs. Mac only.
 */
#ifndef GK_FULL_H
#define GK_FULL_H

/* What became of 640 x 480 in 256 colours: the monitor has no more than that size (0),
 * was switched, stays larger, or refused and stays as it was */
enum { GK_FULL_SMALL, GK_FULL_SWITCHED, GK_FULL_NONE, GK_FULL_FAILED };

/* On a colour screen: takes that size if the monitor surely shows it, hides
 * the menu bar and the Control Strip. */
int  GkFull_Enter(void);
void GkFull_Leave(void);                /* all as it was */

void GkFull_MenuBar(int show);          /* for a dialog, or another program */
void GkFull_Bar(int show);              /* the same, but the Control Strip stays away */
void GkFull_Keep(void);                 /* the Control Strip came back: away */

#endif
