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

/* Sounds 0 to count - 1 have the ids from `first` on, and as many ranks. How
 * many can be heard at once; 0: this machine cannot play, or lacks the memory,
 * and the other calls do nothing. */
short GkSound_Open(short first, const unsigned char *rank, short count);
void GkSound_Close(void);

/* Of several at once play those that matter most first. */
void GkSound_Play(short sound);
/* One of `takes` sounds from `first` on, never the same twice running: for what
 * is heard often. */
void GkSound_Take(short first, short takes);
/* What goes on and on, a motor: two loops added, of GK_SND_TICK signed samples at
 * GK_SND_RATE, each halved so often; NULL: none. They stay until the next call,
 * which may come in every picture: only a change costs time. Off at GK_AWAY and on
 * at GK_BACK (GkSound_On) brings one back after another program had the speaker. On a Mac SE a sound
 * takes their place while it lasts, and so does music. A pitch that goes evenly
 * into a tick, 60.15 Hz times 1, 2, 3 ..., has no seam. */
typedef struct { const signed char *at; short soft; } GkHum;
void GkSound_Hum(GkHum one, GkHum other);
void GkSound_On(int on);                /* off: silent at once */

#endif
