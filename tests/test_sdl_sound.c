/* test_sdl_sound.c -- gk_sound.c over SDL with a pretended loudspeaker: SDL's
 * calls lead here, as the program comes before the library, so nothing hangs on the clock. */
#include <SDL.h>
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "fake_speaker.h"
#include "gk_data.h"
#include "gk_sound.h"
#include "gk_time.h"

#define LONGEST 12000
#define SOUNDS 9
#define ONE (32767 / (128 * 3))         /* a step of a sample, of three voices */

static int sLocked, sLocks, sLoaded, sPaused = 1;
static unsigned long sNow = 1000;

unsigned long GkTime_Ticks(void) { return sNow; }

void SDL_CloseAudioDevice(SDL_AudioDeviceID d) { CHECK(d == 7 && !sLocked); sOpen--; sPaused = 1; }
void SDL_LockAudioDevice(SDL_AudioDeviceID d) { CHECK(d == 7 && sOpen && !sLocked); sLocked = 1; sLocks++; }
void SDL_UnlockAudioDevice(SDL_AudioDeviceID d) { CHECK(d == 7 && sLocked); sLocked = 0; }
void SDL_PauseAudioDevice(SDL_AudioDeviceID d, int on) { CHECK(d == 7 && sOpen); sPaused = on; }

/* ---- Sounds of one height each ---- */

static const struct { int height, size, said; } kSound[SOUNDS] = {
    { 100, 500, 500 }, { -50, 500, 500 }, { 0, 0, 0 },  /* the third is not there */
    { 20, LONGEST, LONGEST }, { 7, 500, 300 },          /* says less than it has */
    { 11, 300, 320 },                                   /* and more */
    { 3, 0, 500 },                                      /* only a header */
    { 5, 300, 1 << 16 }, { 6, 300, 1 << 24 }            /* and much more */
};

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    int i = id - 1000;
    unsigned char *b;

    CHECK(type == GK_TYPE('s', 'n', 'd', ' ') && i >= 0 && i < SOUNDS);
    if (i == 2 || i < 0 || i >= SOUNDS) return NULL;
    b = (unsigned char *)calloc(1, (size_t)(42 + kSound[i].size));
    if (!b) return NULL;
    memset(b + 42, 128 + kSound[i].height, (size_t)kSound[i].size);
    b[24] = (unsigned char)(kSound[i].said >> 24);
    b[25] = (unsigned char)(kSound[i].said >> 16);
    b[26] = (unsigned char)(kSound[i].said >> 8);
    b[27] = (unsigned char)kSound[i].said;
    *size = 42 + kSound[i].size;
    sLoaded++;
    return b;
}

void GkData_Free(unsigned char *b)
{
    if (b) sLoaded--;
    free(b);
}

/* ---- */

/* What comes out of the loudspeaker: n samples, all the same; else -9999 */
static int Heard(int n)
{
    static Sint16 out[LONGEST];
    int i;

    CHECK(!sPaused && !sLocked);
    sSpec.callback(NULL, (Uint8 *)out, n * 2);
    for (i = 1; i < n; i++) if (out[i] != out[0]) return -9999;
    return out[0] / ONE;
}

static void Open(void)
{
    static const unsigned char kRank[SOUNDS] = { 1, 2, 3, 4, 5, 2, 9, 1, 1 };

    CHECK(GkSound_Open(1000, kRank, SOUNDS) == 3);
    CHECK(sLoaded == SOUNDS - 2 && sOpen == 1 && !sPaused);
    CHECK(sSpec.freq == 11127 && sSpec.format == AUDIO_S16SYS && sSpec.channels == 1);
    CHECK(sSpec.samples > 0 && sSpec.samples <= 512);   /* a twentieth of a second */
}

static void One(void)
{
    int before = sLocks;

    CHECK(Heard(10) == 0);
    GkSound_Play(0);
    CHECK(sLocks == before + 1);
    CHECK(Heard(400) == 100 && Heard(100) == 100 && Heard(100) == 0);
    GkSound_Play(4);
    CHECK(Heard(300) == 7 && Heard(200) == 0);
    GkSound_Play(5);
    CHECK(Heard(300) == 11 && Heard(200) == 0);
    GkSound_Play(7);
    CHECK(Heard(300) == 5 && Heard(200) == 0);
    GkSound_Play(8);
    CHECK(Heard(300) == 6 && Heard(200) == 0);
    before = sLocks;
    GkSound_Play(2);
    GkSound_Play(6);
    GkSound_Play(SOUNDS);
    GkSound_Play(-1);
    CHECK(sLocks == before && Heard(10) == 0);
}

/* A voice is taken until its sound has ended by the clock: 12,000 samples are
 * 65 ticks. */
static void Voices(void)
{
    sNow += 100;
    GkSound_Play(3);
    GkSound_Play(1);
    GkSound_Play(1);
    CHECK(Heard(100) == 20 - 50 - 50);
    GkSound_Play(4);                    /* for one that matters less */
    CHECK(Heard(100) == 20 - 50 + 7);
    GkSound_Play(0);                    /* itself matters least */
    CHECK(Heard(100) == 20 - 50 + 7);
    sNow += 100;
    for (sLocks = 0; sLocks < 3;) GkSound_Play(3);
    CHECK(Heard(10) == 60);
    sNow += 64;
    GkSound_Play(0);
    CHECK(Heard(10) == 60);
    sNow += 1;
    GkSound_Play(0);
    CHECK(Heard(10) == 100 + 40);
    sNow += 100;
}

static void Off(void)
{
    GkSound_Play(3);
    GkSound_On(0);
    CHECK(Heard(10) == 0);
    GkSound_Play(0);
    CHECK(Heard(10) == 0);
    GkSound_On(1);
    GkSound_Play(0);
    GkSound_Play(0);
    GkSound_Play(0);
    CHECK(Heard(10) == 300);            /* three voices, at the loudest */
}

/* Away leaves alone what the player chose. */
static void Away(void)
{
    GkSound_Play(3);
    GkSound_Away(1);
    CHECK(Heard(10) == 0);
    GkSound_On(0);
    GkSound_Away(0);
    GkSound_Play(3);
    CHECK(Heard(10) == 0);
    GkSound_Away(2);
    GkSound_On(1);
    GkSound_Play(3);
    CHECK(Heard(10) == 0);
    GkSound_Away(0);
    GkSound_Play(3);
    CHECK(Heard(10) == 20);
    sNow += 100;
    GkSound_On(0);
    GkSound_On(1);
}

/* The hum is there between the sounds, and under them, from end to end. */
static void Hums(void)
{
    static signed char high[GK_SND_TICK], step[GK_SND_TICK];
    static Sint16 out[400];
    int i, most = 0, bad = 0;

    sNow += 100;
    GkSound_On(0);
    GkSound_On(1);
    memset(high, 40, sizeof(high));
    for (i = 0; i < GK_SND_TICK; i++) step[i] = (signed char)(i % 90);
    CHECK(GkSound_Hum(high, 0) && GkSound_Hum(high, 0) && Heard(1000) == 40);
    GkSound_Play(3);
    CHECK(Heard(185) == 60);
    GkSound_Hum(high, 1);
    CHECK(Heard(10) == 40);
    GkSound_On(0);
    CHECK(Heard(175) == 0);
    GkSound_On(1);
    CHECK(Heard(185) == 20);            /* by itself */
    GkSound_Hum(step, 0);
    sSpec.callback(NULL, (Uint8 *)out, sizeof(out));
    for (i = 0; i + 185 < 400; i++) bad += out[i] != out[i + 185];
    for (i = 1; i < 185; i++) bad += out[i] - out[i - 1] != ONE && out[i] != 0;
    for (i = 0; i < 400; i++) if (out[i] > most) most = out[i];
    CHECK(!bad && most == 89 * ONE);
    memset(high, 127, sizeof(high));    /* too loud: no crackle */
    GkSound_Hum(high, 0);
    for (sLocks = 0; sLocks < 3;) GkSound_Play(0);
    CHECK(Heard(10) == 32767 / ONE);
    GkSound_Hum(NULL, 0);
    CHECK(Heard(10) == 300);
    sNow += 100;
}

static void Closed(void)
{
    static const unsigned char kRank[1] = { 1 };
    int before;

    GkSound_Close();
    CHECK(sOpen == 0 && sRuns == 0 && sLoaded == 0);
    before = sLocks;
    GkSound_Play(0);
    GkSound_On(0);
    GkSound_On(1);
    GkSound_Close();
    CHECK(sLocks == before && sRuns == 0);
    Open();                             /* what played before is forgotten */
    CHECK(Heard(10) == 0);
    GkSound_Play(3);
    CHECK(Heard(10) == 20);
    GkSound_Close();
    CHECK(GkSound_Open(1000, kRank, 1) == 3);   /* fewer than before */
    GkSound_Close();
    CHECK(sLoaded == 0);
}

/* Without ranks a fourth sound takes the place of one, whichever it is. */
static void All_Equal(void)
{
    int i;

    CHECK(GkSound_Open(1000, NULL, SOUNDS) == 3);
    for (i = 0; i < 3; i++) CHECK(GkSound_Play(0));
    CHECK(Heard(10) == 300 && GkSound_Play(3) && Heard(10) == 220);
    GkSound_Close();
}

static void Cannot(void)
{
    static const unsigned char kRank[1] = { 1 };

    CHECK(GkSound_Open(1002, kRank, 1) == 0 && sRuns == 0 && sLoaded == 0);   /* no data */
    CHECK(GkSound_Open(1000, kRank, 0) == 3);   /* none asked for: a hum still can be */
    GkSound_Close();
    sNoDevice = 1;
    CHECK(GkSound_Open(1000, kRank, 1) == 0 && sRuns == 0 && sLoaded == 0);
    CHECK(!GkSound_Play(0) && !GkSound_Hum((const signed char *)kRank, 0));
    GkSound_Close();
    sNoAudio = 1;
    CHECK(GkSound_Open(1000, kRank, 1) == 0 && sRuns == 0);
    GkSound_Close();
}

TESTS(Sdl_Sound)
{
    GkSound_On(0);                              /* it counts before the first Open too */
    Open();
    CHECK(GkSound_Hum(NULL, 0));                /* none is asked for: this machine could */
    GkSound_Play(0);
    CHECK(Heard(10) == 0);
    GkSound_On(1);
    One();
    Voices();
    Off();
    Away();
    Hums();
    Closed();
    All_Equal();
    Cannot();
}
