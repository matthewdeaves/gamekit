/* gk_dirty.c -- see gk_dirty.h. From Crown and Tusk src/rects.c c1dbaad, after
 * Video_Touched in Deep Ping mac/video.c. */
#include "gk_dirty.h"

#define NEAR 8                  /* pixels between two that become one */
#define LOOK_BACK 4             /* the dots of a line come one after another */

static int Near(const GkArea *a, const GkArea *b)
{
    return b->x <= a->x + a->w + NEAR && a->x <= b->x + b->w + NEAR
        && b->y <= a->y + a->h + NEAR && a->y <= b->y + b->h + NEAR;
}

static void Join(GkArea *a, const GkArea *b)
{
    short right = (short)(a->x + a->w), bottom = (short)(a->y + a->h);

    if (b->x + b->w > right) right = (short)(b->x + b->w);
    if (b->y + b->h > bottom) bottom = (short)(b->y + b->h);
    if (b->x < a->x) a->x = b->x;
    if (b->y < a->y) a->y = b->y;
    a->w = (short)(right - a->x);
    a->h = (short)(bottom - a->y);
}

void GkDirty_Add(GkDirty *d, short x, short y, short w, short h)
{
    GkArea *a = d->a + d->n, *stop = d->n > LOOK_BACK ? a - LOOK_BACK : d->a;
    GkArea b;

    if (w <= 0) return;
    w = (short)((x + w + 15) & ~15);            /* now the right edge */
    h = (short)(y + h);                         /* and the bottom */
    if (w > d->w) w = d->w;
    if (h > d->h) h = d->h;
    b.x = (short)(x < 0 ? 0 : x & ~15);
    b.y = (short)(y < 0 ? 0 : y);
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
