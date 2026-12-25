/*
 * gk_snd.h -- The samples in 'snd ' data of the one kind that our games ship:
 * a resource header of 20 bytes, a sound header of 22, and then 8 bits a
 * sample, 128 being silence, at 11127 a second.
 */
#ifndef GK_SND_H
#define GK_SND_H

#define GK_SND_HEAD 22          /* the sound header, up to the samples */
#define GK_SND_RATE 11127L
#define GK_SND_TICK 185         /* samples */

typedef struct {
    unsigned char *at;          /* the first; even when the data is */
    long length;
} GkSnd;

/* 0: there are none. A header that says more than there is, as in a file cut
 * short, is put right in the data too, for the Mac's Sound Manager reads it. */
int GkSnd_Read(GkSnd *s, unsigned char *data, long size);

/* n samples into twice as many of the 370 words that a Mac SE's hardware plays
 * in a tick, high bytes only: the low ones are the disk drive's. */
void GkSnd_Words(unsigned char *words, const unsigned char *in, short n);

/* A tick of two loops of signed samples, each halved so often, as samples. */
void GkSnd_Add(unsigned char *out, const signed char *a, short soft_a,
               const signed char *b, short soft_b);

#endif
