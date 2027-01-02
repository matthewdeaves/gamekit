/*
 * gk_tune.c -- see gk_tune.h. A thread makes all pieces at the start, a second
 * or two for a game, those that are wanted first. The mixer runs in SDL's audio
 * thread; what it uses is changed under the lock of the device. A piece that is
 * not ready begins when it is.
 */
#include <SDL.h>
#include <stdatomic.h>
#include <stdlib.h>
#include "gk_given.h"
#include "gk_tune.h"
#include "gk_tunes.h"
#include "shelf.h"
#if SHELF_PIECES < GK_TUNE_MOST
#error "shelf.h has less room than gk_tune.h promises"
#endif

#define RATE   22050
#define SOFT   (1.0f / 441)     /* a sample: 20 ms from nothing to all */

static SDL_AudioDeviceID sDevice;
static SDL_Thread *sWorker;
static Shelf sShelf;

/* What sounds */
static struct {
    int piece, next;            /* -1: none */
    int take;                   /* for `next` */
    int heard;                  /* the layers until the bar ends */
    long at, bar, toBar, rest;  /* samples */
    long owed;                  /* the rest of `next` */
    float fade, level, open;    /* fade: a sample's part of it */
    float gain[STUDIO_LAYERS];
} sNow;

/* What the game said, before GkTune_Open too */
static struct { int take, layers, off; float volume; } sSaid = { 0, -1, 0, 1 };

static long Samples_Of(double ticks)
{
    return (long)(ticks * RATE / STUDIO_TICKS);
}

/* ---- The worker ---- */

static int SDLCALL Work(void *unused)
{
    (void)unused;
    while (!atomic_load(&sShelf.stop))
        if (!Shelf_Work(&sShelf)) SDL_Delay(50);
    return 0;
}

/* ---- The mixer ---- */

/* Where a take begins: a few sections after another. */
static long Take_At(const StudioPiece *p, int sections, int take)
{
    double ticks = 0;
    int i, first;

    /* mull-ignore-next: cxx_gt_to_ge, of one take it is the first */
    if (sections == 0 || sections > p->orders) return 0;
    first = take % (p->orders / sections) * sections;
    for (i = 0; i < first; i++) ticks += Studio_Ticks(p, p->section[p->order[i]].steps);
    return Samples_Of(ticks);
}

static void Begin(void)
{
    const GkTuneShape *shape;
    int i;

    sNow.piece = sNow.next;
    sNow.next = -1;                     /* mull-ignore: cxx_assign_const, all below 0 are none */
    sNow.fade = 0;
    sNow.rest = sNow.owed;
    if (sNow.owed) sNow.open = 0;       /* as in GkTune_Break */
    if (sNow.piece < 0) return;
    shape = &kGkTunes.shape[sNow.piece];
    sNow.level = 1;
    sNow.at = Take_At(&kGkTunes.piece[sNow.piece], shape->take, sNow.take);
    sNow.bar = sNow.toBar = Samples_Of(shape->bar);
    sNow.heard = sSaid.layers;
    /* mull-ignore-next: cxx_lt_to_le, the sanitizer stops */
    for (i = 0; i < STUDIO_LAYERS; i++) sNow.gain[i] = (float)(sNow.heard >> i & 1);
}

static float Toward(float now, int on)
{
    /* mull-ignore-next: cxx_lt_to_le, 1 is 1 */
    if (on) return now + SOFT < 1 ? now + SOFT : 1;
    /* mull-ignore-next: cxx_gt_to_ge, 0 is 0 */
    return now - SOFT > 0 ? now - SOFT : 0;
}

/* The next sample of the piece, and its time goes on. */
static float One(const short *const *layer, long samples)
{
    float sum = 0;
    int i;

    for (i = 0; i < STUDIO_LAYERS; i++) {
        if (layer[i] == NULL) continue;
        sNow.gain[i] = Toward(sNow.gain[i], sNow.heard >> i & 1);
        sum += layer[i][sNow.at] * sNow.gain[i];
    }
    sNow.open = Toward(sNow.open, sNow.rest == 0);
    if (sNow.rest) sNow.rest--;
    sum *= sNow.level * sNow.open;
    sNow.level -= sNow.fade;
    if (--sNow.toBar <= 0) {
        sNow.toBar = sNow.bar;
        sNow.heard = sSaid.layers;
    }
    if (++sNow.at >= samples) {
        sNow.at = 0;
        if (!kGkTunes.piece[sNow.piece].loops) sNow.level = 0;
    }
    if (sNow.level <= 0) Begin();
    return sum;
}

/* Samples of one piece, at most n; how many. */
static int Run(float *out, int n)
{
    const int piece = sNow.piece;
    const short *layer[STUDIO_LAYERS];
    long samples = 0;       /* mull-ignore: cxx_init_const, what is ready has a layer, and that sets it */
    int i, did;

    /* mull-ignore-next: cxx_replace_scalar_call, seen while a piece is being made, and that has no fixed time */
    if (piece < 0 || !Shelf_Ready(&sShelf, piece)) return n;
    for (i = 0; i < STUDIO_LAYERS; i++)
        layer[i] = Shelf_Look(&sShelf, piece, i, &samples);
    for (did = 0; did < n && sNow.piece == piece; did++) out[did] = One(layer, samples);
    return did;
}

static void SDLCALL Mix(void *unused, Uint8 *stream, int bytes)
{
    static float sum[1024];
    Sint16 *out = (Sint16 *)stream;
    int n = bytes / (int)sizeof(*out), i, did;

    (void)unused;
    for (; n > 0; n -= did, out += did) {
        did = n < 1024 ? n : 1024;      /* mull-ignore: cxx_lt_to_le, equal is equal */
        SDL_zeroa(sum);
        for (i = 0; i < did; i += Run(sum + i, did - i)) { }
        for (i = 0; i < did; i++) {
            sum[i] *= sSaid.volume;
            out[i] = (Sint16)SDL_clamp(sum[i], -32767, 32767);
        }
    }
}

/* ---- */

static int Open_Device(void)
{
    static SDL_AudioSpec want;          /* what is not said is 0 */

    want.freq = RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 1;
    want.samples = 512;
    want.callback = Mix;
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return 0;
    sDevice = SDL_OpenAudioDevice(NULL, 0, &want, NULL, 0);
    if (!sDevice) SDL_QuitSubSystem(SDL_INIT_AUDIO);
    return sDevice != 0;
}

int GkTune_Open(void)
{
    sNow.piece = sNow.next = -1;        /* mull-ignore: cxx_assign_const, all below 0 are none */
    sNow.open = 1;
    if (!Shelf_Open(&sShelf, kGkTunes.band, kGkTunes.piece, kGkTunes.pieces, RATE)) return GK_TUNE_NONE;
    if (Open_Device()) sWorker = SDL_CreateThread(Work, "music", NULL);
    if (!sWorker) {
        GkTune_Close();
        return GK_TUNE_NONE;
    }
    SDL_PauseAudioDevice(sDevice, sSaid.off);
    return GK_TUNE_FREE;
}

void GkTune_Close(void)
{
    if (!sShelf.studio) return;
    Shelf_Stop(&sShelf);
    if (sWorker) SDL_WaitThread(sWorker, NULL);
    sWorker = NULL;
    if (sDevice) {
        SDL_CloseAudioDevice(sDevice);
        SDL_QuitSubSystem(SDL_INIT_AUDIO);
    }
    sDevice = 0;
    Shelf_Close(&sShelf);               /* mull-ignore: cxx_remove_void_call, the sanitizer stops: a leak */
}

void GkTune_Play(short piece, short fade)
{
    const long n = Samples_Of(fade);

    if (!sDevice) return;
    /* mull-ignore-next: cxx_assign_const,cxx_ge_to_gt, all below 0 are silence; the sanitizer stops */
    if (piece < 0 || piece >= kGkTunes.pieces) piece = GK_SILENCE;
    /* mull-ignore-next: cxx_ge_to_gt,cxx_ge_to_lt,cxx_remove_void_call, made a little later, but made; none is wanted: the sanitizer stops */
    if (piece >= 0) Shelf_Want(&sShelf, piece);     /* before the others */
    SDL_LockAudioDevice(sDevice);
    sNow.next = piece;
    sNow.owed = 0;
    sNow.take = sSaid.take;
    if (!sSaid.off && sNow.piece >= 0 && Shelf_Ready(&sShelf, sNow.piece))
        /* mull-ignore-next: cxx_gt_to_ge,cxx_lt_to_le, 1 / 0 is not less than anything, and equal is equal */
        sNow.fade = n > 0 && 1.0f / n < SOFT ? 1.0f / n : SOFT;
    else Begin();
    SDL_UnlockAudioDevice(sDevice);
}

void GkTune_Begin_At(short take)
{
    SDL_LockAudioDevice(sDevice);
    sSaid.take = take;
    SDL_UnlockAudioDevice(sDevice);
}

void GkTune_Layers(short bits)
{
    SDL_LockAudioDevice(sDevice);
    sSaid.layers = bits | 1;
    SDL_UnlockAudioDevice(sDevice);
}

void GkTune_Spare(short thousandths)
{
    (void)thousandths;
}

void GkTune_Break(short ticks)
{
    GK_GIVEN(ticks >= 0);
    SDL_LockAudioDevice(sDevice);
    *(sNow.fade > 0 ? &sNow.owed : &sNow.rest) = Samples_Of(ticks);
    if (sSaid.off) sNow.open = 0;       /* silent from the first sample on */
    SDL_UnlockAudioDevice(sDevice);
}

void GkTune_Volume(short percent)
{
    GK_GIVEN(percent >= 0 && percent <= 100);
    SDL_LockAudioDevice(sDevice);
    sSaid.volume = (float)percent / 100;
    SDL_UnlockAudioDevice(sDevice);
}

/* 1: switched off, 2: another program is in front; or both */
static void Hush(int why, int silent)
{
    sSaid.off = silent ? sSaid.off | why : sSaid.off & ~why;
    SDL_PauseAudioDevice(sDevice, sSaid.off);
}

void GkTune_On(int on) { Hush(1, !on); }
void GkTune_Away(int away) { Hush(2, away); }
