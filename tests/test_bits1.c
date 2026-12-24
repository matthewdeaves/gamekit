/* test_bits1.c -- The fast cells and copies against a pixel, or a byte, at a
 * time, at random places, sizes and clips. */
#include <string.h>
#include "check.h"
#include "gk_bits1.h"
#include "plain.h"

#define ROW   12                /* bytes: 96 pixels */
#define HIGH  40
#define GUARD 4                 /* rows above */
#define STEP  8                 /* a cell's mask and picture woven together */
#define CELL_HIGH 36
#define LINES 9                 /* rows of a copy: more than two turns of four */

static unsigned char *sGot;     /* no row after the picture: a forbidden page */
static unsigned char sWant[(HIGH + GUARD) * ROW];
static unsigned char sArt[CELL_HIGH * STEP];

static int Is_Set(const unsigned char *row, int x)
{
    return row[x >> 3] >> (7 - (x & 7)) & 1;
}

/* What GkBits1_Cell has to do, and nothing else. */
static void Plain_Cell(const GkPic *to, int x, int y, const GkCell1 *c)
{
    int r, i;

    for (r = 0; r < c->h; r++)
        for (i = 0; i < c->w; i++)
            if (!c->mask || Is_Set(c->mask + r * c->step, i))
                Dot(to, x + i, y + r, Is_Set(c->bits + r * c->step, i));
}

static void Noise(unsigned char *p, int n)
{
    while (n-- > 0) *p++ = (unsigned char)Roll(256);
}

static void One_Cell(int x, int y, int w, int h, int wide, int high, int masked)
{
    GkPic got, want;
    GkCell1 c;
    int r;

    Noise(sArt, (int)sizeof(sArt));
    for (r = 0; r < CELL_HIGH; r++)             /* rows with nothing in them */
        if (Roll(5) == 0) memset(sArt + r * STEP, 0, 4);
    Noise(sGot, (int)sizeof(sWant));
    memcpy(sWant, sGot, sizeof(sWant));
    got.bits = sGot + GUARD * ROW;
    got.rowBytes = ROW;
    got.w = (short)wide;
    got.h = (short)high;
    got.deep = 0;
    want = got;
    want.bits = sWant + GUARD * ROW;
    c.mask = masked ? sArt : 0;
    c.bits = sArt + 4;
    c.step = STEP;
    c.w = (short)w;
    c.h = (short)h;
    GkBits1_Cell(&got, (short)x, (short)y, &c);
    Plain_Cell(&want, x, y, &c);
    CHECK(memcmp(sGot, sWant, sizeof(sWant)) == 0);
}

static void Cells_At_Random(void)
{
    int n;

    for (n = 0; n < 60000 / (FEWER * FEWER); n++)
        One_Cell(Roll(150) - 40, Roll(80) - 38, 1 + Roll(32),
                 1 + Roll(CELL_HIGH), 1 + Roll(ROW * 8), 1 + Roll(HIGH),
                 Roll(4));
}

/* Every x for the widths that games use, whole and cut at the right. */
static void Cells_Everywhere(void)
{
    static const short kWide[4] = { 8, 16, 24, 32 };
    int x, i, masked;

    for (x = -33; x <= ROW * 8; x++)
        for (i = 0; i < 4; i++)
            for (masked = 0; masked < 2; masked++) {
                One_Cell(x, 3, kWide[i], 5, x & 1 ? ROW * 8 : 80, HIGH, masked);
                if (FEWER > 1) continue;        /* no forbidden page there */
                One_Cell(x, HIGH - 3, kWide[i], 5, ROW * 8, HIGH, masked);
            }
}

static void One_Copy(int toRow, int fromRow, int first, int end, int rows)
{
    static unsigned char from[LINES * 48];
    int i, bad = 0;

    Noise(sGot, LINES * 48);
    Noise(from, LINES * 48);
    memcpy(sWant, sGot, LINES * 48);
    GkBits1_Copy(sGot, (short)toRow, from, (short)fromRow, (short)first,
                 (short)end, (short)rows);
    for (i = 0; i < LINES * toRow; i++) {
        int x = i % toRow, y = i / toRow;

        bad += sGot[i] != (y < rows && x >= first && x < end
                           ? from[y * fromRow + x] : sWant[i]);
    }
    CHECK(bad == 0);
}

/* Every start and end of a row, the two sides with rows of their own. */
static void Copies(void)
{
    int toRow, fromRow, first, end;

    for (toRow = 4; toRow <= 48; toRow += FEWER > 1 ? 14 : 2)
        for (fromRow = 6; fromRow <= 48; fromRow += 6)
            for (first = 0; first <= toRow && first <= fromRow; first++)
                for (end = first - 1; end <= toRow && end <= fromRow; end++)
                    One_Copy(toRow, fromRow, first, end, Roll(LINES + 1));
}

TESTS(Bits1)
{
    sGot = Up_To_The_Edge(sizeof(sWant));
    Cells_At_Random();
    Cells_Everywhere();
    Copies();
}
