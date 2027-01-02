/*
 * gk_music.h -- Not for games: how gk_tune.c is heard on a Mac, one way with
 * Sound Manager 3 and one with a Mac SE's own driver.
 */
#ifndef GK_MUSIC_H
#define GK_MUSIC_H

#include "tune.h"

/* Called at interrupt level, with 0 for `last`: the samples of the next tick; 0: it
 * is over. With 0 for `out` an effect has the speaker, and only time goes on. A Mac
 * SE may also get GK_WORDS: nothing is made yet, and before the next tick it calls
 * with its words in place of `out`, for this one: see Tune_Words. */
#define GK_WORDS TUNE_WORDS
typedef int (*GkNextTick)(unsigned char *out, short last);

typedef struct {
    int  (*open)(short samples);        /* a tick; 0: not on this Mac */
    void (*close)(void);
    void (*go)(GkNextTick next);        /* until that gives 0 */
    void (*halt)(void);                 /* silent, and nothing is left behind */
    int  (*running)(void);              /* 0: `next` is not called any more */
    void (*volume)(short percent);
} GkMusicOut;

extern const GkMusicOut kGkChannel;
/* On a 68k Mac only. A game that plays its sounds on an SE by a driver of its own, and not
 * with gk_sound, gives this one itself, `open` giving 0 if that plays no music: then gk_se.c
 * is not in the program, 5 KB. */
extern const GkMusicOut kGkSe;

#endif
