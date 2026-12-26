/*
 * gk_se.h -- Not for games: the loudspeaker of a Mac SE, by way of the sound
 * driver in its ROM. An effect goes before the tune, the tune before the hum.
 * Nothing here on another Mac: GkSe_Open is 0, and no other call may follow.
 */
#ifndef GK_SE_H
#define GK_SE_H

#include "gk_music.h"
#include "gk_snd.h"

#if defined(__powerpc__) || defined(__ppc__)
#define GkSe_Open()    0
#define GkSe_Close()   ((void)0)
#define GkSe_Effect(s) ((void)(s))
#define GkSe_Hum(loop) ((void)(loop))
#define GkSe_Double(s, data) ((void)(s), (data))
#else
int  GkSe_Open(void);                   /* each wants its Close */
void GkSe_Close(void);
void GkSe_Effect(const GkSnd *s);       /* NULL: none any more */
/* GK_SND_TICK samples, copied, over and over until others come; NULL: none */
void GkSe_Hum(const unsigned char *loop);
/* GkSnd_Double on what GkData_Load gave, if there is room: where that is now */
unsigned char *GkSe_Double(GkSnd *s, unsigned char *data);
#endif

#endif
