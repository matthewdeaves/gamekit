/*
 * gk_tunes.h -- Not for games: a game's music as sdl/gk_tune.c finds it. CMake's
 * gk_music() writes the one kGkTunes.
 */
#ifndef GK_TUNES_H
#define GK_TUNES_H

#include "studio.h"

typedef struct { short take, bar; } GkTuneShape;    /* sections, ticks */

typedef struct {
    const StudioBand *band;
    const StudioPiece *piece;
    const GkTuneShape *shape;
    int pieces;
} GkTunes;

extern const GkTunes kGkTunes;

#endif
