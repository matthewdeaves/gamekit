/*
 * test_sdl_takes.c -- gk_tune.c and the studio over SDL with a tiny tune of its own:
 * steps of 10 and 4 ticks, sections of 3 steps and of 2, and far too loud.
 */
#include <SDL.h>
#include <stdlib.h>
#include "check.h"
#include "fake_speaker.h"
#include "gk_tune.h"
#include "gk_tunes.h"

#define RATE 22050
#define MOST 30000

static const StudioInstrument kReed[] = {
    { "reed", { 0, 1, 0.5 }, 2, 15, 0, 15, 15, 1, 0, 0, 0, 0, 1 }
};
static const StudioBand kOwn = { kReed, NULL, NULL, 1, 0, 0, 0, 0 };
static const StudioNote kFirst[] = { { 60, 0, 3 } }, kSecond[] = { { 72, 0, 2 } };
static const StudioNote *const kList[2] = { kFirst, kSecond };
static const short kOne[1] = { 1 }, kOrder[2] = { 0, 1 };
static const StudioSection kSection[2] = {
    { 3, 0, NULL, &kList[0], kOne }, { 2, 0, NULL, &kList[1], kOne }
};
static const StudioPart kPart[1] = { { 0, 0, 0 } };
static const StudioPiece kOwnPiece[1] = {
    { "own", 10, 4, 1, 1, 2, kPart, kSection, kOrder, 0, 0, 100 }
};
static GkTuneShape sShape[1] = { { 1, 14 } };
const GkTunes kGkTunes = { &kOwn, kOwnPiece, sShape, 1 };

void SDL_CloseAudioDevice(SDL_AudioDeviceID d) { CHECK(d == 7); sOpen--; }
void SDL_LockAudioDevice(SDL_AudioDeviceID d) { (void)d; }
void SDL_UnlockAudioDevice(SDL_AudioDeviceID d) { (void)d; }
void SDL_PauseAudioDevice(SDL_AudioDeviceID d, int on) { (void)d; (void)on; }

/* The sample after so many ticks, as the studio counts them, is the first that is heard. */
static void Begins(const short *all, long n, int take, int ticks)
{
    static Sint16 out[MOST];
    const long at = (long)(ticks * RATE / STUDIO_TICKS);
    int i, tries, bad = 0;

    GkTune_Begin_At((short)take);
    for (tries = 0; tries < 500; tries++) {
        GkTune_Play(0, 0);
        sSpec.callback(NULL, (Uint8 *)out, 2000);
        for (i = 0; i < 1000 && !out[i]; i++) {}
        if (i < 1000) break;
        SDL_Delay(10);                  /* the thread is making it */
    }
    CHECK(tries < 500);
    GkTune_On(0);
    GkTune_Play(0, 0);
    GkTune_On(1);
    sSpec.callback(NULL, (Uint8 *)out, 2000);
    for (i = 0; i < 1000; i++) bad += abs(out[i] - all[(at + i) % n]) > 1;
    CHECK(!bad);
}

TESTS(Sdl_Takes)
{
    Studio *s = Studio_Open(&kOwn, NULL, NULL);
    float *sum;
    short *all;
    const long n = Studio_Make(s, &kOwnPiece[0], 1, RATE, &all);
    long i, over = 0, bad = 0;

    CHECK(n > 8000 && Studio_Sum(s, &kOwnPiece[0], 1, RATE, &sum) == n);
    for (i = 0; i < n; i++) {           /* cut off, not turned over */
        const double x = sum[i] * 100.0 * 32767;

        over += x > 32768 || x < -32769;
        bad += x > 32767 ? all[i] != 32767 : x < -32768 ? all[i] != -32768 : abs(all[i] - (int)x) > 2;
    }
    CHECK(over > 1000 && !bad);
    free(sum);
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    Begins(all, n, 0, 0);
    Begins(all, n, 1, 24);              /* 10 + 4 + 10 */
    sShape[0].take = 3;                 /* more than it has */
    Begins(all, n, 1, 0);
    GkTune_Close();
    free(all);
    Studio_Close(s);
}
