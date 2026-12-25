/*
 * test_sdl_tune.c -- gk_tune.c over SDL with a pretended loudspeaker and thread:
 * the worker runs when the test says so, until it has nothing left to do. The
 * music is the demo's, and what must be heard is made here once more.
 */
#include <SDL.h>
#include <setjmp.h>
#include <stdlib.h>
#include "check.h"
#include "fake_speaker.h"
#include "gk_tune.h"
#include "gk_tunes.h"
#include "music.h"

#define RATE 22050

static int sNoThread, sLocked, sPaused = 1, sJoined;
static SDL_ThreadFunction sWork;
static jmp_buf sIdle;

void SDL_CloseAudioDevice(SDL_AudioDeviceID d) { CHECK(d == 7 && !sLocked && sJoined); sOpen--; }
void SDL_LockAudioDevice(SDL_AudioDeviceID d) { CHECK(!sLocked && (d == 7) == (sOpen == 1)); sLocked = 1; }
void SDL_UnlockAudioDevice(SDL_AudioDeviceID d) { CHECK(sLocked && (d == 7) == (sOpen == 1)); sLocked = 0; }
void SDL_PauseAudioDevice(SDL_AudioDeviceID d, int on) { CHECK((d == 7) == (sOpen == 1)); sPaused = on; }

/* SDL's header makes a macro of it on some systems. */
#undef SDL_CreateThread
SDL_Thread *SDL_CreateThread(SDL_ThreadFunction f, const char *name, void *about)
{
    CHECK(name != NULL && about == NULL);
    sWork = f;
    sJoined = sNoThread;
    return sNoThread ? NULL : (SDL_Thread *)&sWork;
}

void SDL_WaitThread(SDL_Thread *t, int *status)
{
    CHECK(t == (SDL_Thread *)&sWork && !status);
    CHECK(sWork(NULL) == 0);            /* it was told to stop */
    sJoined = 1;
}

void SDL_Delay(Uint32 ms) { CHECK(ms > 0); longjmp(sIdle, 1); }

static void Work_All(void)
{
    if (!setjmp(sIdle)) (void)sWork(NULL);
}

/* ---- What must be heard ---- */

static short *sLayer[2], *sEnd, *sUp;
static long sBallLong, sEndLong, sUpLong;

static void Make_Expected(void)
{
    Studio *s = Studio_Open(kGkTunes.band, NULL, NULL);
    const StudioTriad *t = Studio_TriadAt(&kGkTunes.piece[MUSIC_BALL], 5000, RATE);

    CHECK(s && t);
    if (!s || !t) return;
    sBallLong = Studio_Make(s, &kGkTunes.piece[MUSIC_BALL], 1, RATE, &sLayer[0]);
    CHECK(Studio_Make(s, &kGkTunes.piece[MUSIC_BALL], 2, RATE, &sLayer[1]) == sBallLong);
    sEndLong = Studio_Make(s, &kGkTunes.piece[MUSIC_END], 1, RATE, &sEnd);
    sUpLong = Studio_MakeFigure(s, FIGURE_UP, t, RATE, &sUp);
    CHECK(sBallLong > 0 && sEndLong > 0 && sUpLong > 0);
    Studio_Close(s);
}

static Sint16 sOut[60000];

static void Mix(int n)
{
    CHECK(!sPaused);
    sSpec.callback(NULL, (Uint8 *)sOut, 2 * n);
}

static int Near(int a, int b) { return a - b < 3 && b - a < 3; }

/* The first of n samples that is not these of the ball, or n */
static int Same(int from, int n, long at, int layers)
{
    int i;

    for (i = from; i < n; i++, at++) {
        const long k = at % sBallLong;

        if (sOut[i] != sLayer[0][k] + (layers & 2 ? sLayer[1][k] : 0)) break;
    }
    return i;
}

static int Silent(int from, int n)
{
    while (from < n && sOut[from] == 0) from++;
    return from == n;
}

/* ---- */

static int Loudest(int ticks)
{
    int most = 0, i;

    for (; ticks > 0 && !sPaused; ticks--) {
        Mix(367);
        for (i = 0; i < 367; i++) if (sOut[i] > most) most = sOut[i];
    }
    return most;
}

static int Open_Tunes(void)
{
    if (GkTune_Open() == GK_TUNE_NONE) return 0;
    Work_All();
    return 1;
}

enum { LOOPS = MUSIC_BALL, ENDS = MUSIC_END, MISSING = MUSIC_PIECES, FIGURE = FIGURE_UP };
#define ENDS_TICKS ((int)(sEndLong / 367) + 1)
#include "tune_contract.h"

static void None(void)
{
    sNoAudio = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE && GkTune_Why()[0]);
    sNoAudio = 0;
    sNoDevice = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE && sRuns == 0);
    sNoDevice = 0;
    sNoThread = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE && sRuns == 0 && sOpen == 0);
    sNoThread = 0;
    GkTune_Play(MUSIC_BALL, 0);
    CHECK(!GkTune_Figure(FIGURE_UP));
    GkTune_Close();
}

/* Not made yet: silent, and it begins when it is there. */
static void Waits(void)
{
    CHECK(GkTune_Open() == GK_TUNE_FREE && !sPaused);
    CHECK(sSpec.freq == RATE && sSpec.channels == 1 && sSpec.format == AUDIO_S16SYS);
    CHECK(sSpec.samples == 512);
    Mix(500);
    CHECK(Silent(0, 500));
    GkTune_Play(MUSIC_END, 0);
    Mix(500);
    GkTune_Play(MUSIC_BALL, 100);
    CHECK(!GkTune_Figure(FIGURE_UP));
    Mix(500);
    CHECK(Silent(0, 500));
    Work_All();
    Mix(5000);
    CHECK(Same(0, 5000, 0, 3) == 5000);
}

static void Figures(void)
{
    int i;

    CHECK(!GkTune_Figure(FIGURES) && !GkTune_Figure(-1) && GkTune_Figure(FIGURE_UP));
    Mix(5000);
    for (i = 0; i < 5000 && i < sUpLong; i++)
        if (!Near(sOut[i], sLayer[0][5000 + i] + sLayer[1][5000 + i] + sUp[i])) break;
    CHECK(i == 5000 || i == sUpLong);
    Mix((int)sUpLong);
    Mix(1000);
    CHECK(Same(0, 1000, 11000 + sUpLong - 1000, 3) == 1000);
    CHECK(sUpLong > 5000);
}

/* A layer goes where the bar ends, 128 ticks of 1/60.15 s, within 20 ms. */
static void Layers(void)
{
    const int bar = (int)(128 * RATE / STUDIO_TICKS);
    int i;

    GkTune_Play(MUSIC_BALL, 0);         /* 20 ms to fade the one before */
    Mix(441);
    CHECK(Near(sOut[440], 0));
    GkTune_Layers(0);
    Mix(bar + 1000);
    i = Same(0, bar + 1000, 0, 3);
    CHECK(i >= bar && i < bar + 100);
    CHECK(Same(bar + 441, bar + 1000, bar + 441, 1) == bar + 1000);
    GkTune_Layers(-1);
    Mix(bar + 1000);
    CHECK(Same(0, bar - 1000, bar + 1000, 1) == bar - 1000);
    CHECK(Same(bar - 1000 + 441, bar + 1000, 2 * bar + 441, 3) == bar + 1000);
}

static void Quiet(void)
{
    const int bar = (int)(128 * RATE / STUDIO_TICKS);
    const long at = (long)(2 * bar + 2000) + 23990;

    GkTune_Break(60);                   /* 21995 samples, and its time goes on */
    Mix(23990);
    CHECK(Silent(442, 21990) && Same(22500, 23990, at - 23990 + 22500, 3) == 23990);
    GkTune_Volume(50);
    Mix(1);
    CHECK(Near(2 * sOut[0], sLayer[0][at % sBallLong] + sLayer[1][at % sBallLong]));
    GkTune_Volume(100);
    GkTune_On(0);
    CHECK(sPaused);
    GkTune_On(1);
    CHECK(!sPaused);
}

/* Fades, then the next from its start; that one has an end. */
static void Next_One(void)
{
    const int fade = (int)(60 * RATE / STUDIO_TICKS);
    int i;

    GkTune_Play(MUSIC_END, 60);
    Mix(fade + 2000);
    for (i = fade - 200; i < fade + 200 && !Near(sOut[i + 100], sEnd[100]); i++) { }
    for (i -= 2; i < fade + 200 && !(Near(sOut[i], sEnd[0]) && Near(sOut[i + 500], sEnd[500])
                                     && Near(sOut[i + 900], sEnd[900])); i++) { }
    CHECK(i > fade - 30 && i < fade + 30);
    for (i = 0; i < sEndLong; i += 10000) Mix(10000);
    Mix(100);
    CHECK(Silent(0, 100) && !GkTune_Figure(FIGURE_UP));
}

/* In the harmony of the moment: a minor one */
static void Minor_Figure(void)
{
    const long at = (long)(4.5 * 128 * RATE / STUDIO_TICKS);
    const StudioTriad *t = Studio_TriadAt(&kGkTunes.piece[MUSIC_BALL], at, RATE);
    Studio *s = Studio_Open(kGkTunes.band, NULL, NULL);
    short *up;
    long n, i;

    n = Studio_MakeFigure(s, FIGURE_UP, t, RATE, &up);
    CHECK(t && t->minor && t->root > 0 && n > 3000);
    GkTune_Begin_At(1);
    GkTune_Play(MUSIC_BALL, 0);
    Mix((int)(at - (long)(4 * 128 * RATE / STUDIO_TICKS)));
    CHECK(GkTune_Figure(FIGURE_UP));
    Mix(3000);
    for (i = 0; i < 3000 && sOut[i] == sLayer[0][at + i] + sLayer[1][at + i] + up[i]; i++) { }
    CHECK(i == 3000);
    GkTune_Play(GK_SILENCE, 0);
    Mix((int)n);
    free(up);
    Studio_Close(s);
}

static void Takes_And_Rounds(void)
{
    const long second = (long)(4 * 128 * RATE / STUDIO_TICKS);
    long i;

    GkTune_Begin_At(3);                     /* there are two: the second */
    GkTune_Play(MUSIC_BALL, 0);
    GkTune_Begin_At(0);                     /* for the one after it */
    Mix(3000);
    CHECK(Same(0, 3000, second, 3) == 3000);
    for (i = sBallLong - second - 3000; i > 50000; i -= 50000) Mix(50000);
    Mix((int)i + 2000);
    CHECK(Same(0, (int)i + 2000, sBallLong - i, 3) == (int)i + 2000);
    GkTune_Begin_At(4);                     /* the first again */
    GkTune_Play(MUSIC_BALL, 0);
    Mix(2000);
    CHECK(Same(441, 2000, 0, 3) == 2000 || Same(442, 2000, 0, 3) == 2000);
    GkTune_Begin_At(0);
    GkTune_Play(GK_SILENCE, 0);
    Mix(1000);
    CHECK(Silent(442, 1000));
    GkTune_Play(MUSIC_PIECES, 0);
}

/* Shorter than the end that fades */
static void Short_Piece(void)
{
    Studio *s = Studio_Open(kGkTunes.band, NULL, NULL);
    StudioPiece piece = kGkTunes.piece[MUSIC_END];
    float *x;
    long n;

    piece.orders = 0;
    piece.ring = 0.01;
    n = Studio_Sum(s, &piece, 1, RATE, &x);
    CHECK(n == RATE / 100);
    free(x);
    Studio_Close(s);
}

TESTS(Sdl_Tune)
{
    int i, k;

    Make_Expected();
    Short_Piece();
    None();
    Waits();
    Figures();
    Layers();
    Quiet();
    Next_One();
    Minor_Figure();
    Takes_And_Rounds();
    GkTune_Close();
    CHECK(sOpen == 0 && sRuns == 0 && sJoined);
    GkTune_Close();
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    Work_All();                         /* it makes all, asked or not */
    GkTune_Begin_At(0);
    GkTune_Layers(0);                   /* the tune is not there from the start */
    GkTune_Play(MUSIC_BALL, 0);
    Mix(1000);
    CHECK(Same(0, 1000, 0, 1) == 1000);
    GkTune_Volume(50);
    GkTune_Close();
    GkTune_Volume(50);
    CHECK(Open_Tunes());
    GkTune_Play(MUSIC_BALL, 0);
    Mix(1000);
    for (i = k = 0; i < 1000; i++) if (sLayer[0][i] > sLayer[0][k]) k = i;
    CHECK(sLayer[0][k] > 100 && Near(2 * sOut[k], sLayer[0][k]));
    GkTune_Volume(100);
    GkTune_Close();
    Contract();
    free(sLayer[0]);
    free(sLayer[1]);
    free(sEnd);
    free(sUp);
}
