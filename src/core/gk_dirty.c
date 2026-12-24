/* gk_dirty.c -- see gk_dirty.h. From Crown and Tusk src/rects.c c1dbaad, after
 * Video_Touched in Deep Ping mac/video.c. */
#include "gk_dirty.h"

#define NEAR 8                  /* pixels between two that become one */
#define LOOK_BACK 4             /* the dots of a line come one after another */

static short Least(int a, int b)
{
    return (short)(a < b ? a : b);      /* mull-ignore: cxx_lt_to_le, equal is equal */
}

static short Most(int a, int b)
{
    return (short)(a > b ? a : b);      /* mull-ignore: cxx_gt_to_ge, equal is equal */
}

static int Near(const GkArea *a, const GkArea *b)
{
    /* mull-ignore-next: cxx_le_to_lt, from word to word it is never just 8 */
    return b->x <= a->x + a->w + NEAR && a->x <= b->x + b->w + NEAR
        && b->y <= a->y + a->h + NEAR && a->y <= b->y + b->h + NEAR;
}

static void Join(GkArea *a, const GkArea *b)
{
    short right = Most(a->x + a->w, b->x + b->w);
    short bottom = Most(a->y + a->h, b->y + b->h);

    a->x = Least(a->x, b->x);
    a->y = Least(a->y, b->y);
    a->w = (short)(right - a->x);
    a->h = (short)(bottom - a->y);
}

void GkDirty_Add(GkDirty *d, short x, short y, short w, short h)
{
    /* mull-ignore-next: cxx_lt_to_le, equal is equal */
    GkArea *a = d->a + d->n, *stop = a - (d->n < LOOK_BACK ? d->n : LOOK_BACK);
    GkArea b;

    if (w <= 0) return;
    /* cut without calls, for every cell: a new one costs 60 cycles more with them */
    w = (short)((x + w + 15) & ~15);            /* now the right edge */
    h = (short)(y + h);                         /* and the bottom */
    if (w > d->w) w = d->w;                     /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (h > d->h) h = d->h;                     /* mull-ignore: cxx_gt_to_ge, equal is equal */
    b.x = (short)(x < 0 ? 0 : x & ~15);         /* mull-ignore: cxx_lt_to_le, 0 is 0 */
    b.y = (short)(y < 0 ? 0 : y);               /* mull-ignore: cxx_lt_to_le, 0 is 0 */
    b.w = (short)(w - b.x);
    b.h = (short)(h - b.y);
    if (b.w <= 0 || b.h <= 0) return;
    while (a > stop) {
        if (Near(--a, &b)) {
            Join(a, &b);
            return;
        }
    }
    if (d->n < GK_DIRTY_MOST) d->a[d->n++] = b;
    else Join(&d->a[GK_DIRTY_MOST - 1], &b);
}
