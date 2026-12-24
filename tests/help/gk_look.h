/*
 * gk_look.h -- Looks at a picture: a pixel, the difference of two, and a file
 * that every image program reads. For tests and the tools that draw a game's
 * pages, not for a game.
 */
#ifndef GK_LOOK_H
#define GK_LOOK_H

#include "gk_dirty.h"                   /* GkArea */
#include "gk_pic.h"

/* Its colour: GK_WHITE or GK_BLACK, or an index in a deep one. */
int  GkLook_Dot(const GkPic *p, int x, int y);

/* How many pixels of the area differ (0: of the whole); *x and *y are then the
 * first of them. Both have the same size and depth. */
long GkLook_Differ(const GkPic *a, const GkPic *b, const GkArea *in, int *x, int *y);

/* A PPM file. rgb: the 256 colours of a deep picture. 0: it cannot be written. */
int  GkLook_Save(const GkPic *p, const unsigned char (*rgb)[3], const char *path);

#endif
