/* gk_font.c -- see gk_font.h. From Deep Ping src/gfx.c 4bc7eef; Crown and Tusk
 * has the same letters. */
#include "gk_font.h"

/* How a byte of a letter goes into a 1-bit picture. */
typedef struct {
    short row;                  /* bytes from a row to the next */
    unsigned char white;        /* 0xFF: white ink */
    unsigned char behind;       /* 0xFF: what is behind the letter stays */
} Pen;

/* White ink is black ink in a picture turned round. */
#define INK(old, bits, white, behind) \
    (((((old) ^ (white)) & (behind)) | (bits)) ^ (white))

#define EIGHT(row) row row row row row row row row  /* asks no row for the end */

static const unsigned char kDouble[16] = {      /* 4 bits, each twice */
    0x00, 0x03, 0x0C, 0x0F, 0x30, 0x33, 0x3C, 0x3F,
    0xC0, 0xC3, 0xCC, 0xCF, 0xF0, 0xF3, 0xFC, 0xFF
};

static const unsigned char *Letter(char c)
{
    unsigned n = (unsigned)(unsigned char)c - GK_FONT_FIRST;

    return kGkFont[n < GK_FONT_COUNT ? n : '?' - GK_FONT_FIRST];
}

/* n letters on whole bytes, as nearly all text is: any slower, and a line of
 * news alone makes a Mac SE late. */
static void Small(unsigned char *top, const char *text, short n, const Pen pen)
{
    for (; n > 0; n--, top++) {
        const unsigned char *g = Letter(*text++);
        unsigned char *p = top;

        if (!pen.behind) {
            EIGHT(*p = (unsigned char)(*g++ ^ pen.white); p += pen.row;)
        } else if (pen.white) {
            EIGHT(*p &= (unsigned char)~*g++; p += pen.row;)
        } else {
            EIGHT(*p |= *g++; p += pen.row;)
        }
    }
}

/* The same twice as large: an alarm must not make it late either. */
static void Double(unsigned char *top, const char *text, short n, const Pen pen)
{
    for (; n > 0; n--, top += 2) {
        const unsigned char *g = Letter(*text++);
        unsigned char *p = top;
        short r;

        for (r = 8; r > 0; r--, g++) {
            unsigned char left = kDouble[*g >> 4], right = kDouble[*g & 15];

            p[0] = (unsigned char)INK(p[0], left, pen.white, pen.behind);
            p[1] = (unsigned char)INK(p[1], right, pen.white, pen.behind);
            p += pen.row;
            p[0] = (unsigned char)INK(p[0], left, pen.white, pen.behind);
            p[1] = (unsigned char)INK(p[1], right, pen.white, pen.behind);
            p += pen.row;
        }
    }
}

/* Between bytes, `left` (1 to 7) of a byte's pixels in the first. */
static void Across(unsigned char *top, const char *text, short n, short size,
                   short left, const Pen *pen)
{
    const unsigned white = pen->white ? 0xFFFF : 0;
    const unsigned behind = pen->behind ? 0xFFFF : ~(0xFFU << left);
    short i, r;

    for (i = 0; i < n * size; i++, top++) {
        const unsigned char *g = Letter(text[size == 2 ? i >> 1 : i]);
        unsigned char *p = top;

        for (r = 0; r < 8 * size; r++, p += pen->row) {
            unsigned bits = size == 1 ? g[r]
                : kDouble[i & 1 ? g[r >> 1] & 15 : g[r >> 1] >> 4];
            unsigned v = INK((unsigned)p[0] << 8 | p[1], bits << left,
                             white, behind);

            p[0] = (unsigned char)(v >> 8);
            p[1] = (unsigned char)v;
        }
    }
}

static void Deep(unsigned char *top, const char *text, short n, short size,
                 short row, short ink, short paper)
{
    short side = (short)(8 * size), half = (short)(size - 1), r, b;

    for (; n > 0; n--, top += side) {
        const unsigned char *g = Letter(*text++);
        unsigned char *p = top;

        for (r = 0; r < side; r++, p += row)
            for (b = 0; b < side; b++) {
                short colour = (g[r >> half] & (128U >> (b >> half))) ? ink : paper;

                if (colour != GK_NO_PAPER) p[b] = (unsigned char)colour;
            }
    }
}

void GkFont_Text(const GkPic *to, short x, short y, const char *text,
                 short ink, short paper, short size)
{
    short side = (short)(8 * size), n, room;
    unsigned char *top;
    Pen pen;

    if (y < 0 || y + side > to->h) return;
    for (; x < 0 && *text; text++) x = (short)(x + side);
    room = (short)(to->w - x);          /* and not x + side, which may not fit in a short */
    for (n = 0; text[n] && room >= side; n++) room = (short)(room - side);
    top = to->bits + (long)to->rowBytes * y + (to->deep ? x : x >> 3);
    if (to->deep) {
        Deep(top, text, n, size, to->rowBytes, ink, paper);
        return;
    }
    pen.row = to->rowBytes;
    pen.white = (unsigned char)(ink == GK_WHITE ? 0xFF : 0);
    pen.behind = (unsigned char)(paper == GK_NO_PAPER ? 0xFF : 0);
    if (x & 7) Across(top, text, n, size, (short)(8 - (x & 7)), &pen);
    else if (size == 1) Small(top, text, n, pen);
    else Double(top, text, n, pen);
}
