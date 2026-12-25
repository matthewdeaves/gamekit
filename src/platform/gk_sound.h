/*
 * gk_sound.h -- Short sounds, each with a rank: one that matters more is never
 * cut off for one that matters less. CMake's gk_sounds() makes them from WAV
 * files, as 'snd ' data of the kind in gk_snd.h. Call it from the game's loop
 * alone, never from an interrupt or another thread.
 */
#ifndef GK_SOUND_H
#define GK_SOUND_H

#include "gk_snd.h"

#define GK_SOUND_MOST 96

/* Sounds 0 to count - 1 have the ids from `first` on, and as many ranks. All are
 * loaded here: 11 KB for each second. How many can be heard at once; 0: this machine
 * cannot play, or has the memory for none, and the other calls do nothing. */
short GkSound_Open(short first, const unsigned char *rank, short count);
/* After it: so many are silent, for want of memory or of their data; also where
 * Open said 0 because it was all of them. 0: this machine cannot play at all. */
short GkSound_Missing(void);
void GkSound_Close(void);

/* Of several at once play those that matter most first. */
void GkSound_Play(short sound);
/* What goes on and on, a motor: a loop of GK_SND_TICK signed samples at GK_SND_RATE,
 * halved so often; NULL: none. It is copied, and stays until the next call, which may
 * come in every picture: only another loop or number costs time. It takes no voice
 * from the sounds. On a Mac SE, which has one, a sound takes its place while it lasts,
 * and so does music. A pitch that goes evenly into a tick, 60.15 Hz times 1, 2, 3 ...,
 * has no seam. */
void GkSound_Hum(const signed char *loop, short halves);

/* Off: silent at once. On: the hum is there again, also one that was given while it
 * was off. Say 0 at GK_AWAY and 1 at GK_BACK: other programs need the speaker of an
 * old Mac. After a beep of the system's there the hum is silent until the next change
 * or On(1). It counts before GkSound_Open too. */
void GkSound_On(int on);

#endif
