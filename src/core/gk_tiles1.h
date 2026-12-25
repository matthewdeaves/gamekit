/*
 * gk_tiles1.h -- Tiles of 24 x 24 pixels in 1 bit, the size a Mac SE's picture
 * has for them: 3 bytes a row, so that every other one starts at an odd address.
 * Which ones is a grid, bit c of a number for column c of each row of tiles.
 */
#ifndef GK_TILES1_H
#define GK_TILES1_H

/* Copies the tiles from the same places in another picture, to the byte. */
void GkTiles1_Copy(unsigned char *to, short toRow, const unsigned char *from,
                   short fromRow, const unsigned short *grid, short rows);

/* The same where both pictures have 64 bytes a row and already agree on what
 * lies beside these tiles, as when a buffer goes to the screen: a third faster,
 * for up to one byte on either side goes with it. */
void GkTiles1_Show(unsigned char *to, const unsigned char *from,
                   const unsigned short *grid, short rows);

#endif
