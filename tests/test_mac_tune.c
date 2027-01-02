/*
 * test_mac_tune.c -- Music on a Mac with Sound Manager 3 and, as OLD_MAC, on a
 * pretended Mac SE: its driver's variables, its hardware's 370 words, its task
 * in each vertical blank, and effects from the real gk_speaker.c.
 */
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "gk_data.h"
#include "gk_mac.h"
#include "gk_music.h"
#include "gk_speaker.h"
#include "gk_time.h"
#include "gk_tune.h"
#include "gk_voice.h"
#include "tune.h"
#include "tune_data.h"
#include "toolbox.h"

static unsigned long sNow = 500;

enum { FIRST = 64 + 41 + 10, SECOND = 51 };     /* the tune's two sections */

static int sLoaded, sRoom, sNoRoom;
static int sNoBank, sWrong, sCut;       /* not there; of another kind; tunes cut short */
#ifdef OLD_MAC
static long sCpu = 1;
#define LATER 1350              /* reckoned for what goes into the words after it */
#else
static long sCpu = 5;
#define LATER 0
#endif

#ifndef OLD_MAC
#define HAS_TRAP(trap) ((trap) == _SoundDispatch)
#endif
#define GESTALT(what) ((what) == gestaltProcessorType ? sCpu : 0L)
#include "exit.h"

static unsigned long sMicros, sCost = 1;        /* what a tick of music takes */

unsigned long GkTime_Ticks(void) { return sNow; }

/* Asked before a tick and after it */
unsigned long GkTime_Micros(void)
{
    sMicros += sCost;
    return sMicros;
}

static int Loudest(int ticks);          /* of so many: each Mac has its own */

enum { LOOPS = 0, ENDS = 2, ENDS_TICKS = 36, MISSING = 1 };
static int Open_Tunes(void) { return GkTune_Open() != GK_TUNE_NONE; }
#include "tune_contract.h"

/* The loudest of the round after the first, whose bars were weighed: 105 without
 * the last voice, the drum, and 64 with the first alone. */
static int Second_Round(short piece)
{
    GkTune_Play(GK_SILENCE, 0);
    (void)Loudest(16);
    GkTune_Play(piece, 0);
    (void)Loudest(36);
    return Loudest(32);
}

#ifndef __ppc__
/* 125 thousandths of a tick are 2078 microseconds. */
static void Has_No_Time(int kind)
{
    CHECK(GkTune_Open() == kind);
    sCost = 2078 - LATER;
    CHECK(Second_Round(0) == FIRST);
    sCost = 2700 - LATER;
    GkTune_Play(GK_SILENCE, 0);
    (void)Loudest(16);
    GkTune_Play(0, 0);
    (void)Loudest(12);                          /* a bar */
    GkTune_Spare(163);                          /* 2709 */
    (void)Loudest(23);
    CHECK(Loudest(32) == FIRST - 10);
    CHECK(Second_Round(0) == FIRST - 10);       /* it is remembered, for this one */
    GkTune_Spare(162);
    CHECK(Second_Round(0) == 64);
    GkTune_Spare(1);
    CHECK(Second_Round(0) == 64);               /* one stays */
    GkTune_Spare(1000);
    CHECK(Second_Round(0) == 64);
    GkTune_Close();
    CHECK(GkTune_Open() == kind && Second_Round(0) == FIRST);
    sCost = 0;                                  /* a clock that stands still */
    GkTune_Spare(244);
    CHECK(Second_Round(0) == FIRST);
    GkTune_Spare(243);                          /* 4039 of 4050 */
    CHECK(Second_Round(0) < FIRST);
    GkTune_Spare(1);
    GkTune_Close();
    CHECK(GkTune_Open() == kind && Second_Round(0) == 64);      /* from three to one */
    GkTune_Close();
    CHECK(GkTune_Open() == kind);
    GkTune_On(1);                               /* the tune of before is not there */
    CHECK(Loudest(8) == 0);
    GkTune_Play(0, 0);
    (void)Loudest(8);
    GkTune_Close();
    CHECK(GkTune_Open() == kind);
    GkTune_On(1);
    CHECK(Loudest(8) == 0);
    GkTune_Close();
    sNoBank = 1;                                /* the second time it is not there */
    CHECK(GkTune_Open() == GK_TUNE_NONE && sLoaded == 0 && sRoom == 0);
    sNoBank = 0;
}

/* Each bar is weighed by itself: not with the quick ones before it, and not with
 * what was left of the tune before. */
static void Bar_By_Bar(int kind)
{
    CHECK(GkTune_Open() == kind);
    GkTune_Spare(125);
    sCost = 1;
    CHECK(Second_Round(0) == FIRST);
    sCost = 2700 - LATER;
    (void)Loudest(24);
    sCost = 1;
    CHECK(Second_Round(0) < FIRST);
    GkTune_Close();
    if (kind == GK_TUNE_FREE) return;           /* it makes more than a bar at once */
    CHECK(GkTune_Open() == kind);
    GkTune_Play(0, 0);
    sCost = 60000;
    (void)Loudest(3);                           /* not to the end of a bar */
    sCost = 1;
    CHECK(Second_Round(0) == FIRST);
    GkTune_Play(GK_SILENCE, 0);
    (void)Loudest(16);
    sCost = 2700 - LATER;
    GkTune_Spare(155);                          /* 28345 of 28350, in 11 ticks */
    GkTune_Play(0, 0);
    (void)Loudest(12);
    GkTune_Spare(1000);
    (void)Loudest(23);
    CHECK(Loudest(32) < FIRST);                 /* the first bar was too dear */
    GkTune_Close();
    CHECK(GkTune_Open() == kind);
    GkTune_Play(0, 0);
    (void)Loudest(12);
    GkTune_Spare(162);
    (void)Loudest(23);
    CHECK(Loudest(32) < FIRST);                 /* each later one, by itself */
    GkTune_Close();
}
#endif

/* ---- The bank, and tunes 0 and 2; 2 does not begin again ---- */

static short sStep;             /* 0, 100 or 200: which kind of Mac is expected */

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    const int bank = type == GK_TYPE('T', 'B', 'N', 'K');
    const int piece = id - 1000 - sStep;
    unsigned char *b;

    CHECK(bank ? id == 128 + sStep / 100 : type == GK_TYPE('T', 'U', 'N', 'E'));
    if (!bank) CHECK(piece >= 0 && piece < 64);
    if (sNoBank || (!bank && piece != 0 && piece != 2)) return NULL;
    *size = bank ? (long)sizeof(sBankBytes) : (long)sizeof(kTune) - sCut;
    b = (unsigned char *)malloc((size_t)*size);
    if (!b) return NULL;
    memcpy(b, bank ? sBankBytes : kTune, (size_t)*size);
    if (sStep == 200) b[3] = 2;
    if (piece == 2) b[5] = 0;
    if (bank && sWrong) b[0] = 0;
    sLoaded++;
    return b;
}

void GkData_Free(unsigned char *b)
{
    if (b) sLoaded--;
    free(b);
}

static Ptr Room(long size)
{
    if (sNoRoom && --sNoRoom == 0) return NULL;
    sRoom++;
    return (Ptr)calloc(1, (size_t)size);
}

Ptr NewPtr(long size)               /* the waves */
{
    CHECK(size == 2 * 16 * 256);
    return Room(size);
}
Ptr NewPtrClear(long size) { CHECK(size >= 2 * 370 && size < 900); return Room(size); }
void DisposePtr(Ptr p) { CHECK(p != NULL); sRoom--; free(p); }

/* The other way to be heard */
static int Not_Here(short samples) { return samples < 0; }

#ifdef OLD_MAC
/* ---- A Mac SE ---- */

const GkMusicOut kGkChannel = { Not_Here, NULL, NULL, NULL, NULL, NULL };
long Version_Long(void) { return 0; }
int GkChannel_Open(short samples) { return samples < 0; }
void GkChannel_Close(void) {}
void GkChannel_Mix(short voice, const GkSnd *s) { (void)voice; (void)s; }

static union { long at; char b[0x40000]; } sRom;
static unsigned char sWords[740], sLast;
static struct DCtl sDce;
static DCtlPtr sDcePtr = &sDce;
static DCtlHandle sUnit[4];
static ParamBlockRec sBeep, *sQueue;   /* the first; its qLink the second */
static short sCount;
static Ptr sTask;
static short sPlayed;           /* ticks of the first */
static int sFills, sKills, sWrites, sRefuses, sOtherDriver;

Ptr LMGetUTableBase(void) { return (Ptr)sUnit; }
Ptr LMGetROMBase(void) { return sRom.b; }

Ptr LowMem(long address)
{
    static unsigned char *words = sWords;

    switch (address) {
    case 0x0266: return (Ptr)&words;
    case 0x0270: return (Ptr)&sTask;
    case 0x0274: return (Ptr)&sCount;
    case 0x027A: return (Ptr)&sDcePtr;
    case 0x027F: return (Ptr)&sLast;
    }
    CHECK(address == 0x0266);       /* no other is the driver's */
    return NULL;
}

Ptr NewPtrSys(long size) { CHECK(size >= 6); return Room(size); }

static void Finish(short result)
{
    ParamBlockRec *p = sQueue;

    sPlayed = 0;
    sQueue = (ParamBlockRec *)p->ioParam.qLink;
    sDce.dCtlQHdr.qHead = (QElemPtr)sQueue;
    p->ioParam.ioResult = result;
}

/* The driver's own task: it plays what is there to its end, four ticks. */
void Call_Fill(Ptr fill)
{
    CHECK(fill == sRom.b + 0x1000 + 0x02D0);
    sFills++;
    if (sQueue && ++sPlayed == 4) Finish(0);
    sCount = (short)(sQueue != NULL);           /* once more, or no more */
    memset(sWords, 128, sizeof(sWords));
}

OSErr PBWriteAsync(ParamBlockRec *p)
{
    ParamBlockRec *last = sQueue;

    const short *form = (const short *)p->ioParam.ioBuffer;
    int i, loud = 0;

    CHECK(p->ioParam.ioRefNum == -4 && p->ioParam.qLink == NULL && p != sQueue);
    if (p != &sBeep) {                          /* ours, not a beep: silence at the hardware's speed */
        CHECK(form && form[0] == 0 && form[1] == 1 && form[2] == 0 && p->ioParam.ioReqCount == 6 + 4 * 370);
        for (i = 6; form && i < 6 + 4 * 370; i++) loud |= p->ioParam.ioBuffer[i] != (char)128;
        CHECK(!loud);
    }
    sWrites++;
    if (sRefuses) { p->ioParam.ioResult = -1; return -1; }
    p->ioParam.ioResult = 1;
    if (last) { last->ioParam.qLink = (QElemPtr)p; return noErr; }
    sQueue = p;
    sDce.dCtlQHdr.qHead = (QElemPtr)p;
    sTask = sOtherDriver ? NULL : sRom.b + 0x1000 + 0x02D0;
    sCount = 1;
    return noErr;
}

OSErr KillIO(short driver)
{
    CHECK(driver == -4 && sQueue);
    sKills++;
    while (sQueue) Finish(-27);
    return noErr;
}

/* A vertical blank. What the hardware then plays: all 185 samples are as the
 * first, or 999. */
static int Tick(void)
{
    ProcPtr task;
    unsigned short jump;
    int i;

    sNow++;
    if (sCount && --sCount == 0 && sTask) {
        if (sTask == sRom.b + 0x1000 + 0x02D0) {
            Call_Fill(sTask);
        } else {
            memcpy(&jump, sTask, sizeof(jump));
            memcpy(&task, sTask + sizeof(jump), sizeof(task));
            CHECK(jump == 0x4EF9);
            (*task)();
        }
    }
    for (i = 0; i < 740; i += 2)
        if (sWords[i] != sWords[36] && sWords[i] != sWords[36] - 10) return 999;
    CHECK(sWords[1] == 0 || sWords[1] == 128);  /* the disk drive's bytes */
    return sWords[36] - 128;
}

static int Loudest(int ticks)
{
    int most = 0;

    while (ticks-- > 0) {
        const int now = Tick();

        if (now > most && now != 999) most = now;
    }
    return most;
}

static void Make_Rom(void)
{
    static const unsigned short kFill[] = {
#include "gk_se_fill.h"
    };

    memcpy(sRom.b + 0x1000 + 0x02D0, kFill, sizeof(kFill));
    sDce.dCtlDriver = sRom.b + 0x1000;
    sUnit[3] = &sDcePtr;
}

static void Known_Driver_Only(void)
{
    char *in = sRom.b + 0x1000 + 0x02D0 + 40;

    sUnit[3] = NULL;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sUnit[3] = &sDcePtr;
    ++*in;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    --*in;
    sDce.dCtlDriver = (Ptr)sWords;              /* one in memory */
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sDce.dCtlDriver = sRom.b + 0x1000;
    sNoRoom = 2;                                /* none for the jump */
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    CHECK(sLoaded == 0 && sRoom == 0 && sTrap == &sExit);
    GkTune_Play(0, 0);
    GkTune_On(0);
    GkTune_On(1);
    GkTune_Volume(50);
    CHECK(sWrites == 0);
}

static int sSpread;             /* how often the words were written */

static void Plays(void)
{
    int i;

    CHECK(GkTune_Open() == GK_TUNE_DEAR);
    CHECK(sLoaded == 3 && sRoom == 2 && sTrap != &sExit && sWrites == 0);
    GkTune_Volume(50);                          /* the user's own is not ours */
    GkTune_Play(0, 0);
    CHECK(sWrites == 1);
    CHECK(Tick() == FIRST && sLast == 128 + FIRST);
    CHECK(Tick() == FIRST);
    for (i = 2; i < 24; i++) (void)Tick();
    CHECK(Tick() == SECOND && sFills == 0 && sWrites == 1);
}

/* An effect has the speaker, the tune's time goes on, and it comes back. */
static void Effects_First(void)
{
    static unsigned char data[6 + 400];
    GkSnd s;
    int i;

    memset(data, 128 + 90, sizeof(data));
    s.at = data + 6;
    s.length = 400;
    s.tick = 185;
    GkSpeaker_Start(0, &s);
    CHECK(sWrites == 1 && Tick() == SECOND);
    CHECK(Tick() == 90 && Tick() == 90);
    CHECK(sWords[36] == 128 + 90);
    CHECK(Tick() == 999 && sWords[36] == 128 + 90 && sWords[2 * 18 + 4 * 30] == 128);
    CHECK(Tick() == SECOND);
    GkSpeaker_Start(0, &s);
    (void)Tick();
    CHECK(Tick() == 90);
    GkSpeaker_Stop(0);
    memset(data, 1, sizeof(data));              /* it is not looked at any more */
    CHECK(Tick() == 90 && Tick() == SECOND && sKills == 0);
    GkTune_Play(2, 0);
    (void)Tick();
    GkSpeaker_Stop(0);                          /* no effect, and the tune loses nothing */
    CHECK(Tick() == FIRST);
    GkTune_Play(0, 0);
    for (i = 0; i < 26; i++) (void)Tick();
}

/* Where a sample of a tick lies in the hardware's words: they are written from word 18
 * on, and the last samples at the front. */
static int Has(const unsigned char *at, int n)
{
    int k, bad = 0;

    for (k = 0; k < 185; k++) bad += sWords[2 * ((18 + 2 * k) % 370)] != (k < n ? at[k] : 128);
    return !bad;
}

/* A sound that is another in each sample: tick after tick of it, to its end */
static void Effect_Goes_On(void)
{
    static unsigned char data[6 + 400];
    GkSnd s;
    int i;

    for (i = 0; i < 400; i++) data[6 + i] = (unsigned char)(i * 7 + i / 185 * 50);
    s.at = data + 6;
    s.length = 400;
    s.tick = 185;
    GkSpeaker_Start(0, &s);
    (void)Tick();                               /* what was made before it */
    for (i = 0; i < 3; i++) {
        (void)Tick();
        CHECK(Has(data + 6 + 185 * i, i < 2 ? 185 : 30));
    }
}

#include "gk_se.h"

/* A sound in memory of its own, with room to grow or without; it moves as it is put high */
static char sBlock[42 + 2 * 200], sMoved[42 + 2 * 200];
static Ptr sAt = sBlock;
static long sSize;
static int sLocked = 1, sHigh, sFull;

Handle RecoverHandle(Ptr p) { CHECK(p == sAt); return &sAt; }
void HUnlock(Handle h) { CHECK(h == &sAt && sLocked); sLocked = 0; }
void HLock(Handle h) { CHECK(h == &sAt && sHigh); sLocked = 1; }
void MoveHHi(Handle h)
{
    CHECK(h == &sAt && !sLocked);
    sHigh = 1;
    if (sAt == sMoved) return;
    memcpy(sMoved, sBlock, sizeof(sMoved));
    memset(sBlock, 0, sizeof(sBlock));
    sAt = sMoved;
}
long GetHandleSize(Handle h) { CHECK(h == &sAt); return sSize; }
void SetHandleSize(Handle h, long size)
{
    CHECK(h == &sAt && !sLocked && size == 42 + 2 * 200);
    if (!sFull) sSize = size;
}

static void Effect_Doubled(void)
{
    GkSnd s;
    int i, bad = 0;

    for (i = 0; i < 200; i++) sBlock[42 + i] = (char)(i * 5 + 1);
    s.at = (unsigned char *)sBlock + 42;
    s.length = 200;
    s.tick = 185;
    sSize = 42 + 200;
    sFull = 1;
    CHECK(GkSe_Double(&s, (unsigned char *)sBlock) == (unsigned char *)sMoved);
    CHECK(s.length == 200 && s.tick == 185 && s.at == (unsigned char *)sMoved + 42 && sLocked);
    sFull = 0;
    CHECK(GkSe_Double(&s, (unsigned char *)sMoved) == (unsigned char *)sMoved);
    CHECK(s.length == 400 && s.tick == 370 && s.at == (unsigned char *)sMoved + 42 && sLocked);
    GkSpeaker_Start(0, &s);
    (void)Tick();
    (void)Tick();
    for (i = 0; i < 370; i++) bad += sWords[2 * ((i + 12) % 370)] != (unsigned char)(i / 2 * 5 + 1);
    CHECK(!bad && sLast == sWords[22]);
    (void)Tick();                               /* 30 more, and silence */
    for (i = 0; i < 370; i++)
        bad += sWords[2 * ((i + 12) % 370)] != (i < 30 ? (unsigned char)((185 + i / 2) * 5 + 1) : 128);
    CHECK(!bad);
    (void)Tick();                               /* the tune, in its own way again */
    CHECK(Tick() < 999);
}

/* The words are written where they change, and nowhere else. */
static int Written(int ticks)
{
    int i;

    sSpread = 0;
    for (i = 0; i < ticks; i++) {
        const unsigned char was = sWords[100];

        sWords[100] = 7;
        (void)Tick();
        sSpread += sWords[100] != 7;
        if (sWords[100] == 7) sWords[100] = was;
    }
    return sSpread;
}

/* It ends: silence, for which nothing is written, and the driver is kept for the
 * next sound; after two seconds it has its task back and the request is done. */
static void Over(void)
{
    GkTune_Play(GK_SILENCE, 3);
    CHECK(Written(8) == 5 && Tick() == 0);
    CHECK(sQueue != NULL && sFills == 0);
    CHECK(Written(110) == 0 && sQueue != NULL && sFills == 0);
    CHECK(Written(20) == 4);                    /* by the driver */
    CHECK(sQueue == NULL && sTask == sRom.b + 0x1000 + 0x02D0 && sFills == 4);
    GkTune_Play(GK_SILENCE, 3);
    CHECK(sWrites == 1);
    GkTune_Play(2, 0);                          /* once, 36 ticks */
    CHECK(Written(36) == 36 && sWrites == 2);
    CHECK(Tick() == 0);
}

/* Each sound and each tune finds the driver running, and none waits long. */
static void At_Once(void)
{
    static unsigned char data[6 + 185];
    GkSnd s;
    int i;

    GkTune_Play(2, 0);
    CHECK(sWrites == 2);
    (void)Tick();
    CHECK(Tick() == FIRST);
    for (i = 0; i < 40; i++) (void)Tick();
    memset(data, 128 + 50, sizeof(data));
    s.at = data + 6;
    s.length = 185;
    s.tick = 185;
    GkSpeaker_Start(0, &s);
    CHECK(Tick() == 0 && Tick() == 50 && Tick() == 0);
    CHECK(Written(118) == 0 && sFills == 4);    /* two seconds from its end */
    (void)Tick();
    CHECK(sFills == 5);
    CHECK(Written(5) == 3 && sQueue == NULL && sWrites == 2);
    GkSpeaker_Start(0, &s);
    CHECK(sWrites == 3 && Tick() == 50 && Tick() == 0);
    GkTune_On(0);
    CHECK(sKills == 0);
}

static void Loop(int height)
{
    unsigned char loop[185];

    memset(loop, 128 + height, sizeof(loop));
    GkSpeaker_Hum(loop);
}

/* However long after the last one it comes, also while the driver is on its way
 * out: it is heard. */
static void At_Any_Time(void)
{
    static unsigned char data[6 + 185];
    GkSnd s;
    int i, k, first, heard;

    memset(data, 128 + 50, sizeof(data));
    s.at = data + 6;
    s.length = 185;
    s.tick = 185;
    for (i = 112; i < 126; i++) {
        GkSpeaker_Start(0, &s);
        for (k = 0; k < i; k++) (void)Tick();
        GkSpeaker_Start(0, &s);
        first = Tick();
        heard = (first == 50) + (Tick() == 50) + (Tick() == 50);
        CHECK(heard == 1 && Tick() == 0);
    }
    for (i = 112; i < 126; i++) {
        GkSpeaker_Start(0, &s);
        for (k = 0; k < i; k++) (void)Tick();
        Loop(20);
        (void)Tick();
        (void)Tick();
        CHECK(Tick() == 20 && Tick() == 20);
        GkSpeaker_Hum(NULL);
    }
    for (k = 0; k < 130; k++) (void)Tick();
}

/* A hum is written once, and stays; after an effect or a tune once more. */
static void Hums(void)
{
    static unsigned char data[6 + 370];
    GkSnd s;

    memset(data, 128 + 50, sizeof(data));
    s.at = data + 6;
    s.length = 370;
    s.tick = 185;
    Loop(20);
    (void)Tick();
    CHECK(Tick() == 20 && Written(300) == 0 && Tick() == 20);
    Loop(30);
    CHECK(Tick() == 20 && Tick() == 30 && Written(9) == 0);
    Loop(31);
    Loop(32);                                   /* two between two ticks */
    CHECK(Tick() == 30 && Tick() == 32 && Written(9) == 0);
    Loop(33);
    (void)Tick();
    Loop(32);                                   /* the 33 is on its way, and is left alone */
    CHECK(Tick() == 33 && Tick() == 32);
    Loop(33);
    (void)Tick();
    GkSpeaker_Stop(0);                          /* no effect: the hum comes all the same */
    CHECK(Tick() == 33);
    Loop(32);
    (void)Tick();
    GkSpeaker_Start(0, &s);
    CHECK(Tick() == 32 && Tick() == 50 && Tick() == 50 && Tick() == 32 && Written(9) == 0);
}

static void Hum_And_Tune(void)
{
    unsigned long now;
    int i;

    GkTune_On(1);
    GkTune_Play(2, 0);
    (void)Tick();
    for (i = 0; i < 36; i++) CHECK(Tick() != 32);
    CHECK(Tick() == 32 && Written(200) == 0);
    now = sMicros;
    CHECK(Tick() == 32 && sMicros == now);      /* the tune that is over costs nothing */
    GkSpeaker_Hum(NULL);
    CHECK(Tick() == 32 && Tick() == 0 && Written(100) == 0 && sQueue != NULL);
    CHECK(Written(30) == 4 && sQueue == NULL);
    i = sWrites;
    Loop(33);
    CHECK(Tick() == 33 && sWrites == i + 1);
    GkSpeaker_Hum(NULL);
}

/* SysBeep, say: it waits behind us, and gets the driver. */
static void Beep(void)
{
    int i;

    memset(&sBeep, 0, sizeof(sBeep));
    sBeep.ioParam.ioRefNum = -4;
    (void)PBWriteAsync(&sBeep);
    for (i = 0; i < 4; i++) (void)Tick();       /* our record to its end */
    CHECK(sQueue == &sBeep && sTask == sRom.b + 0x1000 + 0x02D0);
    for (i = 0; i < 4; i++) (void)Tick();
    CHECK(sQueue == NULL && sBeep.ioParam.ioResult == 0);
}

/* What the beep ended does not come back with the next sound. */
static void Somebody_Else(void)
{
    static unsigned char data[6 + 400];
    GkSnd s;

    memset(data, 128 + 90, sizeof(data));
    s.at = data + 6;
    s.length = 400;
    s.tick = 185;
    GkTune_Play(0, 0);
    (void)Tick();
    Beep();
    GkSpeaker_Start(0, &s);
    CHECK(Tick() == 90 && Tick() == 90 && Tick() == 999 && Tick() == 0);
    Beep();
    GkSpeaker_Start(0, &s);
    (void)Tick();
    Beep();
    Loop(33);
    CHECK(Tick() == 33);
    GkSpeaker_Hum(NULL);
    Beep();
    GkTune_On(1);                               /* and the tune comes back */
    CHECK(Tick() == FIRST && sTask != sRom.b + 0x1000 + 0x02D0);
}

static void Will_Not(void)
{
    GkTune_On(0);
    CHECK(Written(130) > 0 && sQueue == NULL);
    sRefuses = 1;
    GkTune_On(1);
    CHECK(sQueue == NULL);
    sRefuses = 0;
    sOtherDriver = 1;                           /* it set a task we do not know */
    GkTune_Play(0, 0);
    CHECK(sQueue == NULL && sTask == NULL);
    sOtherDriver = 0;
    GkTune_Play(0, 0);
    CHECK(Tick() == FIRST);
}

static void Ways_Out(void)
{
    ExitToShell();                              /* without a word */
    CHECK(sExits == 1 && sTrap == &sExit && sLoaded == 0 && sRoom == 0);
    CHECK(sQueue == NULL && sTask == sRom.b + 0x1000 + 0x02D0);
    GkTune_Close();
    CHECK(GkTune_Open() == GK_TUNE_DEAR);
    GkTune_Play(0, 0);
    (void)Tick();
    GkTune_Close();
    CHECK(sTrap == &sExit && sLoaded == 0 && sRoom == 0 && sQueue == NULL);
    CHECK(sTask == sRom.b + 0x1000 + 0x02D0);
}

TESTS(Mac_Tune)
{
    Make_Bank();
    Make_Rom();
    Known_Driver_Only();
    CHECK(GkSpeaker_Open() == 1);
    Plays();
    Effects_First();
    Effect_Goes_On();
    Effect_Doubled();
    Over();
    At_Once();
    At_Any_Time();
    Hums();
    Hum_And_Tune();
    Somebody_Else();
    Will_Not();
    Ways_Out();
    Contract();
    Has_No_Time(GK_TUNE_DEAR);
    Bar_By_Bar(GK_TUNE_DEAR);
}
#else
/* ---- Sound Manager 3 ---- */

const GkMusicOut kGkSe = { Not_Here, NULL, NULL, NULL, NULL, NULL };

static struct SndChannel { int open; } sChannel;
static const SndDoubleBufferHeader *sHead;
static int sNoManager, sQuiet, sNoChannel, sUpps, sNoUpp;
static short sPlays;            /* the next of the two */
static int sWaiting;            /* ticks that are ready */

int GkMac_Manager(void) { return !sNoManager; }

SndDoubleBackUPP NewSndDoubleBackUPP(SndDoubleBackProcPtr p)
{
    if (sNoUpp) return NULL;
    sUpps++;
    return p;
}
void DisposeSndDoubleBackUPP(SndDoubleBackUPP p) { CHECK(p != NULL); sUpps--; }

OSErr SndNewChannel(SndChannelPtr *c, short synth, long init, SndCallBackUPP back)
{
    CHECK(*c == NULL && synth == sampledSynth && init == initMono && !back);
    if (sNoChannel) return -1;
    *c = &sChannel;
    sChannel.open++;
    return noErr;
}

OSErr SndDisposeChannel(SndChannelPtr c, Boolean now)
{
    CHECK(c->open == 1 && now && sWaiting == 0);
    c->open--;
    return noErr;
}

static int Ready(int n) { return (sHead->dbhBufferPtr[n]->dbFlags & dbBufferReady) != 0; }

OSErr SndPlayDoubleBuffer(SndChannelPtr c, SndDoubleBufferHeader *head)
{
    sHead = head;
    CHECK(c->open && sWaiting == 0 && Ready(0) && Ready(1) && head->dbhDoubleBack);
    sWaiting = 2;
    sPlays = 0;
    return noErr;
}

/* Quiet alone ends only what sounds now: the next in the queue would go on. */
OSErr SndDoImmediate(SndChannelPtr c, const SndCommand *what)
{
    static int flushed;

    CHECK(c->open && what->param1 == 0 && (what->cmd == flushCmd || what->cmd == quietCmd));
    if (what->cmd == quietCmd) {
        sQuiet++;
        if (flushed) sWaiting = 0;
    }
    flushed = what->cmd == flushCmd;
    return noErr;
}

static short sSamples;          /* expected: a tick */
static unsigned char sHeard[4 * 370];

/* The Sound Manager plays a tick and wants it filled again. 0: there was none. */
static int One(unsigned char *to)
{
    SndDoubleBufferPtr b;

    if (!sWaiting) return 0;
    b = sHead->dbhBufferPtr[sPlays];
    CHECK(sHead->dbhNumChannels == 1 && sHead->dbhSampleSize == 8 && !sHead->dbhCompressionID);
    CHECK(sHead->dbhSampleRate == (sSamples == 370 ? rate22050hz : rate11025hz));
    CHECK(Ready(sPlays) && b->dbNumFrames == sSamples);
    memcpy(to, b->dbSoundData, sSamples);
    sPlays = (short)!sPlays;
    if (b->dbFlags & dbLastBuffer) {
        sWaiting = 0;
        return 1;
    }
    b->dbFlags = 0;
    (*sHead->dbhDoubleBack)(&sChannel, b);
    sWaiting = Ready(!sPlays) ? 2 : 1;
    return 1;
}

static int Heard(int tick) { return sHeard[tick * sSamples] - 128; }

static unsigned char sTick[370];

/* What the next tick began with, or 999 */
static int Tick(void) { return One(sTick) ? sTick[0] - 128 : 999; }

static void Skip(int ticks) { while (ticks-- > 0) (void)Tick(); }

/* So many ticks begin with this. */
static int All(int ticks, int with)
{
    while (ticks > 0 && Tick() == with) ticks--;
    return ticks == 0;
}

#define MADE 2                  /* ticks that an order finds ready */

/* Four ticks; what the first began with, or 999 if nothing was there. */
static int Buffer(void)
{
    int i, some = 0;

    memset(sHeard, 128, sizeof(sHeard));
    for (i = 0; i < 4; i++) some += One(sHeard + i * sSamples);
    return some ? Heard(0) : 999;
}

static int Loudest(int ticks)
{
    int most = 0, i;

    for (; ticks > 0; ticks -= 4)
        for (i = Buffer() == 999 ? 4 : 0; i < 4; i++) if (Heard(i) > most) most = Heard(i);
    return most;
}

static void None(void)
{
    sStep = 200;
    sNoBank = 1;                                /* no music in this game */
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoBank = 0;
    sWrong = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sWrong = 0;
    sNoRoom = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoRoom = 2;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoManager = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoManager = 0;
    sNoChannel = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoChannel = 0;
    sNoUpp = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoUpp = 0;
    CHECK(sLoaded == 0 && sRoom == 0 && sUpps == 0 && sTrap == &sExit);
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    GkTune_Close();
}

/* A damaged tune is a tune that is not there. */
static void Cut_Short(void)
{
    sCut = 1;
    CHECK(GkTune_Open() == GK_TUNE_FREE && sLoaded == 1);       /* the bank */
    GkTune_Play(0, 0);
    CHECK(Loudest(32) == 0);
    GkTune_Close();
    sCut = 0;
}

#ifdef MAC_68K
/* Which bank for which processor */
static void Kinds(void)
{
    static const struct { long cpu; short step, kind; } kKinds[] = {
        { 0, 0, GK_TUNE_DEAR }, { 1, 0, GK_TUNE_DEAR }, { 3, 100, GK_TUNE_FREE },
        { 4, 100, GK_TUNE_FREE }, { 5, 200, GK_TUNE_FREE }
    };
    int i;

    for (i = 0; i < 5; i++) {
        sCpu = kKinds[i].cpu;
        sStep = kKinds[i].step;
        CHECK(GkTune_Open() == kKinds[i].kind);
        GkTune_Close();
    }
    sCpu = 5;
}
#endif

static void Plays(void)
{
    CHECK(GkTune_Open() == GK_TUNE_FREE && sWaiting == 0);
    sSamples = 370;
    CHECK(sLoaded == 3 && sTrap != &sExit);
    GkTune_Play(1, 0);                          /* it is not there */
    GkTune_Play(64, 0);
    CHECK(sWaiting == 0);
    GkTune_Play(0, 0);
    CHECK(sWaiting == MADE);
    CHECK(Buffer() == FIRST && Heard(1) == 105 && sWaiting == MADE);
    CHECK(Buffer() == 105);
    CHECK(Buffer() == 105 && Buffer() == 41 && Heard(3) == 41);
    CHECK(Buffer() == 41 && Heard(2) == 51 + 41);
    CHECK(Buffer() == 51 + 41);
    CHECK(Buffer() == SECOND);
    GkTune_Volume(50);
    Skip(MADE);
    CHECK(Tick() == SECOND / 2);
    GkTune_Volume(100);
}

/* Said while there was no music */
static void Volume_Before(void)
{
    GkTune_Volume(25);
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    GkTune_Play(0, 0);
    CHECK(Tick() == FIRST / 4);
    GkTune_Close();
    GkTune_Volume(100);
}

static void Orders(void)
{
    GkTune_Play(GK_SILENCE, 100);
    Skip(4);                                    /* it fades now */
    GkTune_Play(0, 100);
    Skip(4);
    GkTune_Begin_At(1);
    GkTune_Play(0, 4);
    GkTune_Begin_At(0);                         /* for the one after it */
    Skip(MADE + 2);
    CHECK(Tick() != SECOND);
    Skip(1);
    CHECK(Tick() == SECOND);                    /* the take after the fade */
    GkTune_Layers(1);
    GkTune_Play(0, 0);
    Skip(MADE);
    CHECK(Tick() == 64);                        /* the first layer alone */
    GkTune_Layers(255);                         /* from tick 12 on, a bar */
    Skip(11);
    CHECK(All(6, 0) && All(8, 51));             /* the second comes in */
    GkTune_Break(12);
    Skip(MADE);
    CHECK(All(12, 0));
}

/* So many ticks and no more: the first voice's next note is at tick 18. */
static void Break_In_Time(void)
{
    GkTune_Play(0, 0);
    Skip(12);
    GkTune_Break(5);                            /* from tick 12 on */
    Skip(MADE);
    CHECK(All(6, 0) && Tick() == 51);
}

static void Ends(void)
{
    int i;

    GkTune_Play(2, 0);
    Skip(MADE + 35);
    CHECK(Tick() == SECOND);
    CHECK(All(MADE, 0) && Tick() == 999);
    GkTune_Play(2, 0);
    while (sWaiting == MADE) Skip(1);
    CHECK(sWaiting == 1);                       /* silent ones */
    GkTune_Play(0, 100);                        /* nothing to fade: at once */
    CHECK(Tick() == FIRST);
    GkTune_Play(GK_SILENCE, 0);
    for (i = 0; i < 3; i++) (void)Buffer();
    CHECK(Buffer() == 999);
}

static void Off(void)
{
    int quiet;

    GkTune_On(0);
    GkTune_Play(0, 0);                          /* kept for later */
    CHECK(sWaiting == 0);
    GkTune_On(1);
    CHECK(sWaiting == MADE && Tick() == FIRST);
    quiet = sQuiet;
    GkTune_On(1);                               /* it plays already */
    CHECK(sQuiet == quiet);
    GkTune_On(0);
    CHECK(sWaiting == 0 && sQuiet == quiet + 1);
    GkTune_On(1);
    CHECK(Tick() == 105);                       /* where it was, 4 ticks on */
    GkTune_On(0);
    GkTune_Play(GK_SILENCE, 0);
    quiet = sQuiet;
    GkTune_On(1);
    CHECK(sWaiting == 0 && sQuiet == quiet);
}

static void Ways_Out(void)
{
    SndDoubleBufferPtr late;

    GkTune_Play(0, 0);
    late = sHead->dbhBufferPtr[0];
    GkTune_On(0);
    late->dbFlags = 0;
    (*sHead->dbhDoubleBack)(&sChannel, late);   /* one that was under way */
    CHECK(sWaiting == 0 && !late->dbFlags);
    GkTune_On(1);
    ExitToShell();
    CHECK(sExits == 1 && sTrap == &sExit && sChannel.open == 0 && sUpps == 0);
    CHECK(sLoaded == 0 && sRoom == 0);
    GkTune_Close();
    GkTune_Play(0, 0);
    CHECK(sWaiting == 0);
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    GkTune_Close();
    CHECK(sTrap == &sExit && sChannel.open == 0 && sLoaded == 0);
}

/* ---- Effects in the music's channel ---- */

static unsigned char sHigh[2000], sLow[2000], sSoft[2000], sRamp[2000];

static GkSnd Snd(unsigned char *at, long length)
{
    GkSnd s;

    s.at = at;
    s.length = length;
    s.tick = GK_SND_TICK;
    return s;
}

static void Make_Effects(void)
{
    int i;

    memset(sHigh, 255, sizeof(sHigh));
    memset(sLow, 0, sizeof(sLow));
    memset(sSoft, 128 + 20, sizeof(sSoft));
    for (i = 0; i < 2000; i++) sRamp[i] = (unsigned char)(i % 200 + 20);
}

/* Each sample, and halfway to the next; a last half tick, and no more */
static void Effect_Alone(void)
{
    GkSnd s = Snd(sRamp, GK_SND_TICK + 101);
    int i, wrong = 0;

    GkChannel_Mix(0, &s);                           /* no music was ever asked for */
    CHECK(sWaiting == MADE && One(sTick));
    for (i = 0; i < GK_SND_TICK; i++) {
        wrong += sTick[2 * i] != sRamp[i];
        wrong += sTick[2 * i + 1] != (sRamp[i] + sRamp[i + 1]) / 2;
    }
    CHECK(wrong == 0 && One(sTick));
    for (i = 0; i < 100; i++) wrong += sTick[2 * i] != sRamp[GK_SND_TICK + i];
    for (i = 200; i < 370; i++) wrong += sTick[i] != 128;
    CHECK(wrong == 0 && All(MADE, 0) && Tick() == 999);
    s.tick = 370;                               /* one that has the music's rate */
    GkChannel_Mix(0, &s);
    CHECK(One(sTick) && sTick[1] == sRamp[1] && sTick[284] == sRamp[284] && sTick[285] == 128);
    GkChannel_Mix(0, NULL);
    CHECK(All(MADE, 0) && Tick() == 999);
}

/* The hum goes round, a tick long, and its seam leads to its beginning. */
static void Hum_In_It(void)
{
    static unsigned char loop[GK_SND_TICK + 1];
    GkSnd hum = Snd(loop, GK_SND_TICK + 1);
    int i, round, wrong = 0;

    for (i = 0; i < GK_SND_TICK; i++) loop[i] = (unsigned char)(28 + i);
    loop[GK_SND_TICK] = loop[0];
    GkChannel_Mix(GK_VOICES, &hum);
    for (round = 0; round < 5; round++) {
        CHECK(One(sTick));
        for (i = 0; i < GK_SND_TICK; i++) wrong += sTick[2 * i] != loop[i];
        wrong += sTick[369] != (loop[184] + loop[0]) / 2;
    }
    CHECK(wrong == 0);
    GkChannel_Mix(GK_VOICES, NULL);
    Skip(MADE);                                 /* what is made already */
    CHECK(All(MADE, 0) && Tick() == 999);
}

/* The music is as loud as without them, and their sum is cut off where the loudest is. */
static void Effect_And_Music(void)
{
    GkSnd soft = Snd(sSoft, 3 * GK_SND_TICK + 1), high = Snd(sHigh, 2000), low = Snd(sLow, 2000);
    int i;

    GkTune_Play(0, 0);
    CHECK(Tick() == FIRST && Tick() == 105);
    GkChannel_Mix(2, &soft);
    CHECK(All(MADE, 105) && All(3, 105 + 20) && Tick() == 105);
    for (i = 0; i < 3; i++) GkChannel_Mix((short)i, &high);
    Skip(MADE);
    CHECK(One(sTick) && sTick[0] == 255 && sTick[369] == 255);
    for (i = 0; i < 3; i++) GkChannel_Mix((short)i, &low);
    Skip(MADE);
    CHECK(One(sTick) && sTick[0] == 0);
    GkChannel_Mix(0, &soft);                        /* in place of that one */
    GkChannel_Mix(1, NULL);
    GkChannel_Mix(2, NULL);
    Skip(MADE);
    CHECK(Tick() > 20);
}

/* Sounds alone, then music at twice the rate, and sounds alone again. */
static void Two_Users(void)
{
    GkSnd hum = Snd(sSoft, GK_SND_TICK + 1);

    sSamples = 185;
    CHECK(GkChannel_Open(GK_SND_TICK) && sChannel.open == 1 && sWaiting == 0);
    GkChannel_Mix(GK_VOICES, &hum);
    CHECK(Tick() == 20 && sTick[184] == 128 + 20 && sWaiting == MADE);
    CHECK(GkTune_Open() == GK_TUNE_FREE && sChannel.open == 1);
    sSamples = 370;                             /* it goes on at once */
    CHECK(Tick() == 20 && sTick[369] == 128 + 20);
    GkTune_Play(0, 0);
    Skip(MADE + 1);
    CHECK(Tick() == 105 + 20);
    GkTune_Close();
    CHECK(sChannel.open == 1);
    Skip(MADE);                                 /* made already */
    CHECK(Tick() == 20);
    GkChannel_Mix(GK_VOICES, NULL);
    Skip(MADE);
    CHECK(All(MADE, 0) && Tick() == 999);
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    GkTune_Play(0, 0);
    GkTune_Close();
    CHECK(sChannel.open == 1 && sWaiting == 0); /* nothing else sounded */
    GkChannel_Close();
    CHECK(sChannel.open == 0 && sRoom == 0);
    CHECK(GkTune_Open() == GK_TUNE_FREE && GkChannel_Open(GK_SND_TICK));
    GkTune_Play(0, 0);
    CHECK(Tick() == FIRST);                     /* the larger tick stays */
    GkChannel_Close();
    CHECK(Tick() == 105);
    GkTune_Close();
}

/* The player ends the music and not the click of his button. */
static void Effect_And_Off(void)
{
    GkSnd soft = Snd(sSoft, 5 * GK_SND_TICK + 1);

    GkTune_Play(0, 0);
    Skip(MADE + 2);
    GkChannel_Mix(1, &soft);
    GkTune_On(0);
    CHECK(sWaiting == MADE);
    Skip(MADE);
    CHECK(All(3, 20));
    GkTune_On(1);                               /* it goes on, in the same stream */
    Skip(MADE);
    CHECK(Tick() == 105 && sWaiting == MADE);
    GkChannel_Mix(1, &soft);
    GkChannel_Mix(1, NULL);
    GkTune_Close();
    CHECK(sWaiting == 0);
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    GkTune_Play(0, 0);
    CHECK(Tick() == FIRST);                     /* nothing is left of it */
}

#ifdef __ppc__
/* A PowerPC is never weighed, and its clock is not asked. */
static void Quick(void)
{
    const unsigned long was = sMicros;

    CHECK(GkTune_Open() == GK_TUNE_FREE);
    GkTune_Spare(1);
    CHECK(Second_Round(0) == FIRST && sMicros == was);
    GkTune_Close();
    GkTune_Spare(125);
}
#endif

TESTS(Mac_Tune)
{
    Make_Bank();
    None();
    Cut_Short();
#ifdef MAC_68K
    Kinds();
#endif
    Make_Effects();
    sSamples = 370;
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    Effect_Alone();
    Hum_In_It();
    Effect_And_Music();
    Effect_And_Off();
    GkTune_Close();
    Two_Users();
    Plays();
    Orders();
    Break_In_Time();
    Ends();
    Off();
    Ways_Out();
    Volume_Before();
    Contract();
#ifdef __ppc__
    Quick();
#else
    Has_No_Time(GK_TUNE_FREE);
    Bar_By_Bar(GK_TUNE_FREE);
#endif
}
#endif
