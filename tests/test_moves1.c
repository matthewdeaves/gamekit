/* test_moves1.c -- Both ways of moving a cell against GkBits1_Cell, which has a
 * test of its own; and that a mended picture is what it was. */
#include <string.h>
#include "check.h"
#include "gk_moves1.h"
#include "gk_wire.h"

#define ROW 10
#define HIGH 40
#define MOST 36                 /* rows of a cell */
#define SIZE (ROW * HIGH)

static union { unsigned char at[SIZE]; short even; } sGot, sWant, sBefore;
static union { unsigned char at[MOST * 8]; short even; } sCell;
static unsigned short sKept[(MOST + 1) * 3], sRows[(MOST + 1) * GK_READY1_ROW / 2];

/* As the packs of the games have it: no ink outside the mask, none outside w */
static void Make_Cell(short w)
{
    GkWire to;
    int i;

    GkWire_Open(&to, sCell.at, sizeof(sCell));
    for (i = 0; i < MOST; i++) {
        const unsigned int mask = ((unsigned)Roll(65536) << 16 | (unsigned)Roll(65536)) & 0xFFFFFFFFU << (32 - w);

        GkWire_Put32(&to, mask & ((unsigned)Roll(65536) << 16 | (unsigned)Roll(65536)));
        GkWire_Put32(&to, mask);
    }
}

/* `most` rows of kept or ready ones were written, and none after them */
static void One(short x, short y, short w, short h)
{
    const GkPic want = { sWant.at, ROW, ROW * 8, HIGH, 0 };
    unsigned char *to = sGot.at + y * ROW + (x >> 4) * 2;
    const short down = (short)(x & 15);
    GkKeep1 k;
    GkCell1 c;
    int i;

    Make_Cell(w);
    for (i = 0; i < SIZE; i++) sBefore.at[i] = (unsigned char)Roll(256);
    memcpy(sWant.at, sBefore.at, SIZE);
    memcpy(sGot.at, sBefore.at, SIZE);
    c.bits = sCell.at;
    c.mask = sCell.at + 4;
    c.step = 8;
    c.w = w;
    c.h = h;
    GkBits1_Cell(&want, x, y, &c);
    if (w <= 24) {
        const int end = h * GK_KEEP1_ROW(down) / 2;

        k.to = to;
        k.woven = sCell.at;
        k.kept = (unsigned char *)sKept;
        k.row = ROW;
        k.down = down;
        k.rows = h;
        sKept[end] = 0x5A5A;
        GkKeep1_Draw(&k);
        CHECK(memcmp(sGot.at, sWant.at, SIZE) == 0);
        CHECK(sKept[end] == 0x5A5A);
        GkKeep1_Mend(&k);
        CHECK(memcmp(sGot.at, sBefore.at, SIZE) == 0);
    }
    sRows[h * GK_READY1_ROW / 2] = 0x5A5A;
    GkReady1_Make((unsigned char *)sRows, &c, down);
    GkReady1_Draw(to, ROW, (const unsigned char *)sRows, h);
    CHECK(memcmp(sGot.at, sWant.at, SIZE) == 0);
    CHECK(sRows[h * GK_READY1_ROW / 2] == 0x5A5A);
}

TESTS(Moves1)
{
    short x, h, n;

    for (x = 0; x < 32; x++)
        for (h = 1; h <= MOST; h++)
            if (!Roll(FEWER)) One(x, (short)Roll(HIGH - h + 1), (short)(1 + Roll(32)), h);
    for (n = 0; n < 16; n++) One(n, 1, 24, (short)(1 + n));
}
