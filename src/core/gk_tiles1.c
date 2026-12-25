/* gk_tiles1.c -- see gk_tiles1.h. Copy_Tiles and Show_Tiles from FuseBots
 * src/blit1.c 184ffa1. For a 68000 it is in gk_tiles1_68000.S. */
#include "gk_bits1.h"
#include "gk_tiles1.h"

#if !defined(__GNUC__) || !defined(__mc68000__)
#define SIDE 24

void GkTiles1_Copy(unsigned char *to, short toRow, const unsigned char *from,
                   short fromRow, const unsigned short *grid, short rows)
{
    for (; rows > 0; rows--, to += (long)toRow * SIDE, from += (long)fromRow * SIDE) {
        unsigned left = *grid++;
        short at;

        for (at = 0; left; left >>= 1, at = (short)(at + 3))
            if (left & 1) GkBits1_Copy(to, toRow, from, fromRow, at, (short)(at + 3), SIDE);
    }
}

void GkTiles1_Show(unsigned char *to, const unsigned char *from,
                   const unsigned short *grid, short rows)
{
    GkTiles1_Copy(to, 64, from, 64, grid, rows);
}
#endif
