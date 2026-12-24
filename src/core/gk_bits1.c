/* gk_bits1.c -- see gk_bits1.h. Blit1_Cell and Copy_Rect from FuseBots
 * src/blit1.c 4c764c8, which the 68000 assembler comes from too. */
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

#ifdef FOR_68000
#define ROW_IN \
        "1: move.l (%[mask]),%[m]\n\t" \
        "and.l %[wide],%[m]\n\t" \
        "move.l (%[bits]),%[s]\n\t" \
        "and.l %[m],%[s]\n\t"
#define ROW_SHIFT \
        "lsr.l %[shift],%[m]\n\t" \
        "lsr.l %[shift],%[s]\n\t"
#define ROW_OUT \
        "not.l %[m]\n\t" \
        "and.l (%[to]),%[m]\n\t" \
        "or.l %[s],%[m]\n\t" \
        "move.l %[m],(%[to])\n\t" \
        "adda.l %[step],%[mask]\n\t" \
        "adda.l %[step],%[bits]\n\t" \
        "adda.l %[toRow],%[to]\n\t" \
        "dbra %[n],1b"
#define ROWS(body) \
    __asm__ volatile(body \
        : [mask] "+a" (mask), [bits] "+a" (bits), [to] "+a" (to), \
          [n] "+d" (n), [m] "=&d" (m), [s] "=&d" (s) \
        : [wide] "d" (r->wide), [shift] "d" (shift), [step] "r" (step), \
          [toRow] "r" (toRow) \
        : "cc", "memory")

/* The loop of Within for a masked cell. GCC would keep the steps on the stack
 * and ask for the mask in every row. */
static void MaskedWithin(const Rows *r)
{
    const unsigned char *bits = r->bits, *mask = r->mask;
    unsigned char *to = r->to;
    long step = r->step, toRow = r->toRow;
    unsigned int m, s, shift = (unsigned int)r->shift;
    short n = (short)(r->h - 1);            /* dbra counts down to -1 */

    if (shift == 0) ROWS(ROW_IN ROW_OUT);
    else ROWS(ROW_IN ROW_SHIFT ROW_OUT);
}
#undef ROW_IN
#undef ROW_SHIFT
#undef ROW_OUT
#undef ROWS

/* The loop of Spilling for a masked cell. Turned round to the right, what falls
 * off a long comes back at its top: `fell` are those bits of the high word, and
 * they belong to the word after the long. */
static void MaskedSpilling(const Rows *r)
{
    const unsigned char *bits = r->bits, *mask = r->mask;
    unsigned char *to = r->to;
    unsigned int m, s, m2, s2;
    int n = r->h - 1;

    __asm__ volatile(
        "1: move.l (%[mask]),%[m]\n\t"
        "and.l %[wide],%[m]\n\t"
        "move.l (%[bits]),%[s]\n\t"
        "and.l %[m],%[s]\n\t"
        "ror.l %[shift],%[m]\n\t"
        "swap %[m]\n\t"
        "move.w %[m],%[m2]\n\t"
        "and.w %[fell],%[m2]\n\t"
        "eor.w %[m2],%[m]\n\t"
        "swap %[m]\n\t"
        "ror.l %[shift],%[s]\n\t"
        "swap %[s]\n\t"
        "move.w %[s],%[s2]\n\t"
        "and.w %[fell],%[s2]\n\t"
        "eor.w %[s2],%[s]\n\t"
        "swap %[s]\n\t"
        "not.l %[m]\n\t"              /* the long */
        "and.l (%[to]),%[m]\n\t"
        "or.l %[s],%[m]\n\t"
        "move.l %[m],(%[to])\n\t"
        "not.w %[m2]\n\t"             /* the word after it */
        "and.w 4(%[to]),%[m2]\n\t"
        "or.w %[s2],%[m2]\n\t"
        "move.w %[m2],4(%[to])\n\t"
        "adda.l %[step],%[mask]\n\t"
        "adda.l %[step],%[bits]\n\t"
        "adda.l %[toRow],%[to]\n\t"
        "dbra %[n],1b"
        : [mask] "+a" (mask), [bits] "+a" (bits), [to] "+a" (to),
          [n] "+d" (n), [m] "=&d" (m), [s] "=&d" (s), [m2] "=&d" (m2),
          [s2] "=&d" (s2)
        : [wide] "d" (r->wide), [shift] "d" (r->shift),
          [fell] "d" (~(0xFFFFU >> r->shift)), [step] "a" ((long)r->step),
          [toRow] "a" ((long)r->toRow)
        : "cc", "memory");
}
#else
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
#endif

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

#ifdef FOR_68000
    if (mask) {
        MaskedSpilling(r);
        return;
    }
#endif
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

/* ---- Copies ---- */

/* One unit (byte, word or long) of each row, down the rows, so that no row asks
 * what shape it is: its place in `to` and `from` is then behind us. */
#ifdef FOR_68000
/* Moves of `bytes` bytes of code, then on to the next row; four rows to a turn,
 * entered in the middle when rows are left over. */
#define NEXT_ROW "adda.l %[fromStep],%[s]\n\t" "adda.l %[toStep],%[d]\n\t"
#define FOUR_ROWS(moves, bytes, toBy, fromBy) \
    do { \
        unsigned char *d = to; \
        const unsigned char *s = from; \
        short turns = (short)((rows - 1) >> 2); \
        __asm__ volatile( \
            "jmp 1f(%%pc,%[in].w)\n\t" \
            "1: " moves NEXT_ROW moves NEXT_ROW moves NEXT_ROW moves NEXT_ROW \
            "dbra %[turns],1b" \
            : [d] "+a" (d), [s] "+a" (s), [turns] "+d" (turns) \
            : [in] "d" ((short)((-rows & 3) * ((bytes) + 4))), \
              [toStep] "r" ((long)(toBy)), [fromStep] "r" ((long)(fromBy)) \
            : "cc", "memory"); \
    } while (0)
#define DOWN(size, bytes, put, get) \
    do { \
        FOUR_ROWS("move." size " (%[s]),(%[d])\n\t", 2, toRow, fromRow); \
        to += (bytes); \
        from += (bytes); \
    } while (0)

/* Three bytes a row, a tile of 24 pixels: along each row once beats down it
 * twice. */
#define ALONG(first, second) \
    FOUR_ROWS("move." first " (%[s])+,(%[d])+\n\t" \
              "move." second " (%[s])+,(%[d])+\n\t", 4, toRow - 3, fromRow - 3)
static void Three(unsigned char *to, short toRow, const unsigned char *from,
                  short fromRow, short odd, short rows)
{
    if (odd) ALONG("b", "w");
    else ALONG("w", "b");
}
#else
#define DOWN(size, bytes, put, get) \
    do { \
        unsigned char *d = to; \
        const unsigned char *s = from; \
        short k; \
        for (k = rows; k > 0; k--, d += toRow, s += fromRow) put(d, get(s)); \
        to += (bytes); \
        from += (bytes); \
    } while (0)
#endif
#define GET8(p)     (*(p))
#define PUT8(p, v)  (*(p) = (v))

#define NARROW 2                /* up to so many longs a row go down too */

/* So many longs, more than none, of each row. */
static void Longs(unsigned char *to, short toRow, const unsigned char *from,
                  short fromRow, short longs, short rows)
{
    long toSkip = toRow - 4L * longs, fromSkip = fromRow - 4L * longs;
#ifdef FOR_68000
    /* eight to a turn, entered in the middle like DOWN's; one is 2 bytes */
    short turns = (short)((longs - 1) >> 3), k;
    const void *in;

    rows--;
    __asm__ volatile(
        "lea 2f(%%pc,%[skip].w),%[in]\n"
        "1: move.w %[turns],%[k]\n\t"
        "jmp (%[in])\n"
        "2: move.l (%[s])+,(%[d])+\n\t" "move.l (%[s])+,(%[d])+\n\t"
        "move.l (%[s])+,(%[d])+\n\t" "move.l (%[s])+,(%[d])+\n\t"
        "move.l (%[s])+,(%[d])+\n\t" "move.l (%[s])+,(%[d])+\n\t"
        "move.l (%[s])+,(%[d])+\n\t" "move.l (%[s])+,(%[d])+\n\t"
        "dbra %[k],2b\n\t"
        "adda.l %[fromSkip],%[s]\n\t"
        "adda.l %[toSkip],%[d]\n\t"
        "dbra %[rows],1b"
        : [d] "+a" (to), [s] "+a" (from), [rows] "+d" (rows), [k] "=&d" (k),
          [in] "=&a" (in)
        : [skip] "d" ((short)((-longs & 7) * 2)), [turns] "d" (turns),
          [toSkip] "r" (toSkip), [fromSkip] "r" (fromSkip)
        : "cc", "memory");
#else
    short k;

    for (; rows > 0; rows--, to += toSkip, from += fromSkip)
        for (k = longs; k > 0; k--, to += 4, from += 4) PUT32(to, GET32(from));
#endif
}

void GkBits1_Copy(unsigned char *to, short toRow, const unsigned char *from,
                  short fromRow, short first, short end, short rows)
{
    short n = (short)(end - first), longs;

    if (n <= 0 || rows <= 0) return;        /* mull-ignore: cxx_le_to_lt, of 0 bytes nothing is copied */
    to += first;
    from += first;
#ifdef FOR_68000
    if (n == 3) {
        Three(to, toRow, from, fromRow, (short)(first & 1), rows);
        return;
    }
#endif
    if (first & 1) {                        /* mull-ignore: cxx_and_to_or, slower on a PC; a 68000 stops */
        DOWN("b", 1, PUT8, GET8);
        n--;
    }
    longs = (short)(n >> 2);
    if (longs > NARROW) {                   /* mull-ignore: cxx_gt_to_ge,cxx_gt_to_le, only the speed */
        Longs(to, toRow, from, fromRow, longs, rows);
        to += 4L * longs;
        from += 4L * longs;
    } else {
        for (; longs > 0; longs--) DOWN("l", 4, PUT32, GET32);
    }
    if (n & 2) DOWN("w", 2, PUT16, GET16);
    if (n & 1) DOWN("b", 1, PUT8, GET8);
}
