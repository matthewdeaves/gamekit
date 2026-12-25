/*
 * gk_moves1.h -- Cells that move over a 1-bit picture, two ways that beat
 * GkBits1_Cell, each where it is the better one. Both know no clipping: whoever
 * calls has room for 6 bytes of a row, and for all rows. All addresses are even.
 *   GkKeep1: what a cell covers is kept as it is drawn, so that the picture can
 * be mended without being painted anew. For many cells in many places.
 *   GkReady1: a cell shifted once for a place in a word, 12 bytes a row for each
 * place. For few cells that are drawn often and mostly at the same places.
 */
#ifndef GK_MOVES1_H
#define GK_MOVES1_H

#include "gk_bits1.h"

/* The cell is up to 24 pixels wide; its rows are 4 bytes of ink and 4 of mask,
 * without ink outside the mask. `down`, 0 to 15: pixels into the word at `to`. */
typedef struct {
    unsigned char *to;
    const unsigned char *woven;
    unsigned char *kept;        /* gets GK_KEEP1_ROW bytes a row */
    short row;                  /* bytes from a row of `to` to the next */
    short down, rows;           /* rows > 0 */
} GkKeep1;
#define GK_KEEP1_ROW(down) ((down) <= 8 ? 4 : 6)
void GkKeep1_Draw(const GkKeep1 *k);
/* Puts back what it covered: the cell drawn last comes first. */
void GkKeep1_Mend(const GkKeep1 *k);

#define GK_READY1_ROW 12
/* The rows of a cell with a mask, `shift` pixels, 0 to 15, into a word */
void GkReady1_Make(unsigned char *rows, const GkCell1 *cell, short shift);
/* h > 0 of them onto a picture, from `to` on */
void GkReady1_Draw(unsigned char *to, short row, const unsigned char *rows, short h);

#endif
