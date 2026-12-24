/* gk_pic.c -- see gk_pic.h. From Crown and Tusk src/gfx.c a2ccc47, which Deep
 * Ping has too; the bytes between the edges now go four at a time. */
#include <string.h>
#include "gk_pic.h"
#include "gk_pixels.h"

/* The pixels of `mask` in one byte of each row. */
static void Column(unsigned char *p, short row, short h, unsigned mask, int ink)
{
    unsigned char keep = (unsigned char)~mask, set = (unsigned char)(ink & mask);

    for (; h > 0; h--, p += row) *p = (unsigned char)((*p & keep) | set);
}

/* n whole bytes of each row, from an even address on. */
static void Whole(unsigned char *p, short row, short h, short n, int ink)
{
    unsigned int four = ink ? 0xFFFFFFFFU : 0;
    long skip = row - (n & ~3);
    short k;

    for (; h > 0; h--, p += skip)
        for (k = (short)(n >> 2); k > 0; k--, p += 4) PUT32(p, four);
}

static void Fill1(unsigned char *p, short row, short x, short w, short h, int ink)
{
    short last = (short)(x + w - 1), n = (short)((last >> 3) - (x >> 3) - 1);
    unsigned left = 0xFFU >> (x & 7), right = 0xFF80U >> (last & 7) & 0xFF;

    p += x >> 3;
    if (n < 0) {
        Column(p, row, h, left & right, ink);
        return;
    }
    Column(p++, row, h, left, ink);
    /* mull-ignore-next: cxx_and_to_or, a PC takes odd addresses, a 68000 stops */
    if (n > 0 && !(x & 8)) {            /* to an even address */
        Column(p++, row, h, 0xFF, ink);
        n--;
    }
    if (n >= 4) Whole(p, row, h, n, ink);
    for (p += n & ~3; n & 3; n--) Column(p++, row, h, 0xFF, ink);
    Column(p, row, h, right, ink);
}

void GkPic_Fill(const GkPic *to, short x, short y, short w, short h,
                short colour)
{
    unsigned char *p;
    short room;

    /* cut in this order: the right edge as given may not fit in a short */
    if (x < 0) {                                /* mull-ignore: cxx_lt_to_le, 0 less */
        if (w <= 0) return;                     /* mull-ignore: cxx_le_to_lt, below */
        w = (short)(w + x);
        x = 0;
    }
    if (y < 0) {                                /* mull-ignore: cxx_lt_to_le, 0 less */
        if (h <= 0) return;                     /* mull-ignore: cxx_le_to_lt, below */
        h = (short)(h + y);
        y = 0;
    }
    room = (short)(to->w - x);
    if (w > room) w = room;                     /* mull-ignore: cxx_gt_to_ge, equal is equal */
    room = (short)(to->h - y);
    if (h > room) h = room;                     /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (w <= 0 || h <= 0) return;       /* mull-ignore: cxx_le_to_lt, of 0 rows nothing is drawn */
    p = to->bits + (long)to->rowBytes * y;
    if (!to->deep) {
        Fill1(p, to->rowBytes, x, w, h, colour == GK_WHITE ? 0 : 0xFF);
        return;
    }
    for (p += x; h > 0; h--, p += to->rowBytes) memset(p, colour, (size_t)w);
}

void GkPic_Frame(const GkPic *to, short x, short y, short w, short h,
                 short colour)
{
    const short right = (short)(x + w - 1), bottom = (short)(y + h - 1);

    if (w <= 0 || h <= 0) return;
    GkPic_Fill(to, x, y, w, 1, colour);
    /* a far edge whose place does not fit in a short is not in the picture */
    if (bottom >= y)                            /* mull-ignore: cxx_ge_to_gt, one row is drawn */
        GkPic_Fill(to, x, bottom, w, 1, colour);
    GkPic_Fill(to, x, y, 1, h, colour);
    if (right >= x)                             /* mull-ignore: cxx_ge_to_gt, one column too */
        GkPic_Fill(to, right, y, 1, h, colour);
}
