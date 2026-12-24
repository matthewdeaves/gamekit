/*
 * gk_music.h -- Not for games: how gk_tune.c is heard on a Mac, one way with
 * Sound Manager 3 and one with a Mac SE's own driver.
 */
#ifndef GK_MUSIC_H
#define GK_MUSIC_H

/* Called at interrupt level for the samples of the next tick; 0: it is over.
 * With 0 for `out` an effect has the speaker, and only time goes on. */
typedef int (*GkNextTick)(unsigned char *out);

typedef struct {
    int  (*open)(short samples);        /* a tick; 0: not on this Mac */
    void (*close)(void);
    int  (*go)(GkNextTick next);        /* until that gives 0 */
    void (*halt)(void);                 /* silent, and nothing is left behind */
    int  (*running)(void);              /* 0: `next` is not called any more */
    void (*volume)(short percent);
} GkMusicOut;

extern const GkMusicOut kGkChannel;
extern const GkMusicOut kGkSe;          /* on a 68k Mac only */

/* A program that ends without a word leaves neither code of ours nor sound
 * behind: `undo` is called first. One at a time. */
void GkLeave_Open(void (*undo)(void));
void GkLeave_Close(void);

#endif
