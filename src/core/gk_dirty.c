/* gk_dirty.c -- see gk_dirty.h. From Crown and Tusk src/rects.c c1dbaad, after
 * Video_Touched in Deep Ping mac/video.c. It runs for every cell: all of it in
 * 16 bits, for which a 68000 takes half the time of 32. */
#include "gk_dirty.h"

#define NEAR 8                  /* pixels between two that become one */
#define LOOK_BACK 4             /* the dots of a line come one after another */

/* Makes `a` hold what lies between these edges too. */
static void Join(GkArea *a, short left, short top, short right, short bottom)
{
    const short wasRight = (short)(a->x + a->w), wasBottom = (short)(a->y + a->h);

    if (a->x < left) left = a->x;               /* mull-ignore: cxx_lt_to_le, equal is equal */
    if (a->y < top) top = a->y;                 /* mull-ignore: cxx_lt_to_le, equal is equal */
    if (wasRight > right) right = wasRight;     /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (wasBottom > bottom) bottom = wasBottom; /* mull-ignore: cxx_gt_to_ge, equal is equal */
    a->x = left;
    a->y = top;
    a->w = (short)(right - left);
    a->h = (short)(bottom - top);
}

/* One of the last few, if it is near; else a new one, or the last if there is
 * no room. */
static void Enter(GkDirty *d, short left, short top, short right, short bottom)
{
    GkArea *a = d->a + d->n;
    short looks = d->n < LOOK_BACK ? d->n : LOOK_BACK;  /* mull-ignore: cxx_lt_to_le, equal is equal */

    for (; looks > 0; looks--) {
        a--;
        /* mull-ignore-next: cxx_gt_to_ge, from word to word it is never just 8 */
        if (left > (short)(a->x + a->w + NEAR) || a->x > (short)(right + NEAR)) continue;
        if (top > (short)(a->y + a->h + NEAR) || a->y > (short)(bottom + NEAR)) continue;
        Join(a, left, top, right, bottom);
        return;
    }
    if (d->n == GK_DIRTY_MOST) {
        Join(&d->a[GK_DIRTY_MOST - 1], left, top, right, bottom);
        return;
    }
    a = &d->a[d->n++];
    a->x = left;
    a->y = top;
    a->w = (short)(right - left);
    a->h = (short)(bottom - top);
}

void GkDirty_Add(GkDirty *d, short x, short y, short w, short h)
{
    short room;

    if (w <= 0) return;                         /* mull-ignore: cxx_le_to_lt, below */
    /* cut in this order: the right edge as given may not fit in a short */
    if (x < 0) { w = (short)(w + x); x = 0; }   /* mull-ignore: cxx_lt_to_le, 0 less */
    if (y < 0) {                                /* mull-ignore: cxx_lt_to_le, 0 less */
        if (h <= 0) return;                     /* mull-ignore: cxx_le_to_lt, below */
        h = (short)(h + y);
        y = 0;
    }
    room = (short)(d->w - x);
    if (w > room) w = room;                     /* mull-ignore: cxx_gt_to_ge, equal is equal */
    room = (short)(d->h - y);
    if (h > room) h = room;                     /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (w <= 0 || h <= 0) return;
    Enter(d, (short)(x & ~15), y, (short)((x + w + 15) & ~15), (short)(y + h));
}
