/* test_mac_sound.c -- Sounds on a Mac with Sound Manager 3 and, as OLD_MAC,
 * on one that has only the Sound Driver. Data over pretended resources. */
#include <string.h>
#include "check.h"
#include "gk_data.h"
#include "gk_leave.h"
#include "gk_se.h"
#include "gk_snd.h"
#include "gk_sound.h"
#include "gk_time.h"
#include "toolbox.h"

struct SndChannel { int commands, quiet, flushed, plays, open, notes; Ptr last; const SoundHeader *loop; };

static struct SndChannel sChannel[4];
static int sChannels, sMostChannels = 4, sKills, sWrites, sLoaded;
static ParamBlockRec *sRequest;
static unsigned long sNow = 100;

#define SAMPLES 1112            /* a tenth of a second: 6 ticks */
typedef union { int align; char b[42 + 2 * SAMPLES]; } Sound;
static Sound sSound[4];
static Ptr sMaster[4];
static int sStuck;              /* the driver does not let go */

/* How far each resource is: a handle that is not locked moves, and one that is
 * locked where it lies cuts the memory in two. */
enum { AWAY, HERE, KEPT, HIGH, LOCKED };
static int sState[4];

static void Go(Handle h, int from, int to)
{
    CHECK(sState[h - sMaster] == from);
    sState[h - sMaster] = to;
}

unsigned long GkTime_Ticks(void) { return sNow; }

/* ---- What has a test of its own: the way out, and a Mac SE's driver ---- */

static void (*sUndo)(void);
void GkLeave_Do(void (*undo)(void)) { sUndo = undo; }
void GkLeave_Forget(void (*undo)(void)) { CHECK(!sUndo || undo == sUndo); sUndo = NULL; }

#ifndef __powerpc__
static int sSe, sSeOpen;        /* this Mac has it */
static const GkSnd *sSeEffect;
static unsigned char sSeLoop[GK_SND_TICK];
static int sSeHum;

int GkSe_Open(void) { sSeOpen += sSe; return sSe; }
void GkSe_Close(void) { CHECK(sSeOpen && !sSeEffect && !sSeHum); sSeOpen--; }
void GkSe_Effect(const GkSnd *s) { CHECK(sSeOpen); sSeEffect = s; }
static int sDoubled;
unsigned char *GkSe_Double(GkSnd *s, unsigned char *data)
{
    CHECK(sSeOpen && s->at == data + 42);
    sDoubled++;
    return data;
}
void GkSe_Hum(const unsigned char *loop)
{
    CHECK(sSeOpen);
    sSeHum = loop != NULL;
    if (loop) memcpy(sSeLoop, loop, sizeof(sSeLoop));
}
#endif

/* ---- Resources 1000 to 1003; 1002 is cut short ---- */

static Ptr sEmpty;
static short sPast = 1005;      /* the first that nobody may ask for */

Handle GetResource(ResType type, short id)
{
    CHECK(type == 'snd ');
    if (id == 1005) return &sEmpty;     /* there, but no room to load it */
    CHECK(id >= 1000 && id < sPast);    /* none that was not asked for */
    if (id < 1000 || id > 1003) return NULL;
    sLoaded++;
    sMaster[id - 1000] = sSound[id - 1000].b;
    Go(&sMaster[id - 1000], AWAY, HERE);
    return &sMaster[id - 1000];
}

void ReleaseResource(Handle h) { Go(h, HIGH, AWAY); sLoaded--; }

Handle RecoverHandle(Ptr p)
{
    int i;

    for (i = 0; i < 4; i++)
        if (p == sSound[i].b) return &sMaster[i];
    return NULL;
}

void HNoPurge(Handle h) { Go(h, HERE, KEPT); }
void MoveHHi(Handle h) { Go(h, KEPT, HIGH); }
void HLock(Handle h) { Go(h, HIGH, LOCKED); }
void HUnlock(Handle h) { Go(h, LOCKED, HIGH); }
long GetHandleSize(Handle h) { return h == &sMaster[2] ? 42 : (long)(42 + SAMPLES); }

/* ---- The Sound Manager and the driver ---- */

#ifndef OLD_MAC
#define HAS_TRAP(trap) ((trap) == _SoundDispatch)
#endif
#include "trap_table.h"

static int sManager = 3;        /* its version */

#ifdef __powerpc__
NumVersion SndSoundManagerVersion(void)
{
    NumVersion v;

    v.majorRev = (unsigned char)sManager;
    v.minorRev = 0x20;
    return v;
}
#else
long Version_Long(void) { return (long)sManager << 24 | 0x208003; }
#endif

OSErr SndNewChannel(SndChannelPtr *c, short synth, long init, SndCallBackUPP callback)
{
    CHECK(*c == NULL && synth == sampledSynth && init == initMono && !callback);
    if (sChannels == sMostChannels) return -1;
    *c = &sChannel[sChannels++];
    (*c)->open = 1;
    return noErr;
}

OSErr SndDisposeChannel(SndChannelPtr c, Boolean now)
{
    CHECK(c->open && now);
    c->open = 0;
    sChannels--;
    return noErr;
}

OSErr SndDoImmediate(SndChannelPtr c, const SndCommand *what)
{
    CHECK(c->open && what->param1 == 0);
    if (what->cmd == bufferCmd) {
        c->plays++;
        c->last = (Ptr)what->param2;
    }
    if (what->cmd == soundCmd) c->loop = (const SoundHeader *)what->param2;
    if (what->cmd == freqCmd) CHECK(c->loop && what->param2 == kMiddleC && ++c->notes == 1);
    if (what->cmd == quietCmd) c->quiet++, c->notes = 0;
    if (what->cmd == flushCmd) CHECK(++c->flushed == c->quiet);
    c->commands++;
    return noErr;
}

OSErr PBWriteAsync(ParamBlockRec *p)
{
    CHECK(p->ioParam.ioResult == 0 && p->ioParam.ioRefNum == -4);
    sRequest = p;
    p->ioParam.ioResult = 1;
    sWrites++;
    return noErr;
}

OSErr KillIO(short driver)
{
    CHECK(driver == -4);
    sKills++;
    if (!sStuck) sRequest->ioParam.ioResult = -27;
    return noErr;
}

/* ---- */

static void Open(int voices)
{
    unsigned char rank[5];              /* the game need not keep it */
    int i;

    for (i = 0; i < 4; i++) {
        memset(sSound[i].b, 0, 42);
        memset(sSound[i].b + 36, 1, 4); /* where the loop ends: the driver's record begins there */
        sSound[i].b[26] = SAMPLES >> 8;
        sSound[i].b[27] = SAMPLES & 0xFF;
    }
    memcpy(rank, "\1\5\11\3\11", 5);
    CHECK(GkSound_Open(1000, rank, 5) == voices);
    memset(rank, 0, 5);
    CHECK(sLoaded == 3);                /* the short one is not kept */
}

/* Two loops of a tick */
static signed char sHigh[GK_SND_TICK], sLow[GK_SND_TICK];
static void Make_Hums(void)
{
    int i;

    for (i = 0; i < GK_SND_TICK; i++) {
        sHigh[i] = (signed char)(i % 100 - 50);
        sLow[i] = (signed char)(i & 1 ? -40 : 41);
    }
}

/* The speaker plays this loop, halved so often. */
static int Right(const unsigned char *at, const signed char *loop, int halves)
{
    int i, bad = 0;

    for (i = 0; i < GK_SND_TICK; i++) bad += at[i] != ((loop[i] + 128) >> halves) + 128 - (128 >> halves);
    return !bad;
}

#ifdef OLD_MAC
/* On a Mac SE all goes to gk_se.c. */
static void On_An_Se(void)
{
    sSe = 1;
    Open(1);
    CHECK(sSeOpen == 1 && sUndo && !sDoubled);
    GkSound_Play(1);
    CHECK(sSeEffect && sSeEffect->at == (unsigned char *)sSound[1].b + 42 && sSeEffect->length == SAMPLES);
    CHECK(GkSound_Hum(sHigh, 0) && sSeHum && Right(sSeLoop, sHigh, 0));
    GkSound_On(0);
    CHECK(!sSeEffect && !sSeHum);
    GkSound_On(1);
    CHECK(sSeHum && Right(sSeLoop, sHigh, 0)); /* it is back by itself */
    sSeHum = 0;                         /* a beep of the system's took the driver */
    GkSound_On(1);
    CHECK(sSeHum);
    GkSound_Hum(NULL, 0);
    CHECK(!sSeHum);
    GkSound_Play(1);
    GkSound_Hum(sHigh, 0);
    if (sUndo) (*sUndo)();                         /* as when the program is ended */
    CHECK(sSeOpen == 0 && !sUndo);
    GkSound_Close();
    CHECK(sSeOpen == 0 && sLoaded == 0 && sWrites == 0 && sKills == 0);
    GkSound_Quick(1);
    Open(1);
    CHECK(sDoubled == sLoaded && sDoubled > 1);
    GkSound_Close();
    sSe = sDoubled = 0;                 /* on another Mac nothing changes */
    Open(1);
    CHECK(!sDoubled);
    GkSound_Close();
    GkSound_Quick(0);
    sSe = 1;
    Open(1);
    CHECK(!sDoubled);
    GkSound_Close();
    sSe = 0;
}

static void Play(void)
{
    const char *at = sSound[1].b + 36;
    const short *form = (const short *)at;

    CHECK(sChannels == 0);
    CHECK(!GkSound_Hum(sHigh, 0) && !GkSound_Hum(sHigh, 0));    /* this Mac cannot, and says so */
    CHECK(GkSound_Play(1) && !GkSound_Play(2) && !GkSound_Play(4) && !GkSound_Play(5) && !GkSound_Play(-1));
    CHECK(sWrites == 1 && sKills == 0);
    CHECK(sRequest->ioParam.ioBuffer == at && !memcmp(at, "\0\0\0\0", 4));      /* free form, half speed */
    CHECK(form[0] == 0 && form[1] == 0 && form[2] == (short)0x8000);
    CHECK(sRequest->ioParam.ioReqCount == SAMPLES + 6);
    GkSound_Play(0);                    /* matters less */
    CHECK(sWrites == 1);
    sNow += 6;
    GkSound_Play(1);                    /* the same again cuts it off */
    CHECK(sWrites == 2 && sKills == 1);
    sRequest->ioParam.ioResult = 0;
    sNow += 7;
    GkSound_Play(0);
    CHECK(sWrites == 3 && sKills == 1);
    GkSound_On(0);
    CHECK(sKills == 2);
    GkSound_On(1);
    GkSound_Play(0);
    CHECK(sWrites == 4);
    sStuck = 1;
    GkSound_Play(1);                    /* its one request is still in use */
    CHECK(sWrites == 4 && sKills == 3);
    sStuck = 0;
    GkSound_Close();
    CHECK(sKills == 4 && sLoaded == 0);
}
#else
static const unsigned char kOne[5] = { 1, 1, 1, 1, 1 };

/* How many it began, on all three */
static int Plays(void)
{
    return sChannel[0].plays + sChannel[1].plays + sChannel[2].plays;
}

static void Hums(void)
{
    const struct SndChannel *c = &sChannel[3];
    const unsigned char *at;
    int commands;

    CHECK(GkSound_Open(1000, NULL, 0) == 3 && sChannels == 3);  /* a game with a hum alone */
    GkSound_Close();
    Open(3);
    CHECK(sChannels == 3);
    GkSound_Hum(NULL, 0);
    CHECK(sChannels == 3);              /* no channel for nothing */
    GkSound_Hum(sHigh, 1);
    CHECK(sChannels == 4 && c->notes == 1 && c->loop);
    if (!c->loop) return;
    at = (const unsigned char *)c->loop->samplePtr;
    CHECK(c->loop->length == GK_SND_TICK && c->loop->loopStart == 0 && c->loop->loopEnd == GK_SND_TICK);
    CHECK(c->loop->sampleRate == rate11khz && c->loop->baseFrequency == kMiddleC && c->loop->encode == 0);
    CHECK(Right(at, sHigh, 1));
    commands = c->commands;
    GkSound_Hum(sLow, 2);
    CHECK(Right(at, sLow, 2) && c->commands == commands);
    GkSound_Hum(sHigh, 0);
    CHECK(Right(at, sHigh, 0) && c->commands == commands);
    sHigh[1] = 9;                       /* one that is not looked at: the same loop */
    GkSound_Hum(sHigh, 0);
    CHECK(at[1] == 128 - 49);
    sHigh[184] = 9;                     /* the last that is */
    GkSound_Hum(sHigh, 0);
    CHECK(at[184] == 128 + 9 && at[1] == 128 + 9);
    GkSound_Hum(sHigh, 1);
    CHECK(Right(at, sHigh, 1));
    sHigh[1] = 80;
    GkSound_Hum(sHigh, 1);              /* as loud as before: the same */
    CHECK(at[1] == 128 + 4);
    Make_Hums();
    GkSound_Hum(NULL, 0);
    CHECK(c->quiet == 1 && c->notes == 0);
    GkSound_Hum(sHigh, 0);
    CHECK(c->notes == 1 && sChannels == 4);
}

static void Hums_And_Off(void)
{
    const struct SndChannel *c = &sChannel[3];

    GkSound_On(0);
    CHECK(c->quiet == 2);
    GkSound_Hum(sLow, 2);
    CHECK(c->notes == 0);
    GkSound_On(1);
    CHECK(c->notes == 1 && Right((unsigned char *)c->loop->samplePtr, sLow, 2)); /* what was said meanwhile */
    GkSound_Close();
    CHECK(sChannels == 0 && c->quiet == 3 && !sUndo);
    GkSound_Hum(sHigh, 0);
    CHECK(sChannels == 0);
    sMostChannels = 3;                  /* none left for it */
    Open(3);
    GkSound_Hum(sHigh, 0);
    GkSound_Hum(NULL, 0);
    CHECK(sChannels == 3 && c->quiet == 3);
    sMostChannels = 4;
    GkSound_Close();
}

static void Play(void)
{
    int i;

    CHECK(sChannels == 3);
    GkSound_Play(1);
    CHECK(sChannel[0].plays == 1 && sChannel[0].last == sSound[1].b + 42 - GK_SND_HEAD);
    GkSound_Play(3);
    GkSound_Play(3);
    CHECK(sChannel[1].plays == 1 && sChannel[2].plays == 1);
    GkSound_Play(0);
    CHECK(Plays() == 3);
    sNow += 5;
    GkSound_Play(0);
    CHECK(Plays() == 3);
    sNow += 1;
    GkSound_Play(0);
    CHECK(sChannel[0].plays == 2 && sChannel[0].last == sSound[0].b + 42 - GK_SND_HEAD);
    GkSound_Play(2);                    /* no data; not in the list */
    GkSound_Play(4);
    GkSound_Play(5);
    GkSound_Play(-1);
    CHECK(Plays() == 4);
    GkSound_On(0);
    CHECK(sChannel[0].quiet == 3 && sChannel[2].quiet == 2);
    CHECK(sChannel[0].flushed == 3);
    GkSound_Play(1);
    CHECK(Plays() == 4);
    GkSound_On(1);
    GkSound_Play(1);
    CHECK(Plays() == 5);
    GkSound_Close();
    CHECK(sChannels == 0 && sLoaded == 0 && sWrites == 0);
    Open(3);
    for (i = 0; i < 3; i++) GkSound_Play(1);
    GkSound_Close();
    GkSound_On(0);                      /* no channel is there to be quiet */
    GkSound_On(1);
    GkSound_Play(0);
    GkSound_Close();
    CHECK(Plays() == 8);
    Open(3);                            /* what played before is forgotten */
    for (i = 0; i < 3; i++) GkSound_Play(0);
    CHECK(Plays() == 11 && sChannel[0].last == sSound[0].b + 42 - GK_SND_HEAD);
    GkSound_Close();
    sMostChannels = 0;                  /* no channel to be had: silent */
    CHECK(GkSound_Open(1000, kOne, 5) == 0);
    GkSound_Play(1);
    sMostChannels = 4;                  /* fewer sounds than before */
    CHECK(GkSound_Open(1000, kOne, 1) == 3);
    GkSound_Play(1);
    GkSound_Close();
    CHECK(sLoaded == 0 && Plays() == 11);
}
#endif

static void No_Room_For_It(void)
{
    static const unsigned char rank[1] = { 1 };

    CHECK(GkSound_Open(1005, rank, 1) == 0 && sLoaded == 0);
}

/* Those it has no place for are not loaded, and silent. */
static void Too_Many(void)
{
    static const unsigned char rank[GK_SOUND_MOST + 4];

    sPast = 1000 + GK_SOUND_MOST;
    CHECK(GkSound_Open(1000, rank, GK_SOUND_MOST + 4) > 0);
    GkSound_Close();
}

TESTS(Mac_Sound)
{
    No_Room_For_It();
    Make_Hums();
#ifdef OLD_MAC
    On_An_Se();
    Open(1);
#else
    sManager = 2;                       /* it knows no bufferCmd */
    Open(1);
    CHECK(sChannels == 0);
    GkSound_Close();
    sManager = 3;
    Open(3);
#endif
    Play();
#ifndef OLD_MAC
    Hums();
    Hums_And_Off();
#endif
    Too_Many();
    GkData_Free(NULL);
}
