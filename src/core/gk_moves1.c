/* gk_moves1.c -- see gk_moves1.h. GkKeep1 is Moves_Cell and Moves_Back of Tiny
 * Thunder src/scroll/moves.c 294d014, GkReady1 Midnight Freight's
 * src/view/ready.c af54db5. */
#include "gk_moves1.h"
#include "gk_pixels.h"

#if !defined(__GNUC__) || !defined(__mc68000__)     /* else gk_moves1_68000.S */
void GkKeep1_Draw(const GkKeep1 *k)
{
    unsigned char *to = k->to, *kept = k->kept;
    const unsigned char *w = k->woven;
    const short down = k->down, up = (short)(16 - down);
    short n;

    for (n = k->rows; n > 0; n--, to += k->row, w += 8, kept += GK_KEEP1_ROW(down)) {
        const unsigned int ink = GET32(w), mask = GET32(w + 4);
        unsigned int was = GET32(to);

        PUT32(kept, was);
        PUT32(to, (was & ~(mask >> down)) | ink >> down);
        if (GK_KEEP1_ROW(down) == 4) continue;
        was = GET16(to + 4);
        PUT16(kept + 4, was);
        PUT16(to + 4, (was & ~(mask << up)) | ink << up);
    }
}

void GkKeep1_Mend(const GkKeep1 *k)
{
    unsigned char *to = k->to;
    const unsigned char *kept = k->kept;
    short n;

    for (n = k->rows; n > 0; n--, to += k->row, kept += GK_KEEP1_ROW(k->down)) {
        PUT32(to, GET32(kept));
        if (GK_KEEP1_ROW(k->down) == 6) PUT16(to + 4, GET16(kept + 4));
    }
}

void GkReady1_Draw(unsigned char *to, short row, const unsigned char *rows, short h)
{
    for (; h > 0; h--, rows += GK_READY1_ROW, to += row) {
        PUT32(to, (GET32(to) & GET32(rows)) | GET32(rows + 4));
        PUT16(to + 4, (GET16(to + 4) & GET16(rows + 8)) | GET16(rows + 10));
    }
}
#endif

void GkReady1_Make(unsigned char *rows, const GkCell1 *cell, short shift)
{
    const unsigned char *mask = cell->mask, *bits = cell->bits;
    const unsigned int wide = 0xFFFFFFFFU << (32 - cell->w);
    const short back = (short)(16 - shift);
    short h;

    for (h = cell->h; h > 0; h--, mask += cell->step, bits += cell->step, rows += GK_READY1_ROW) {
        const unsigned int m = GET32(mask) & wide, ink = GET32(bits) & m;

        PUT32(rows, ~(m >> shift));
        PUT32(rows + 4, ink >> shift);
        PUT16(rows + 8, ~(m << back));
        PUT16(rows + 10, ink << back);
    }
}
