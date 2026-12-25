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
    short w = cell->w, at, room;

    r.h = cell->h;
    r.bits = cell->bits;
    r.mask = cell->mask;
    r.step = cell->step;
    if (y < 0) {                            /* mull-ignore: cxx_lt_to_le, by 0 rows */
        r.bits -= (long)y * r.step;
        if (r.mask) r.mask -= (long)y * r.step;
        r.h = (short)(r.h + y);
        y = 0;
    }
    if (y + r.h > to->h) r.h = (short)(to->h - y);  /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (x + w > to->w) w = (short)(to->w - x);      /* mull-ignore: cxx_gt_to_ge, equal is equal */
    /* mull-ignore-next: cxx_le_to_lt, the loops for a PC do nothing 0 times; the 68000 test sees it */
    if (r.h <= 0 || w <= 0 || x + w <= 0) return;
    r.toRow = to->rowBytes;
    r.wide = 0xFFFFFFFFU << (32 - w);
    r.shift = (short)(x & 15);
    at = (short)((x >> 4) * 2);             /* the first word's bytes */
    room = (short)(r.toRow - at);           /* from there to the row's end */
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

/* ---- Packed cells ---- */

void GkBits1_Pack(GkPacked1 *to, const GkCell1 *cell, unsigned int *room)
{
    const unsigned int wide = 0xFFFFFFFFU << (32 - cell->w);
    const unsigned char *bits = cell->bits, *mask = cell->mask;
    unsigned int *at8 = room + 2 * cell->h;
    short r, end = 0;                   /* mull-ignore: cxx_init_const, then empty rows are drawn too */

    to->cell = *cell;
    to->first = 0;                      /* mull-ignore: cxx_assign_const, stays only where no row has anything */
    for (r = 0; r < cell->h; r++, bits += cell->step) {
        unsigned int m = wide, ink;

        if (mask) {
            m &= GET32(mask);
            mask += cell->step;
        }
        ink = GET32(bits) & m;
        if (m) {
            if (end == 0) to->first = r;
            end = (short)(r + 1);
        }
        room[2 * r] = ~m;
        room[2 * r + 1] = ink;
        at8[2 * r] = ~(m >> 8);
        at8[2 * r + 1] = ink >> 8;
    }
    to->rows = (short)(end - to->first);
    to->at0 = room + 2 * to->first;
    to->at8 = at8 + 2 * to->first;
}

#ifndef FOR_68000
static void Packed(const GkPic *to, unsigned char *p, const GkPacked1 *packed, short shift)
{
    const unsigned int *pair = shift < 8 ? packed->at0 : packed->at8;
    const short down = (short)(shift & 7), up = (short)(16 - down);
    short h;

    for (h = packed->rows; h > 0; h--, pair += 2, p += to->rowBytes) {
        unsigned int v = (GET32(p) & ~(~pair[0] >> down)) | pair[1] >> down;
        unsigned int off = ~pair[0] << up & 0xFFFF;

        PUT32(p, v);
        if (off) PUT16(p + 4, (GET16(p + 4) & ~off) | (pair[1] << up & 0xFFFF));
    }
}

void GkBits1_Packed(const GkPic *to, short x, short y, const GkPacked1 *packed)
{
    const GkCell1 *cell = &packed->cell;
    const short at = (short)((x >> 4) * 2);

    /* mull-ignore-next: cxx_lt_to_le,cxx_gt_to_ge, the slower way */
    if (x < 0 || y < 0 || x + cell->w > to->w || y + cell->h > to->h || at + 6 > to->rowBytes)
        GkBits1_Cell(to, x, y, cell);
    else
        Packed(to, to->bits + (long)(y + packed->first) * to->rowBytes + at, packed, (short)(x & 15));
}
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
