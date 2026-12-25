/*
 * shelf.h -- A game's finished music, between three threads that never wait for
 * each other: the game says what it wants first, a worker makes it all, the mixer
 * takes what is there. What is not ready is silent. Needs C11's atomics.
 *
 *   the game's thread    Shelf_Want when the state changes
 *   the worker           while (!quit) if (!Shelf_Work(&shelf)) sleep 50 ms
 *   the mixer            Shelf_Look
 *
 * To end: Shelf_Stop, join the worker, close the audio device, Shelf_Close.
 */
#ifndef SHELF_H
#define SHELF_H
#include <stdatomic.h>
#include "studio.h"

#define SHELF_PIECES 64         /* more do not build: gk_music() */

typedef struct {
    atomic_int want;                    /* before those that have 0 here */
    atomic_int state;                   /* empty, failed or ready */
    short *layer[STUDIO_LAYERS];
    long samples;
} ShelfPiece;

typedef struct {
    const StudioPiece *piece;
    int pieces, rate;
    Studio *studio;                     /* the worker's */
    atomic_int stop;
    ShelfPiece on[SHELF_PIECES];
} Shelf;

int Shelf_Open(Shelf *s, const StudioBand *band, const StudioPiece *piece, int pieces, int rate);
void Shelf_Want(Shelf *s, int piece);
/* Makes one piece. 0: there is nothing to do now. */
int Shelf_Work(Shelf *s);
/* All layers begin together and are `*samples` long, and stay until Shelf_Close.
 * 0: not ready, or no such layer: silence. */
const short *Shelf_Look(const Shelf *s, int piece, int layer, long *samples);
int Shelf_Ready(const Shelf *s, int piece);
void Shelf_Stop(Shelf *s);
void Shelf_Close(Shelf *s);

#endif
