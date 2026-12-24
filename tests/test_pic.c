/* test_pic.c -- Filled and framed rectangles against a pixel at a time, in
 * both depths. */
#include <string.h>
#include "check.h"
#include "gk_pic.h"
#include "plain.h"

#define ROW  10
#define HIGH 12
#define SIZE (HIGH * ROW)

static unsigned char *sGot, sWant[2 * SIZE];    /* rows above it, none below */

static void Plain(const GkPic *p, int x, int y, int w, int h, int colour,
                  int frame)
{
    int i, j;

    for (j = 0; j < h; j++)
        for (i = 0; i < w; i++)
            if (!frame || !i || !j || i == w - 1 || j == h - 1)
                Dot(p, x + i, y + j, colour);
}

static void One(int deep, int frame)
{
    GkPic got, want;
    int x = Roll(100) - 15, y = Roll(20) - 5, w = Roll(100), h = Roll(16);
    int colour = Roll(deep ? 256 : 2), i;

    for (i = 0; i < (int)sizeof(sWant); i++)
        sGot[i] = sWant[i] = (unsigned char)Roll(256);
    got.bits = sGot + SIZE;
    got.rowBytes = ROW;
    got.w = (short)(1 + Roll(deep ? ROW : ROW * 8));
    got.h = (short)(1 + Roll(HIGH));
    got.deep = (short)deep;
    if (deep) x = x / 8, w = w / 8;
    want = got;
    want.bits = sWant + SIZE;
    Plain(&want, x, y, w, h, colour, frame);
    if (frame) GkPic_Frame(&got, (short)x, (short)y, (short)w, (short)h, (short)colour);
    else GkPic_Fill(&got, (short)x, (short)y, (short)w, (short)h, (short)colour);
    if (!frame || (w > 0 && h > 0)) CHECK(!memcmp(sGot, sWant, sizeof(sWant)));
}

TESTS(Pic)
{
    int n;

    sGot = Up_To_The_Edge(sizeof(sWant));
    for (n = 0; n < 40000 / (FEWER * FEWER); n++) One(n & 1, n >> 1 & 1);
}
