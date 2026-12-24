/*
 * gk_screen.h -- One picture in the middle of the screen. The game draws into
 * a GkPic of 640 x 480 in 256 colours or, on a black and white or small
 * screen, 512 x 320 in 1 bit, says what it touched, and shows it.
 */
#ifndef GK_SCREEN_H
#define GK_SCREEN_H

#include "gk_pic.h"

typedef struct {
    const char *title;
    const unsigned char (*colours)[3];  /* red, green, blue of the 256 */
    /* On a plain black and white Mac `out` is the screen's own memory: no
     * buffer, no copy, but what is drawn is seen being drawn, and the pointer
     * must be hidden before. */
    int direct;
} GkScreenAsk;

/* 0: not enough memory, or no 512 x 320 below the menu bar; all is as before. */
int  GkScreen_Open(const GkScreenAsk *ask, GkPic *out);
void GkScreen_Close(void);              /* the screen is as it was */

int  GkScreen_Direct(void);             /* it was asked for, and is so */
void GkScreen_Touched(short x, short y, short w, short h);
void GkScreen_Show(void);               /* what was touched since the last */

/* Something else is in front: do not draw. */
int  GkScreen_Covered(void);
void GkScreen_Pointer(int show);        /* the mouse's */

#endif
