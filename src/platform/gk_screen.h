/*
 * gk_screen.h -- One picture in the middle of the screen. The game draws into
 * a GkPic of 640 x 480 in 256 colours or, on a black and white or small
 * screen, 512 x 320 in 1 bit, says what it touched, and shows it. Call it from
 * the game's loop alone, never from an interrupt or another thread.
 */
#ifndef GK_SCREEN_H
#define GK_SCREEN_H

#include "gk_pic.h"

enum { GK_BIG_W = 640, GK_BIG_H = 480, GK_SMALL_W = 512, GK_SMALL_H = 320 };

typedef struct {
    const char *title;
    /* red, green, blue of the 256; 0: the small picture on every screen */
    const unsigned char (*colours)[3];
    /* On a plain black and white Mac `out` is the screen's own memory: no
     * buffer, no copy, but what is drawn is seen being drawn, and the pointer
     * must be hidden before. */
    int direct;
} GkScreenAsk;

/* 0: not enough memory, or no 512 x 320 below the menu bar; all is as before.
 * It takes some 310 KB for the large picture, 20 for the small one, and none
 * when `direct` is so. */
int  GkScreen_Open(const GkScreenAsk *ask, GkPic *out);
const char *GkScreen_Why(void);         /* after a 0: a line for the player */
void GkScreen_Close(void);              /* the screen is as it was */

int  GkScreen_Direct(void);             /* it was asked for, and is so */
void GkScreen_Touched(short x, short y, short w, short h);
void GkScreen_Show(void);               /* what was touched since the last */

/* Something else is in front: do not draw. */
int  GkScreen_Covered(void);
/* The mouse's. A click on the menu bar or another program shows it again: a
 * game that hides it says so in every pass, which costs nothing if it is so. */
void GkScreen_Pointer(int show);

#endif
