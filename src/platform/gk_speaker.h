/*
 * gk_speaker.h -- Not for games: what gk_sound.c needs of each machine. One
 * voice plays one sound at a time, from its samples where they lie.
 */
#ifndef GK_SPEAKER_H
#define GK_SPEAKER_H

#include "gk_snd.h"

short GkSpeaker_Open(void);             /* how many voices, at most GK_VOICES */
void  GkSpeaker_Close(void);            /* no sample is read after it */
/* Makes it quicker to play, for more memory, if this machine can: where `data` is now */
unsigned char *GkSpeaker_Double(GkSnd *s, unsigned char *data);
void  GkSpeaker_Start(short voice, const GkSnd *s);     /* in place of another */
void  GkSpeaker_Stop(short voice);
int   GkSpeaker_Hum(const unsigned char *loop);     /* as GkSe_Hum in mac/gk_se.h; 0: it cannot */

#endif
