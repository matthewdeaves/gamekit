/*
 * gk_voice.h -- Which of a few voices plays the next sound.
 */
#ifndef GK_VOICE_H
#define GK_VOICE_H

#define GK_VOICES 3

typedef struct {
    unsigned long end;          /* the tick it falls silent */
    short rank;                 /* of what it plays, the higher the more it matters;
                                   -1: silent */
} GkVoice;

/* Takes one of n voices for a sound of so many ticks: a silent one, else the
 * one with the lowest rank, of those the one that ends first. An equal rank takes
 * its place, a lower one does not. -1: all play what matters more. */
short GkVoice_Take(GkVoice *v, short n, short rank, unsigned long now,
                   unsigned long ticks);

#endif
