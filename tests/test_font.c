/* test_font.c -- Text against letters painted a pixel at a time from the font's
 * table, at every place, in both depths and sizes. */
#include <string.h>
#include "check.h"
#include "gk_font.h"
#include "plain.h"

#define ROW  10                /* bytes: the picture is a part of a wider one */
#define HIGH 20
#define WIDE 60                 /* pixels: the last of a row are not in it ... */
#define ALL  64                 /* ... or are */

static unsigned char *sGot, sWant[HIGH * WIDE];

static void Plain_Letter(const GkPic *p, int x, int y, int c, int ink,
                         int paper, int size)
{
    int i, j;

    if (c < 32 || c > 127) c = '?';
    for (j = 0; j < 8 * size; j++)
        for (i = 0; i < 8 * size; i++) {
            int on = kGkFont[c - 32][j / size] >> (7 - i / size) & 1;

            if (on || paper != GK_NO_PAPER) Dot(p, x + i, y + j, on ? ink : paper);
        }
}

static void One(const char *text, int deep, int x, int y, int ink, int paper,
                int size)
{
    GkPic got, want;
    int wide = !deep && y % 3 == 0 ? ALL : WIDE, bytes, i;

    got.rowBytes = (short)(deep ? WIDE : ROW);
    got.w = (short)wide;
    got.h = HIGH;
    got.deep = (short)deep;
    bytes = All_Of(&got);
    got.bits = sGot + sizeof(sWant) - bytes;        /* up to the edge */
    for (i = 0; i < bytes; i++) got.bits[i] = sWant[i] = (unsigned char)Roll(256);
    want = got;
    want.bits = sWant;
    for (i = 0; text[i]; i++) {
        int at = x + 8 * size * i;

        if (at >= 0 && at + 8 * size <= wide && y >= 0 && y + 8 * size <= HIGH)
            Plain_Letter(&want, at, y, (unsigned char)text[i], ink, paper, size);
    }
    GkFont_Text(&got, (short)x, (short)y, text, (short)ink, (short)paper,
                (short)size);
    CHECK(!memcmp(got.bits, sWant, (size_t)bytes));
}

static void Everywhere(void)
{
    static const short kPaper[4][2] = {
        { GK_BLACK, GK_WHITE }, { GK_WHITE, GK_BLACK },
        { GK_BLACK, GK_NO_PAPER }, { GK_WHITE, GK_NO_PAPER }
    };
    int x, y, way, size, deep;

    for (deep = 0; deep < 2; deep++)
        for (x = -17; x <= ALL; x++)
            for (y = -1; y <= HIGH - 7; y += FEWER > 1 && y != 3 ? 4 : 1)    /* 3 and 4: large ones too */
                for (way = 0; way < 4; way++)
                    for (size = 1; size <= 2; size++)
                        One("W@g~", deep, x, y, kPaper[way][0], kPaper[way][1],
                            size);
}

/* A line longer than any piece it is drawn in, against its letters one by one */
static void Long_Lines(void)
{
    static union { unsigned char at[17 * 84]; short even; } got, want;
    GkPic pic = { 0, 84, 84 * 8, 17, 0 };
    char text[79], one[2];
    short x, i, size;

    for (i = 0; i < 78; i++) text[i] = (char)(32 + Roll(96));
    text[78] = one[1] = 0;
    for (x = 0; x < 64; x++) {
        const short ink = (short)(x & 16 ? GK_WHITE : GK_BLACK);
        const short paper = (short)(x & 32 ? GK_NO_PAPER : GK_BLACK + GK_WHITE - ink);

        for (size = 1; size <= 2; size++) {
            for (i = 0; i < (int)sizeof(got.at); i++) got.at[i] = want.at[i] = (unsigned char)Roll(256);
            pic.bits = got.at;
            GkFont_Text(&pic, (short)(x & 15), 1, text + (size - 1) * 38, ink, paper, size);
            pic.bits = want.at;
            for (i = 0; i < 78 - (size - 1) * 38; i++) {
                one[0] = text[i + (size - 1) * 38];
                GkFont_Text(&pic, (short)((x & 15) + 8 * size * i), 1, one, ink, paper, size);
            }
            CHECK(!memcmp(got.at, want.at, sizeof(got.at)));
        }
    }
}

/* the letter F, by eye: upright, not in a mirror */
static void Way_Up(void)
{
    static const unsigned char kF[8] = {
        0xFE, 0x46, 0x16, 0x1E, 0x16, 0x06, 0x0F, 0x00
    };
    int i, left = 0;

    for (i = 0; i < 7; i++) left += kGkFont['F' - 32][i] & 0xC0 ? 1 : 0;
    CHECK(left == 7);
    CHECK(kGkFont['F' - 32][0] == 0xFE);
    CHECK(kGkFont['F' - 32][5] != kF[5]);       /* 0x06 is the mirror's */
}

TESTS(Font)
{
    int i;

    sGot = Up_To_The_Edge(sizeof(sWant));
    Everywhere();
    CHECK(((unsigned long)kGkFont & 3) == 0);   /* read by longs */
    Long_Lines();
    Way_Up();
    for (i = 0; i < 16; i++) {          /* a short is too short for the right edge */
        One("W@g~", i & 1, 32760 - i, i & 2 ? 0 : 32760, GK_BLACK, GK_WHITE, 1 + (i >> 3));
        One("W@g~", i & 1, 3, 32760, GK_BLACK, GK_WHITE, 1 + (i >> 3));
    }
    One("\x01\x1F \x7F\x80\xFF", 0, 0, 0, GK_BLACK, GK_WHITE, 1);
    One("\x01\x1F \x7F\x80\xFF", 1, 3, 9, 200, 77, 1);
}
