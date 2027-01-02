/*
 * gk_buttons.h -- What the buttons of a page do, for a game that draws them: pressed with the
 * mouse, or chosen with the keys. Of gk_extra.
 */
#ifndef GK_BUTTONS_H
#define GK_BUTTONS_H

#include "gk_event.h"

typedef struct { short x, y, w, h, id; } GkButton;      /* id 0: it is off, and does nothing */

typedef struct {
    const GkButton *button;     /* the game's, and it stays there */
    short count;
    short chosen;               /* by the keys, Return takes it; -1: none */
    short held, in;             /* the mouse is down on this one, -1: on none; and still over it */
} GkButtons;

/* A page begins: `chosen` is the one that Return takes, or -1. If the game adds buttons
 * later, it raises `count` itself. */
void GkButtons_Open(GkButtons *b, const GkButton *button, short count, short chosen);

/* Each event of GkInput_Next with GK_MOUSE, or GK_RELEASE never comes. The id of the button
 * that was let go on, or that was chosen when Return or the space bar came; 0: none yet. Tab
 * and the arrows choose the next one that is on. Where two lie on each other the last in
 * the list that is on has it. A game that draws only what changed keeps which were down and
 * which was chosen in its picture: after one event two may look different. */
short GkButtons_Take(GkButtons *b, const GkEvent *e);
#define GK_BUTTON_DOWN(b, i) ((b)->held == (i) && (b)->in)

#endif
