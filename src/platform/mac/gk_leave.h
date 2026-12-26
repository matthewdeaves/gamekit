/*
 * gk_leave.h -- What must be undone whichever way the program ends: Quit, a
 * library that gives up, "Force Quit" of Mac OS, the button of a debugger. They
 * all pass ExitToShell, and not the end of main. The sound and the menu bar see
 * to themselves; a game gives what an interrupt still calls, as its network.
 * After a bomb the Mac starts anew, and needs nothing from us. Mac only.
 */
#ifndef GK_LEAVE_H
#define GK_LEAVE_H

/* The last one given is called first. Four are GameKit's own; two more fit.
 * What does not fit, or finds no memory, is not undone. */
void GkLeave_Do(void (*undo)(void));
void GkLeave_Forget(void (*undo)(void));    /* it is done, or was never given */

#endif
