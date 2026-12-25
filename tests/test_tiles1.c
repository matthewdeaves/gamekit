/* test_tiles1.c -- Tiles copied by a grid, against a byte at a time. */
#include <string.h>
#include "check.h"
#include "gk_tiles1.h"

#define SIDE 24
#define ROWS 3
#define MOST 64                 /* bytes a row */
#define SIZE (MOST * SIDE * ROWS)

static union { unsigned char at[SIZE]; short even; } sFrom, sGot, sWant;

/* One in `few` tiles is copied; `shown`: by the way for the screen. */
static void One(int toRow, int fromRow, int columns, int rows, int few, int shown)
{
    unsigned short grid[ROWS];
    int i, x, y;

    memset(grid, 0, sizeof(grid));
    for (i = 0; i < SIZE; i++) {
        sFrom.at[i] = (unsigned char)Roll(256);
        sGot.at[i] = sWant.at[i] = shown ? sFrom.at[i] : (unsigned char)Roll(256);
    }
    for (y = 0; y < ROWS; y++)
        for (x = 0; x < columns; x++) {
            if (Roll(few)) continue;
            grid[y] |= (unsigned short)(1U << x);
            for (i = 0; i < SIDE * 3; i++) {
                int to = (y * SIDE + i / 3) * toRow + x * 3 + i % 3;

                if (y >= rows) continue;
                if (shown) sGot.at[to] ^= 0x5A;
                sWant.at[to] = sFrom.at[(y * SIDE + i / 3) * fromRow + x * 3 + i % 3];
            }
        }
    if (shown) GkTiles1_Show(sGot.at, sFrom.at, grid, (short)rows);
    else GkTiles1_Copy(sGot.at, (short)toRow, sFrom.at, (short)fromRow, grid, (short)rows);
    CHECK(memcmp(sGot.at, sWant.at, SIZE) == 0);
}

TESTS(Tiles1)
{
    int n;

    for (n = 0; n < 2000 / (FEWER * 2); n++) {
        int columns = 1 + Roll(16), least = (columns * 3 + 1) / 2;

        One(2 * (least + Roll(33 - least)), 2 * (least + Roll(33 - least)), columns,
            Roll(ROWS + 1), 1 + Roll(4), 0);
        One(MOST, MOST, columns, Roll(ROWS + 1), 1 + Roll(4), 1);
    }
}
