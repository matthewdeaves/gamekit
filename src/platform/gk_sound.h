/*
 * gk_sound.h -- Short sounds, each with a rank, 0 to 255: the higher number matters
 * more, and is never cut off for a lower one; an equal one takes the place of the one
 * that ends first. CMake's gk_sounds() makes them from WAV files, as 'snd ' data of the
 * kind in gk_snd.h. Call it from the game's loop alone, never from an interrupt or
 * another thread.
 */
#ifndef GK_SOUND_H
#define GK_SOUND_H

#include "gk_snd.h"

#define GK_SOUND_MOST 96        /* more are not loaded, and are silent */

/* Sounds 0 to count - 1 have the ids from `first` on, and as many ranks; NULL: all equal.
 * All are loaded here: 11 KB for each second. How many can be heard at once; 0: this
 * machine cannot play, or none of them is there, and the other calls do nothing. One that
 * is not there, for want of memory or of its data, is silent. */
short GkSound_Open(short first, const unsigned char *rank, short count);
void GkSound_Close(void);

/* 1, before GkSound_Open: on a Mac SE each sound takes twice its memory, 22 KB for each
 * second, and little more than half the time while it plays, 2 % less of the machine.
 * One that finds no room for that stays as it is. Nothing changes on other Macs. */
void GkSound_Quick(int on);

/* Of several at once play those that matter most first. With Sound Manager 3 it is heard
 * 17 to 33 ms later if another sound or music plays, else at once. 0: it is not there, and more
 * memory for the game may bring it back. */
int  GkSound_Play(short sound);
/* What goes on and on, a motor: a loop of GK_SND_TICK signed samples at GK_SND_RATE,
 * halved so often; NULL: none. It is copied, and stays until the next call, which may
 * come in every picture, and from the same memory filled anew: every 23rd sample is
 * looked at, and only another loop or number costs time. It takes no voice
 * from the sounds. On a Mac SE, which has one, a sound takes its place while it lasts,
 * and so does music. A pitch that goes evenly into a tick, 60.15 Hz times 1, 2, 3 ...,
 * has no seam. 0: this Mac has none, as one before Sound Manager 3 that is no SE. */
int  GkSound_Hum(const signed char *loop, short halves);

/* Off: silent at once. On: the hum is there again, also one that was given while it
 * was off. After a beep of the system's on an old Mac the hum is silent until the next
 * change or On(1). It counts before GkSound_Open too. */
void GkSound_On(int on);
/* 1 at GK_AWAY, 0 at GK_BACK: silent as long, for other programs need the speaker of an old
 * Mac; what the player chose with On stays what it was. */
void GkSound_Away(int away);

#endif
