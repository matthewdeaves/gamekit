/*
 * gk_tune.h -- Music: one piece at a time, under the sounds of gk_sound.h,
 * which always win. A Mac plays notes, a PC makes the same pieces richer before
 * they are wanted. CMake's gk_music() puts what the composer's program made
 * into a game, with a header music.h that numbers the pieces: MUSIC_TITLE ...
 * Call it from the game's loop alone, never from an interrupt.
 *
 * At GK_AWAY call GkTune_On(0), at GK_BACK GkTune_On(1): on an old Mac the music
 * holds the one sound driver that every program needs.
 */
#ifndef GK_TUNE_H
#define GK_TUNE_H

/* After GkSound_Open, before GkSound_Close; all the memory is taken here, some
 * 35 to 55 KB on a Mac. GK_TUNE_DEAR: a Mac SE, where music takes a quarter of
 * the time as long as it sounds. Have it on the title and the cards, in a lobby
 * only if the player asks for it, and in play only a piece made for that, with
 * GkTune_Spare. With GK_SILENCE nothing of it runs. An old Mac whose sound driver we do not know: GK_TUNE_NONE, and the
 * other calls do nothing. */
enum { GK_TUNE_NONE, GK_TUNE_DEAR, GK_TUNE_FREE };
int  GkTune_Open(void);
void GkTune_Close(void);

/* Fades what sounds over so many ticks, then begins this one. GK_SILENCE, or a
 * piece that this machine has not: only the first. */
#define GK_SILENCE (-1)
void GkTune_Play(short piece, short fade);
/* Before GkTune_Play: another of the piece's beginnings, any number from 0. */
void GkTune_Take(short take);
/* Which of its layers sound, bit n for layer n; 0 always does. At once if said
 * before GkTune_Play, else where the bar ends. It holds until said again. */
void GkTune_Layers(short bits);

/* How much of the machine's time music may take, in thousandths; 125 until said.
 * While a piece sounds it is measured, and where a bar ends it loses voices, the
 * composer's last ones first, until it fits; one always stays. It has them back
 * after GkTune_Open. Where only the player waits, say 400. On a Mac SE 125 is one
 * voice, 200 two. A PC does its work beforehand and loses none. */
void GkTune_Spare(short thousandths);

int  GkTune_Playing(void);              /* one sounds, or will after the fade */

/* A few notes for an event, in the harmony that sounds. 0: nothing plays that
 * they would fit, or it is a Mac SE's bank, which has none: play a sound. */
int  GkTune_Figure(short figure);
void GkTune_Break(short ticks);         /* silence, while its time goes on */

void GkTune_Volume(short percent);      /* of the sounds'; not on a Mac SE */
void GkTune_On(int on);                 /* off: silent at once, and it waits */

#endif
