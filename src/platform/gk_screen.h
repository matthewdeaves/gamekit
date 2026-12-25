/*
 * gk_screen.h -- One picture in the middle of the screen. The game draws into
 * a GkPic of 640 x 480 in 256 colours or, on a black and white or small
 * screen, 512 x 320 in 1 bit, says what it touched, and shows it. Call it from
 * the game's loop alone, never from an interrupt or another thread.
 */
#ifndef GK_SCREEN_H
#define GK_SCREEN_H

#include "gk_dirty.h"
#include "gk_pic.h"

enum { GK_BIG_W = 640, GK_BIG_H = 480, GK_SMALL_W = 512, GK_SMALL_H = 320 };

typedef struct {
    const char *title;
    /* red, green, blue of the 256; 0: the small picture on every screen. The first
     * is white and the last black, as the system wants it, or a Mac is slow. */
    const unsigned char (*colours)[3];
    /* On a plain black and white Mac `out` is the screen's own memory: no
     * buffer, no copy, but what is drawn is seen being drawn, and the pointer
     * must be hidden before. */
    int direct;
} GkScreenAsk;

/* 0: not enough memory, or no 512 x 320 below the menu bar; all is as before.
 * It takes some 310 KB for the large picture, 20 for the small one, and none
 * when `direct` is so. A colour Mac with System 6 gives the small one, unless it
 * has Apple's 32-Bit QuickDraw: a Mac II is black and white there. */
int  GkScreen_Open(const GkScreenAsk *ask, GkPic *out);
/* After a 0, why: a line for the player. After a 1 "", or what he could do to have
 * colours, or to have them faster: for a title or a page of settings. A monitor left
 * at thousands of colours costs a Mac II 336 ms a frame, not 45 (demo/bench-se.txt). */
const char *GkScreen_Why(void);
void GkScreen_Close(void);              /* the screen is as it was */

int  GkScreen_Direct(void);             /* 1: it was asked for, and is so */
void GkScreen_Touched(short x, short y, short w, short h);
void GkScreen_Show(void);               /* what was touched since the last */

/* A part of a picture of the game's own, as deep as `out`, at once: one copy less than
 * through `out`. x and y are where it begins there, `to` its place on the screen, which
 * must be inside; in 1 bit every x and width is a multiple of 16. What `out` holds in that place
 * is not known afterwards: draw it before it is touched. From then on a window that is
 * seen again gives a GK_REDRAW, as without a buffer. */
void GkScreen_Show_From(const GkPic *from, short x, short y, const GkArea *to);

/* Other colours for the numbers the picture has, the 256 as in GkScreenAsk; the
 * list is copied. The next GkScreen_Show shows all of the picture in them; on a
 * screen of 256 colours nothing is copied for it. A small picture stays black and
 * white. */
void GkScreen_Colours(const unsigned char (*colours)[3]);

/* 1: something else is in front: do not draw. 0.4 ms on a Mac SE: once a pass. */
int  GkScreen_Covered(void);
/* The mouse's. A click on the menu bar or another program shows it again: a
 * game that hides it says so in every pass, which costs nothing if it is so.
 * It gives back what was. */
int  GkScreen_Pointer(int show);

#endif
