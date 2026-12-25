/*
 * gk_bits1.h -- Cells and copies in 1-bit pictures, as fast as a Mac SE can.
 * See gk_pic.h for what the bytes mean. Pictures and cells start at even
 * addresses and their rows are an even number of bytes apart, so a 68000 never
 * sees an odd access.
 */
#ifndef GK_BITS1_H
#define GK_BITS1_H

#include "gk_pic.h"

/* A picture w <= 32 pixels wide with a mask, or a column of a wider one. Of
 * every row 4 bytes are read, whatever w is. bits and mask may be woven into
 * each other: `step` is the bytes from a row to the next in both. */
typedef struct {
    const unsigned char *bits;
    const unsigned char *mask;  /* a set bit is drawn; 0: every pixel is */
    short step;
    short w, h;
} GkCell1;

/* Draws it at any x and y, clipped at every side. */
void GkBits1_Cell(const GkPic *to, short x, short y, const GkCell1 *cell);

/* Copies bytes [first, end) of so many rows from the same places in another
 * picture, as when a buffer goes to the screen. */
void GkBits1_Copy(unsigned char *to, short toRow, const unsigned char *from,
                  short fromRow, short first, short end, short rows);

#endif
