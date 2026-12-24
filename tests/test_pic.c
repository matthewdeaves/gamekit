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

/* far: the right and lower edges are beyond what a short holds */
static void One(int deep, int frame, int far)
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
    if (far) w = h = 32767;
    want = got;
    want.bits = sWant + SIZE;
    Plain(&want, x, y, far ? 200 : w, far ? 200 : h, colour, frame);
    if (frame) GkPic_Frame(&got, (short)x, (short)y, (short)w, (short)h, (short)colour);
    else GkPic_Fill(&got, (short)x, (short)y, (short)w, (short)h, (short)colour);
    CHECK(!memcmp(sGot, sWant, sizeof(sWant)));
}

/* Less than nothing, far to the left or above, is nothing. */
static void Backwards(void)
{
    GkPic p;

    memset(sGot, 0, sizeof(sWant));
    memset(sWant, 0, sizeof(sWant));
    p.bits = sGot;
    p.rowBytes = ROW;
    p.w = ROW * 8;
    p.h = HIGH;
    p.deep = 0;
    GkPic_Fill(&p, -32760, 0, -100, 5, GK_BLACK);
    GkPic_Fill(&p, 0, -32760, 5, -100, GK_BLACK);
    CHECK(!memcmp(sGot, sWant, sizeof(sWant)));
}

TESTS(Pic)
{
    int n;

    sGot = Up_To_The_Edge(sizeof(sWant));
    Backwards();
    for (n = 0; n < 40000 / (FEWER * FEWER); n++) One(n & 1, n >> 1 & 1, n % 100 > 97);
}
