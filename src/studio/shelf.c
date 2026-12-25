/* shelf.c -- see shelf.h. From the composer's repo, studio/ at 5fccf93, where pieces are
 * dropped too. Only the worker writes samples, before `state` says READY; then nobody. */
#include <stdlib.h>
#include <string.h>
#include "shelf.h"

enum { EMPTY, FAILED, READY };

static int Stopped(void *about)
{
    return atomic_load(&((Shelf *)about)->stop);
}

int Shelf_Open(Shelf *s, const StudioBand *band, const StudioPiece *piece, int pieces, int rate)
{
    memset(s, 0, sizeof(*s));
    s->piece = piece;
    s->pieces = pieces;
    s->rate = rate;
    s->studio = Studio_Open(band, Stopped, s);
    return s->studio != 0;
}

void Shelf_Want(Shelf *s, int piece)
{
    atomic_store(&s->on[piece].want, 1);
}

static void Clear(ShelfPiece *p)
{
    int i;

    for (i = 0; i < STUDIO_LAYERS; i++) {
        free(p->layer[i]);
        p->layer[i] = 0;
    }
}

static void Make(Shelf *s, int piece)
{
    ShelfPiece *p = &s->on[piece];
    const int layers = Studio_Layers(&s->piece[piece]);
    int i;

    for (i = 0; i < STUDIO_LAYERS; i++) {
        if (!(layers >> i & 1)) continue;
        p->samples = Studio_Make(s->studio, &s->piece[piece], 1 << i, s->rate, &p->layer[i]);
        if (p->samples) continue;
        Clear(p);
        atomic_store(&p->state, FAILED);
        return;
    }
    atomic_store(&p->state, READY);
}

int Shelf_Work(Shelf *s)
{
    int i, best = -1;

    if (Stopped(s)) return 0;
    for (i = s->pieces - 1; i >= 0; i--) {
        if (atomic_load(&s->on[i].state) != EMPTY) continue;
        if (best < 0 || atomic_load(&s->on[i].want) >= atomic_load(&s->on[best].want)) best = i;
    }
    if (best >= 0) Make(s, best);
    return best >= 0;
}

const short *Shelf_Look(const Shelf *s, int piece, int layer, long *samples)
{
    const ShelfPiece *p = &s->on[piece];

    if (!Shelf_Ready(s, piece)) return 0;
    *samples = p->samples;
    return p->layer[layer];
}

int Shelf_Ready(const Shelf *s, int piece)
{
    return atomic_load(&s->on[piece].state) == READY;
}

void Shelf_Stop(Shelf *s)
{
    atomic_store(&s->stop, 1);
}

void Shelf_Close(Shelf *s)
{
    int i;

    for (i = 0; i < s->pieces; i++) Clear(&s->on[i]);
    Studio_Close(s->studio);
    s->studio = 0;
}
