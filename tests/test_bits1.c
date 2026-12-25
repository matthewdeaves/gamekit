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
#define COPY_WIDE 132           /* bytes: more than two Mac SE screens */
#define COPY_DEEP 258           /* a colour Mac's row, which has a way of its own */
#define COPY_SIZE (LINES * COPY_DEEP)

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

/* Bytes without a multiplication or a division each: a simulator is slow. */
static void Noise(unsigned char *p, int n)
{
    unsigned v = (unsigned)Roll(32768) + 1;

    for (; n > 0; n--) {
        v = v >> 1 ^ (v & 1 ? 0xB400U : 0);
        *p++ = (unsigned char)(v ^ v >> 8);
    }
}

/* The picture, of which `got` has the size and the rows, ends with the memory: where
 * it is narrower than its rows, it is a part of a larger one. */
static void One_Cell(GkPic got, int x, int y, int w, int h, int masked)
{
    GkPic want;
    GkCell1 c;
    int r;

    Noise(sArt, (int)sizeof(sArt));
    for (r = 0; r < CELL_HIGH; r++)             /* rows with nothing in them */
        if (Roll(5) == 0) memset(sArt + r * STEP, 0, 4);
    if (Roll(4) == 0) memset(sArt, 0, (size_t)(Roll(CELL_HIGH + 1) * STEP));
    r = Roll(4) ? 0 : Roll(CELL_HIGH + 1);
    memset(sArt + (CELL_HIGH - r) * STEP, 0, (size_t)(r * STEP));
    Noise(sGot, (int)sizeof(sWant));
    memcpy(sWant, sGot, sizeof(sWant));
    got.bits = sGot + sizeof(sWant) - All_Of(&got);
    want = got;
    want.bits = sWant + sizeof(sWant) - All_Of(&got);
    c.mask = masked ? sArt : 0;
    c.bits = sArt + 4;
    c.step = STEP;
    c.w = (short)w;
    c.h = (short)h;
    GkBits1_Cell(&got, (short)x, (short)y, &c);
    Plain_Cell(&want, x, y, &c);
    CHECK(memcmp(sGot, sWant, sizeof(sWant)) == 0);
}

static GkPic Shape(int wide, int high, int row)
{
    GkPic pic;

    pic.bits = 0;
    pic.w = (short)wide;
    pic.h = (short)high;
    pic.rowBytes = (short)row;
    pic.deep = 0;
    return pic;
}

static void Cells_At_Random(void)
{
    int n;

    for (n = 0; n < 60000 / (FEWER * FEWER); n++) {
        int row = Roll(2) ? ROW : 2 + 2 * Roll(ROW / 2);

        One_Cell(Shape(1 + Roll(row * 8), 1 + Roll(HIGH), row), Roll(row * 8 + 54) - 40,
                 Roll(80) - 38, 1 + Roll(32), 1 + Roll(CELL_HIGH), Roll(4));
    }
}

/* Every x for the widths that games use, whole and cut at the right. */
static void Cells_Everywhere(void)
{
    static const short kWide[4] = { 8, 16, 24, 32 };
    int x, i, masked;

    for (x = -33; x <= ROW * 8; x++)
        for (i = 0; i < 4; i++)
            for (masked = 0; masked < 2; masked++) {
                One_Cell(Shape(x & 1 ? ROW * 8 : 80, HIGH, ROW), x, 3, kWide[i], 5, masked);
                One_Cell(Shape(ROW * 8, HIGH, ROW), x, HIGH - 3, kWide[i], 5, masked);
                /* its last row is the memory's, and nothing is cut below */
                One_Cell(Shape(ROW * 8, HIGH, ROW), x, HIGH - 5, kWide[i], 5, masked);
            }
    for (x = 0; x < 48; x++) One_Cell(Shape(48 * 8, 8, 48), x, 1, 24, 5, 1);    /* a wide one */
}

/* Every place in a narrow part of a larger picture */
static void Cells_In_A_Part(void)
{
    int part, x, w;

    for (part = 8; part <= 72; part += 8)
        for (x = -32; x <= part; x++)
            for (w = 8; w <= 32; w += 8) One_Cell(Shape(part, 8, ROW), x, 5, w, 5, Roll(2));
}

/* Less than nothing, as far away as a short can say */
static void Cells_Of_Nothing(void)
{
    static const short kFar[3] = { -32768, 0, 32767 };
    int i;

    for (i = 0; i < 81; i++) One_Cell(Shape(ROW * 8, HIGH, ROW), kFar[i % 3], kFar[i / 3 % 3],
                                      i / 9 % 3 - 1, i / 27 - 1, i & 1);
}

static void One_Copy(int toRow, int fromRow, int first, int end, int rows)
{
    static union { unsigned char at[COPY_SIZE]; short even; } from, got, want;
    const int size = LINES * (toRow > fromRow ? toRow : fromRow);
    int y;

    Noise(got.at, size);
    Noise(from.at, size);
    memcpy(want.at, got.at, (size_t)size);
    GkBits1_Copy(got.at, (short)toRow, from.at, (short)fromRow, (short)first,
                 (short)end, (short)rows);
    for (y = 0; y < rows && end > first; y++)
        memcpy(want.at + y * toRow + first, from.at + y * fromRow + first, (size_t)(end - first));
    CHECK(memcmp(got.at, want.at, (size_t)size) == 0);
}

/* Every start and end of a row, the two sides with rows of their own. */
static void Copies(void)
{
    static const short kRow[] = { 4, 6, 18, 34, 50, 64, COPY_WIDE };
    const int kinds = (int)(sizeof(kRow) / sizeof(kRow[0]));
    int kind, first, end;

    for (kind = 0; kind < kinds * kinds; kind++) {
        const int toRow = kRow[kind / kinds], fromRow = kRow[kind % kinds];

        for (first = 0; first <= toRow && first <= fromRow; first++)
            for (end = first - 1; end <= toRow && end <= fromRow; end++)
                if (!Roll(FEWER)) One_Copy(toRow, fromRow, first, end, Roll(LINES + 1));
    }
    for (kind = 1; kind <= LINES; kind++) One_Copy(64, COPY_WIDE, 0, 64, kind);
    for (end = 28; end < COPY_DEEP; end += FEWER > 1 ? 7 : 1)
        One_Copy(COPY_DEEP, COPY_DEEP, Roll(5), end, Roll(LINES + 1));
    if (FEWER == 1) return;
    /* each of the 68000's loops, with each number of rows left over */
    for (end = 1; end < COPY_WIDE; end++)
        for (kind = 1; kind <= 8; kind++) {
            const int odd = kind > 4;

            One_Copy(COPY_WIDE, COPY_WIDE, odd, end + odd, kind);
        }
}

TESTS(Bits1)
{
    sGot = Up_To_The_Edge(sizeof(sWant));
    Cells_At_Random();
    Cells_Everywhere();
    Cells_In_A_Part();
    Cells_Of_Nothing();
    Copies();
}
