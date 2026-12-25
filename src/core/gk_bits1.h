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

/* A cell with its shifting done once: twice the speed of the above at the start
 * and the middle of a word, where a tile of 24 lies, and still faster elsewhere.
 * For what is drawn often: it takes 16 bytes a row. */
typedef struct {
    GkCell1 cell;               /* as it came: drawn so where it is cut */
    short first, rows;          /* those that have anything in them */
    const unsigned int *at0, *at8;  /* a row is two longs: what stays, what comes */
} GkPacked1;

#define GK_PACK1_W 24           /* the widest cell that can be packed */
#define GK_PACK1_H 36           /* and the highest */
#define GK_PACK1_LONGS(h) (4L * (h))    /* the room for one */

/* The room and the cell's bytes stay where they are as long as it is drawn. */
void GkBits1_Pack(GkPacked1 *to, const GkCell1 *cell, unsigned int *room);
/* The same pixels as GkBits1_Cell(to, x, y, &packed->cell). */
void GkBits1_Packed(const GkPic *to, short x, short y, const GkPacked1 *packed);

/* Copies bytes [first, end) of so many rows from the same places in another
 * picture, as when a buffer goes to the screen. */
void GkBits1_Copy(unsigned char *to, short toRow, const unsigned char *from,
                  short fromRow, short first, short end, short rows);

#endif
