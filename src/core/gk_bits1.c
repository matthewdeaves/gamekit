/* gk_bits1.c -- see gk_bits1.h. Blit1_Cell and Copy_Rect from FuseBots
 * src/blit1.c 4c764c8, which the 68000 assembler comes from too. */
#include <string.h>
#include "gk_bits1.h"
#include "gk_pixels.h"

#if defined(__GNUC__) && defined(__mc68000__)
#define FOR_68000 1
#endif

/* ---- Cells ---- */

/* A cell after clipping, laid out for the loops over its rows. */
typedef struct {
    const unsigned char *bits, *mask;
    unsigned char *to;          /* the first word touched in the first row */
    short step, toRow, h;
    short shift;                /* 0 to 15 pixels into that word */
    unsigned int wide;          /* the w leftmost bits */
} Rows;

static void MaskedWithin(const Rows *r)
{
    const unsigned char *bits = r->bits, *mask = r->mask;
    unsigned char *to = r->to;
    short h = r->h;

    for (; h > 0; h--, bits += r->step, mask += r->step, to += r->toRow) {
        unsigned int m = GET32(mask) & r->wide;
        unsigned int v = (GET32(to) & ~(m >> r->shift))
                       | (GET32(bits) & m) >> r->shift;

        PUT32(to, v);
    }
}

static void OpaqueWithin(const Rows *r)
{
    const unsigned char *bits = r->bits;
    unsigned char *to = r->to;
    const long step = r->step, toRow = r->toRow;
    const unsigned int wide = r->wide, keep = ~(wide >> r->shift);
    short h = r->h, shift = r->shift;

    for (; h > 0; h--, bits += step, to += toRow) {
        unsigned int v = (GET32(to) & keep) | (GET32(bits) & wide) >> shift;

        PUT32(to, v);
    }
}

/* The cell ends within 32 pixels of the first word: one long a row. */
static void Within(const Rows *r)
{
    if (r->mask) MaskedWithin(r);
    else OpaqueWithin(r);
}

/* It reaches into a third word: the same long, and the rest after it. Here
 * shift is 1 to 15, so 16 - shift to the left brings into the low word what
 * fell off the long. */
static void Spilling(const Rows *r)
{
    const unsigned char *bits = r->bits, *mask = r->mask;
    unsigned char *to = r->to;
    const long step = r->step, toRow = r->toRow;
    unsigned int wide = r->wide, m = wide;
    short h = r->h, shift = r->shift, back = (short)(16 - r->shift);

    for (; h > 0; h--, bits += step, to += toRow) {
        unsigned int s, v;
        unsigned short rest;

        if (mask) {
            m = GET32(mask) & wide;
            mask += step;
        }
        if (m == 0) continue;
        s = GET32(bits) & m;
        v = (GET32(to) & ~(m >> shift)) | s >> shift;
        PUT32(to, v);
        rest = (unsigned short)(m << back);
        if (rest) PUT16(to + 4, (GET16(to + 4) & ~(unsigned)rest) | s << back);
    }
}

/* It hangs over the left or right edge: only the words that are there, `from`
 * to `end` of the three it can reach. */
static void OverEdge(const Rows *r, short from, short end)
{
    const unsigned char *bits = r->bits, *mask = r->mask;
    unsigned char *to = r->to;
    unsigned int m = r->wide;
    short h = r->h, i;

    for (; h > 0; h--, bits += r->step, to += r->toRow) {
        unsigned int s;

        if (mask) {
            m = GET32(mask) & r->wide;
            mask += r->step;
        }
        s = GET32(bits) & m;
        for (i = from; i < end; i++) {
            short down = (short)(16 + r->shift - 16 * i);
            /* mull-ignore-next: cxx_lt_to_le, by 0 to the left or the right */
            unsigned int over = down < 0 ? m << -down : m >> down;
            /* mull-ignore-next: cxx_lt_to_le, the same */
            unsigned int ink = down < 0 ? s << -down : s >> down;

            over &= 0xFFFF;
            PUT16(to + 2L * i, (GET16(to + 2L * i) & ~over) | (ink & over));
        }
    }
}

#ifdef FOR_68000
/* GkBits1_Cell itself is in gk_bits1_68000.S, and comes here with a picture
 * two bytes wide, cut at the side. */
void GkCell_Anywhere(const GkPic *to, short x, short y, const GkCell1 *cell);
#define GkBits1_Cell GkCell_Anywhere
#endif
void GkBits1_Cell(const GkPic *to, short x, short y, const GkCell1 *cell)
{
    Rows r;
    int w = cell->w, h = cell->h;           /* not all sums fit in a short */
    short at, room;

    r.bits = cell->bits;
    r.mask = cell->mask;
    r.step = cell->step;
    if (y < 0) {                            /* mull-ignore: cxx_lt_to_le, by 0 rows */
        r.bits -= (long)y * r.step;
        if (r.mask) r.mask -= (long)y * r.step;
        h += y;
        y = 0;
    }
    if (h > to->h - y) h = to->h - y;       /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (w > to->w - x) w = to->w - x;       /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (w <= 0) return;
    /* mull-ignore-next: cxx_le_to_lt, 0 rows and 0 columns are nothing; the 68000 test sees it */
    if (h <= 0 || x + w <= 0) return;
    r.h = (short)h;
    r.toRow = to->rowBytes;
    r.wide = 0xFFFFFFFFU << (32 - w);
    r.shift = (short)(x & 15);
    at = (short)((x >> 4) * 2);             /* the first word's bytes */
    room = (short)(((to->w + 15) >> 4) * 2 - at);   /* to the picture's edge: a part of another
                                             * has no more in its last row */
    r.to = to->bits + (long)y * r.toRow + at;

    /* OverEdge does all of them, slowly; the others only where they have room */
    /* mull-ignore-next: cxx_ge_to_gt,cxx_le_to_lt, the slower way */
    if (at >= 0 && room >= 4 && r.shift + w <= 32) Within(&r);
    /* mull-ignore-next: cxx_ge_to_gt, the slower way */
    else if (at >= 0 && room >= 6) Spilling(&r);
    /* mull-ignore-next: cxx_lt_to_le, half of 0 is 0 */
    else OverEdge(&r, (short)(at < 0 ? -at >> 1 : 0),
                  (short)(room < 6 ? room >> 1 : 3));   /* mull-ignore: cxx_lt_to_le, half of 6 is 3 */
}

#ifdef FOR_68000
#undef GkBits1_Cell
#endif

/* ---- Copies ---- */

#ifdef FOR_68000
/* Rows of 256 bytes and more are a colour Mac's, and go long after long as they
 * always did. The SE's movem was 5 to 15 % faster on an emulated Mac II; what a
 * 68040 makes of it no emulator could tell. */
#define COLOUR_ROW 256
void GkCopy_Longs(unsigned char *to, short toSkip, const unsigned char *from,
                  short fromSkip, short longs, short rows);

/* GkBits1_Copy itself is in gk_bits1_68000.S, and comes here with what it has no
 * loop for: more than 64 bytes, more than 30 of a wide row, and bytes at odd
 * addresses beside even ones. */
void GkCopy_Pieces(unsigned char *to, short toRow, const unsigned char *from,
                   short fromRow, short first, short end, short rows);
void GkCopy_Pieces(unsigned char *to, short toRow, const unsigned char *from,
                   short fromRow, short first, short end, short rows)
{
    if (first & 1) {
        GkBits1_Copy(to, toRow, from, fromRow, first, (short)(first + 1), rows);
        first++;
    }
    if (end & 1) {
        end--;
        GkBits1_Copy(to, toRow, from, fromRow, end, (short)(end + 1), rows);
    }
    if (toRow >= COLOUR_ROW && end - first > 30) {
        const short longs = (short)((end - first) >> 2), n = (short)(4 * longs);

        GkCopy_Longs(to + first, (short)(toRow - n), from + first,
                     (short)(fromRow - n), longs, rows);
        first = (short)(first + n);
    }
    for (; first + 64 < end; first = (short)(first + 64))
        GkBits1_Copy(to, toRow, from, fromRow, first, (short)(first + 64), rows);
    GkBits1_Copy(to, toRow, from, fromRow, first, end, rows);
}
#else
void GkBits1_Copy(unsigned char *to, short toRow, const unsigned char *from,
                  short fromRow, short first, short end, short rows)
{
    if (end <= first) return;           /* mull-ignore: cxx_le_to_lt, no bytes are no bytes */
    for (to += first, from += first; rows > 0; rows--, to += toRow, from += fromRow)
        memcpy(to, from, (size_t)(end - first));
}
#endif
