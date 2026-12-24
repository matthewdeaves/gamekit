/*
 * gk_sound.h -- Short sounds, each with a rank: one that matters more is never
 * cut off for one that matters less. CMake's gk_sounds() makes them from WAV
 * files, as 'snd ' data of the kind in gk_snd.h. Call it from the game's loop
 * alone, never from an interrupt or another thread.
 */
#ifndef GK_SOUND_H
#define GK_SOUND_H

#define GK_SOUND_MOST 32

/* Sounds 0 to count - 1 have the ids from `first` on, and as many ranks. How
 * many can be heard at once; 0: this machine cannot play, or lacks the memory,
 * and the other calls do nothing. */
short GkSound_Open(short first, const unsigned char *rank, short count);
void GkSound_Close(void);

/* Of several at once play those that matter most first. */
void GkSound_Play(short sound);
void GkSound_On(int on);                /* off: silent at once */

#endif
