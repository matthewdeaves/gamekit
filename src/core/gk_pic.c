/* gk_pic.c -- see gk_pic.h. From Crown and Tusk src/gfx.c a2ccc47, which Deep
 * Ping has too; now four bytes at a time, the edges as well. */
#include <string.h>
#include "gk_pic.h"
#include "gk_pixels.h"

/* The pixels of `mask` in two and in four bytes of each row, from an even
 * address on */
static void Two(unsigned char *p, short row, short h, unsigned mask, int ink)
{
    if (ink) for (; h > 0; h--, p += row) PUT16(p, GET16(p) | mask);
    else for (mask = ~mask; h > 0; h--, p += row) PUT16(p, GET16(p) & mask);
}

static void Four(unsigned char *p, short row, short h, unsigned int mask, int ink)
{
    if (ink) for (; h > 0; h--, p += row) PUT32(p, GET32(p) | mask);
    else for (mask = ~mask; h > 0; h--, p += row) PUT32(p, GET32(p) & mask);
}

/* Sixteen whole bytes of each row: down and not along, so that the loop costs
 * little beside what it does */
static void Sixteen(unsigned char *p, short row, short h, int ink)
{
    const unsigned int four = ink ? 0xFFFFFFFFU : 0;

    for (; h > 0; h--, p += row) {
        PUT32(p, four);
        PUT32(p + 4, four);
        PUT32(p + 8, four);
        PUT32(p + 12, four);
    }
}

/* The first four bytes and the last, which may be partly the same; and what is
 * between them, one word more of it if that makes fours. */
static void Fill1(unsigned char *p, short row, short x, short w, short h, int ink)
{
    const short last = (short)(x + w - 1), more = (short)((last >> 4) - (x >> 4));
    const unsigned int left = 0xFFFFFFFFU >> (x & 15);
    const unsigned int right = 0xFFFFFFFFU << (15 - (last & 15));
    short whole = (short)((more >> 1) - 1);

    p += x >> 4 << 1;
    if (more == 0) {
        Two(p, row, h, left >> 16 & right, ink);
    } else if (more == 1) {
        Four(p, row, h, left & right, ink);
    } else {
        Four(p, row, h, left, ink);
        Four(p + 2 * more - 2, row, h, right, ink);
        /* 4 would do for both, and GCC makes 12 cycles a row more of it */
        p += more & 1 ? 4 : 2;         /* mull-ignore: cxx_and_to_or, the same dots */
        /* mull-ignore-next: cxx_ge_to_gt, the same dots, only slower */
        for (; whole >= 4; whole -= 4, p += 16) Sixteen(p, row, h, ink);
        for (; whole > 0; whole--, p += 4) Four(p, row, h, 0xFFFFFFFFU, ink);
    }
}

#if defined(__GNUC__) && defined(__mc68000__)
/* GkPic_Fill itself is in gk_pic_68000.S, and comes here with a deep picture and
 * with a row of more than 64 bytes. */
void GkFill_Anywhere(const GkPic *to, short x, short y, short w, short h,
                     short colour);
#define GkPic_Fill GkFill_Anywhere
#endif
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
#ifdef __mc68000__
#undef GkPic_Fill
#endif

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
