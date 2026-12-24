/*
 * gk_dirty.h -- What changed in a picture, as a short list of rectangles in
 * whole words across, for whoever copies it to the screen.
 */
#ifndef GK_DIRTY_H
#define GK_DIRTY_H

#define GK_DIRTY_MOST 48

typedef struct { short x, y, w, h; } GkArea;

typedef struct {
    GkArea a[GK_DIRTY_MOST];
    short n;                    /* 0 when all has been shown */
    short w, h;                 /* the picture's size, at most 32,000 each, w a
                                   multiple of 16 */
} GkDirty;

/* Takes in a rectangle, cut to the picture. One that comes near one of the
 * last few makes that one larger. */
void GkDirty_Add(GkDirty *d, short x, short y, short w, short h);

#endif
