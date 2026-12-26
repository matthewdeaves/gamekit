/* gk_font.c -- see gk_font.h. From Deep Ping src/gfx.c 4bc7eef; Crown and Tusk
 * has the same letters. */
#include "gk_font.h"

#if defined(__GNUC__) && defined(__mc68000__)
#define FOR_68000 1
#endif

/* How a byte of a letter goes into a 1-bit picture. */
typedef struct {
    short row;                  /* bytes from a row to the next */
    unsigned char white;        /* 0xFF: white ink */
    unsigned char behind;       /* 0xFF: what is behind the letter stays */
} Pen;

static const unsigned char *Letter(char c)
{
    unsigned n = (unsigned)(unsigned char)c - GK_FONT_FIRST;

    return kGkFont[n < GK_FONT_COUNT ? n : '?' - GK_FONT_FIRST];
}

static const unsigned char kDouble[16] = {      /* 4 bits, each twice */
    0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F,
    0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF
};

#ifdef FOR_68000
/* In gk_font_68000.S. On whole bytes small letters go straight into the picture.
 * All others go into a room on the stack first, columns of eight words, 16 pixels
 * wide and in the ink they will have, then onto the picture as whole words, turned
 * to their place. A quarter of a large letter, half 0 or 4, fills a column. */
#define COLUMNS 16              /* at a time */
void GkFont_Bytes(unsigned char *to, short row, const char *text, short n, short white, short behind);
void GkFont_Letters(unsigned short *room, const char *text, short n, short white);
void GkFont_Doubled(unsigned short *room, const char *text, short n, short half, short white);
void GkFont_Large(unsigned char *to, short row, const char *text, short n, short white);
void GkFont_Columns(unsigned char *to, short row, short shift, const unsigned short *room,
                    short bytes, short white, short behind);

/* The column before the text, the two at its end */
static void Empty(unsigned short *room, short columns, unsigned int white)
{
    unsigned int *p = (unsigned int *)room;
    short i;

    for (i = 4; i > 0; i--) *p++ = white;
    p += 4 * columns - 4;
    for (i = 8; i > 0; i--) *p++ = white;
}

/* So many bytes of a line: half of a large one, or with half -1 a small one */
static void Line(const GkPic *to, short x, short y, const char *text, short bytes,
                 short half, const Pen *pen)
{
    unsigned char *top = to->bits + (long)to->rowBytes * y + (x >> 4) * 2;
    const short white = (short)(pen->white ? -1 : 0);

    for (; bytes > 0; bytes = (short)(bytes - 2 * COLUMNS), top += 2 * COLUMNS) {
        unsigned int room[4 * (1 + COLUMNS + 1)];
        const short now = (short)(bytes < 2 * COLUMNS ? bytes : 2 * COLUMNS);

        Empty((unsigned short *)room, (short)((now + 1) >> 1), (unsigned int)(int)white);
        if (half < 0) GkFont_Letters((unsigned short *)room + 8, text, now, white);
        else GkFont_Doubled((unsigned short *)room + 8, text, (short)(now >> 1), half, white);
        GkFont_Columns(top, to->rowBytes, (short)(x & 15), (unsigned short *)room, now, white, pen->behind);
        text += half < 0 ? 2 * COLUMNS : COLUMNS;
    }
}

static void Bits(const GkPic *to, short x, short y, const char *text, short n,
                 short size, const Pen *pen)
{
    if (size == 2 && !(x & 15) && !pen->behind) {
        GkFont_Large(to->bits + (long)to->rowBytes * y + (x >> 3), to->rowBytes, text, n,
                     (short)(pen->white ? -1 : 0));
    } else if (size == 2) {
        Line(to, x, y, text, (short)(2 * n), 0, pen);
        Line(to, x, (short)(y + 8), text, (short)(2 * n), 4, pen);
    } else if (x & 7) {
        Line(to, x, y, text, n, -1, pen);
    } else {
        GkFont_Bytes(to->bits + (long)to->rowBytes * y + (x >> 3), to->rowBytes, text, n,
                     pen->white, pen->behind);
    }
}
#else
/* What the assembler draws, for every other machine: byte by byte across the text,
 * a letter's `left` highest bits in the byte at `top`, the others in the next */
static void Bits(const GkPic *to, short x, short y, const char *text, short n,
                 short size, const Pen *pen)
{
    const short left = (short)(8 - (x & 7));
    const unsigned white = pen->white ? 0xFFFF : 0;
    const unsigned behind = pen->behind ? 0xFFFF : ~(0xFFU << left);
    unsigned char *top = to->bits + (long)to->rowBytes * y + (x >> 3);
    short i, r;

    for (i = 0; i < n * size; i++, top++) {
        const unsigned char *g = Letter(text[size == 2 ? i >> 1 : i]);
        unsigned char *p = top;

        for (r = 0; r < 8 * size; r++, p += pen->row) {
            unsigned bits = size == 1 ? g[r]
                : kDouble[i & 1 ? g[r >> 1] & 15 : g[r >> 1] >> 4];
            unsigned v = (unsigned)p[0] << 8 | (left < 8 ? p[1] : 0);

            v = (((v ^ white) & behind) | bits << left) ^ white;    /* white ink: black in a picture turned round */
            p[0] = (unsigned char)(v >> 8);
            if (left < 8) p[1] = (unsigned char)v;
        }
    }
}
#endif

/* A dot is a byte */
static void Deep(unsigned char *top, const char *text, short n, short size,
                 short row, short ink, short paper)
{
    const short side = (short)(8 * size), skip = (short)(row - side);
    short r, b;

    for (; n > 0; n--, top += side) {
        const unsigned char *g = Letter(*text++);
        unsigned char *p = top;

        for (r = 0; r < side; r++, p += skip) {
            const unsigned char bits = g[size == 2 ? r >> 1 : r];
            short dots = (short)(size == 2
                ? kDouble[bits >> 4] << 8 | kDouble[bits & 15] : bits << 8);

            for (b = side; b > 0; b--, p++, dots = (short)(dots * 2)) {
                if (dots < 0) *p = (unsigned char)ink;
                else if (paper != GK_NO_PAPER) *p = (unsigned char)paper;
            }
        }
    }
}

void GkFont_Text(const GkPic *to, short x, short y, const char *text,
                 short ink, short paper, short size)
{
    short side = (short)(8 * size), n, room;
    Pen pen;

    if (y < 0 || y + side > to->h) return;
    for (; x < 0 && *text; text++) x = (short)(x + side);
    room = (short)((to->w - x) >> (size + 2));  /* 8 or 16 dots a letter */
    for (n = 0; n < room && text[n]; n++) {}
    if (n == 0) return;
    if (to->deep) {
        Deep(to->bits + (long)to->rowBytes * y + x, text, n, size, to->rowBytes, ink, paper);
        return;
    }
    pen.row = to->rowBytes;
    pen.white = (unsigned char)(ink == GK_WHITE ? 0xFF : 0);
    pen.behind = (unsigned char)(paper == GK_NO_PAPER ? 0xFF : 0);
    Bits(to, x, y, text, n, size, &pen);
}
