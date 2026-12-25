/* test_pic.c -- Filled and framed rectangles against a pixel at a time, in
 * both depths. */
#include <string.h>
#include "check.h"
#include "gk_pic.h"
#include "plain.h"

#define WIDE 70                 /* bytes a row at most: more than a Mac SE's */
#define HIGH 12
#define SIZE (HIGH * WIDE)
#define FAR  800                /* as good as any number beyond the picture */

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

/* As it says, in a picture that ends with the memory and lacks `less` columns. */
static void Compare(int row, int less, int deep, const short *at, int frame)
{
    GkPic got, want;
    const int colour = Roll(deep ? 256 : 2);
    unsigned v = (unsigned)Roll(256);
    int i;

    for (i = 0; i < (int)sizeof(sWant); i++, v += 0x35)
        sGot[i] = sWant[i] = (unsigned char)(v ^ v >> 8);
    got.rowBytes = (short)row;
    got.w = (short)((deep ? row : row * 8) - less);
    got.h = (short)(1 + Roll(HIGH));
    got.deep = (short)deep;
    got.bits = sGot + sizeof(sWant) - All_Of(&got);
    want = got;
    want.bits = sWant + sizeof(sWant) - All_Of(&got);
    Plain(&want, at[0], at[1], at[2] > FAR ? FAR : at[2], at[3] > FAR ? FAR : at[3], colour, frame);
    if (frame) GkPic_Frame(&got, at[0], at[1], at[2], at[3], (short)colour);
    else GkPic_Fill(&got, at[0], at[1], at[2], at[3], (short)colour);
    CHECK(!memcmp(sGot, sWant, sizeof(sWant)));
}

/* far: the right and lower edges are beyond what a short holds */
static void At_Random(int deep, int frame, int far)
{
    const int row = Roll(2) ? 10 : 2 * (1 + Roll(WIDE / 2)), across = deep ? row : row * 8;
    short at[4];

    at[0] = (short)(Roll(across + 20) - 15);
    at[1] = (short)(Roll(20) - 5);
    at[2] = (short)(far ? 32767 : Roll(across + 20));
    at[3] = (short)(far ? 32767 : Roll(16));
    Compare(row, Roll(across), deep, at, frame);
}

/* From any place in a word over any number of them, both colours */
static void Every_Width(void)
{
    short at[4];

    for (at[0] = 0; at[0] < 16; at[0] = (short)(at[0] + (FEWER > 1 ? 5 : 1)))
        for (at[2] = 1; at[2] < WIDE * 8; at[2] = (short)(at[2] + (FEWER > 1 ? 7 : 1))) {
            at[1] = 0;
            at[3] = (short)(1 + Roll(HIGH));
            Compare(WIDE, 0, 0, at, 0);
        }
}

/* Less than nothing, far to the left or above, is nothing. */
static void Backwards(void)
{
    GkPic p;

    memset(sGot, 0, sizeof(sWant));
    memset(sWant, 0, sizeof(sWant));
    p.bits = sGot;
    p.rowBytes = WIDE;
    p.w = WIDE * 8;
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
    for (n = 0; n < 40000 / (FEWER * 5); n++) At_Random(n & 1, n >> 1 & 1, n % 100 > 97);
    Every_Width();
}
