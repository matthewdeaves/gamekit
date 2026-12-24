/*
 * gk_sound.h -- Short sounds, each with a rank: one that matters more is never
 * cut off for one that matters less. They are 'snd ' data (gk_data.h) as
 * tools make them: a sound header at byte 20, 8 bits, 11127 Hz.
 */
#ifndef GK_SOUND_H
#define GK_SOUND_H

#define GK_SOUND_MOST 32

/* Sounds 0 to count - 1 have the ids from `first` on. How many can be heard at
 * once; 0: this machine cannot play, and the other calls do nothing. */
short GkSound_Open(short first, const unsigned char *rank, short count);
void GkSound_Close(void);

/* Of several at once play those that matter most first. */
void GkSound_Play(short sound);
void GkSound_On(int on);                /* off: silent at once */

#endif
