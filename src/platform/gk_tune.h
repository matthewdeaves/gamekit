/*
 * gk_tune.h -- Music: one piece at a time, under the sounds of gk_sound.h,
 * which always win. A Mac plays notes, a PC makes the same pieces richer before
 * they are wanted. CMake's gk_music() puts what the composer's program made
 * (README.md, "Music") into a game, with a header music.h that numbers the pieces: MUSIC_TITLE ...
 * Call it from the game's loop alone, never from an interrupt.
 *
 * Every machine does the same with these calls; tests/tune_contract.h is played to
 * all of them. What Begin_At, Layers, Volume, Spare and On say holds until said
 * again, and also counts when it is said before GkTune_Open.
 */
#ifndef GK_TUNE_H
#define GK_TUNE_H

#define GK_TUNE_MOST 64         /* pieces; more do not build: gk_music() */

/* After GkSound_Open, before GkSound_Close; all the memory is taken here, some
 * 35 to 55 KB on a Mac. GK_TUNE_DEAR: a Mac SE, where music takes an eighth of the
 * time while it sounds, or what GkTune_Spare allows, and fewer voices play. With
 * GK_SILENCE nothing of it runs. GK_TUNE_NONE, 0: no music here, the other calls do
 * nothing or give 0, and Why is a line for the player: too little memory, or a Mac II or later
 * without Sound Manager 3, as with System 7.0. Else Why is "". */
enum { GK_TUNE_NONE, GK_TUNE_DEAR, GK_TUNE_FREE };
int  GkTune_Open(void);
const char *GkTune_Why(void);
void GkTune_Close(void);

/* Fades what sounds over so many ticks, then begins this one. GK_SILENCE, or a
 * piece that this machine has not: only the first. */
#define GK_SILENCE (-1)
void GkTune_Play(short piece, short fade);
/* For the next GkTune_Play, not for what sounds: another of the piece's beginnings,
 * any number from 0. */
void GkTune_Begin_At(short take);
/* Which of its layers sound, bit n for layer n; 0 always does. At once if said
 * before GkTune_Play, else where the bar ends. */
void GkTune_Layers(short bits);

/* How much of the machine's time music may take, in thousandths; 125 until said.
 * While a piece sounds it is measured, and where a bar ends it loses voices, the
 * composer's last ones first, until it fits; one always stays. It has them back
 * after GkTune_Open. Where only the player waits, say 400. On a Mac SE 125 is one
 * voice, 200 two. A PC does its work beforehand and loses none. */
void GkTune_Spare(short thousandths);

/* A few notes for an event, in the harmony that sounds. 0: nothing plays that
 * they would fit, music is off, or it is a Mac SE's bank, which has none: play a sound. */
int  GkTune_Figure(short figure);
void GkTune_Break(short ticks);         /* silence in what sounds, its time goes on */

void GkTune_Volume(short percent);      /* of the sounds'; not on a Mac SE */
/* Off: silent at once, and it waits; a GkTune_Play is kept. Say 0 at GK_AWAY and 1 at
 * GK_BACK: on an old Mac music holds the one sound driver that every program needs.
 * If a beep of the system's took that, music is silent until the next Play or On(1). */
void GkTune_On(int on);

#endif
