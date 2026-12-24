/*
 * test_mac_tune.c -- Music on a Mac with Sound Manager 3 and, as OLD_MAC, on a
 * pretended Mac SE: its driver's variables, its hardware's 370 words, its task
 * in each vertical blank, and effects from the real gk_speaker.c.
 */
#include <stdlib.h>
#include "check.h"
#include "gk_data.h"
#include "gk_music.h"
#include "gk_speaker.h"
#include "gk_time.h"
#include "gk_tune.h"
#include "tune.h"
#include "tune_data.h"
#include "toolbox.h"

static unsigned long sNow = 500;
static char sNoTrap;
#ifdef OLD_MAC
#define OTHER_TRAP(trap) &sNoTrap
#else
#define OTHER_TRAP(trap) ((trap) == _SoundDispatch ? (UniversalProcPtr)&sNow : &sNoTrap)
#endif
#include "exit.h"

enum { FIRST = 64 + 41 + 10, SECOND = 51 };     /* the tune's two sections */

static int sLoaded, sRoom, sNoRoom;
static int sNoBank, sWrong;     /* not there; of another kind */
#ifdef OLD_MAC
static long sCpu = 1;
#else
static long sCpu = 5;
#endif

unsigned long GkTime_Ticks(void) { return sNow; }

OSErr Gestalt(OSType what, long *answer)
{
    CHECK(what == gestaltProcessorType);
    *answer = sCpu;
    return sCpu ? noErr : -1;
}

/* ---- The bank, and tunes 0 and 2; 2 does not begin again ---- */

static short sStep;             /* 0, 100 or 200: which kind of Mac is expected */

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    const int bank = type == GK_TYPE('T', 'B', 'N', 'K');
    const int piece = id - 1000 - sStep;
    unsigned char *b;

    CHECK(bank ? id == 128 + sStep / 100 : type == GK_TYPE('T', 'U', 'N', 'E'));
    if (!bank) CHECK(piece >= 0 && piece < 32);
    if (sNoBank || (!bank && piece != 0 && piece != 2)) return NULL;
    *size = bank ? (long)sizeof(sBankBytes) : (long)sizeof(kTune);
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

Ptr NewPtr(long size) { CHECK(size == 2 * 16 * 256); return Room(size); }
void DisposePtr(Ptr p) { CHECK(p != NULL); sRoom--; free(p); }

/* The other way to be heard */
static int Not_Here(short samples) { return samples < 0; }

#ifdef OLD_MAC
/* ---- A Mac SE ---- */

const GkMusicOut kGkChannel = { Not_Here, NULL, NULL, NULL, NULL, NULL };
long Version_Long(void) { return 0; }
OSErr SndNewChannel(SndChannelPtr *c, short synth, long init, SndCallBackUPP back)
{ (void)c; (void)synth; (void)init; (void)back; return -1; }
OSErr SndDisposeChannel(SndChannelPtr c, Boolean now) { (void)c; (void)now; return -1; }
OSErr SndDoImmediate(SndChannelPtr c, const SndCommand *what) { (void)c; (void)what; return -1; }

static union { long at; char b[0x40000]; } sRom;
static unsigned char sWords[740], sLast;
static struct DCtl sDce;
static DCtlPtr sDcePtr = &sDce;
static DCtlHandle sUnit[4];
static ParamBlockRec *sQueue;   /* the first; its qLink the second */
static short sCount;
static Ptr sTask;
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

    sQueue = (ParamBlockRec *)p->ioParam.qLink;
    sDce.dCtlQHdr.qHead = (QElemPtr)sQueue;
    p->ioParam.ioResult = result;
}

/* The driver's own task: it plays what is there to its end. */
void Call_Fill(Ptr fill)
{
    CHECK(fill == sRom.b + 0x1000 + 0x02D0);
    sFills++;
    if (sQueue) Finish(0);
    sCount = (short)(sQueue != NULL);           /* once more, or no more */
    memset(sWords, 128, sizeof(sWords));
}

OSErr PBWriteAsync(ParamBlockRec *p)
{
    ParamBlockRec *last = sQueue;

    const short *form = (const short *)p->ioParam.ioBuffer;

    CHECK(p->ioParam.ioRefNum == -4 && p->ioParam.qLink == NULL && p != sQueue);
    if (form && form[2] == 0)                   /* music: at the hardware's speed */
        CHECK(form[0] == 0 && form[1] == 1 && p->ioParam.ioReqCount == 6 + 4 * 370);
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
    CHECK(!GkTune_Playing() && !GkTune_Figure(0) && sWrites == 0);
}

static void Plays(void)
{
    int i;

    CHECK(GkTune_Open() == GK_TUNE_DEAR);
    CHECK(sLoaded == 3 && sRoom == 2 && sTrap != &sExit && sWrites == 0);
    GkTune_Volume(50);                          /* the user's own is not ours */
    GkTune_Play(0, 0);
    CHECK(GkTune_Playing() && sWrites == 1);
    CHECK(Tick() == 0);                         /* made in one tick, heard in the next */
    CHECK(Tick() == FIRST && sLast == 128 + FIRST - 0);
    CHECK(Tick() == FIRST);
    for (i = 2; i < 24; i++) (void)Tick();
    CHECK(Tick() == SECOND && sFills == 0 && sWrites == 1);
}

/* An effect has the speaker, the tune's time goes on, and it comes back. */
static void Effects_First(void)
{
    static unsigned char data[6 + 400];
    GkSnd s;

    memset(data, 128 + 90, sizeof(data));
    s.at = data + 6;
    s.length = 400;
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
    CHECK(Tick() == 90 && Tick() == SECOND && sKills == 0);
}

/* It ends: the driver has its task back and the request is done. */
static void Over(void)
{
    int i;

    GkTune_Play(GK_SILENCE, 3);
    CHECK(!GkTune_Playing());
    for (i = 0; i < 8; i++) (void)Tick();
    CHECK(sQueue == NULL && sTask == sRom.b + 0x1000 + 0x02D0 && sFills == 1);
    CHECK(Tick() == 0);
    GkTune_Play(GK_SILENCE, 3);
    CHECK(sWrites == 1);
    GkTune_Play(2, 0);                          /* once, 36 ticks */
    for (i = 0; i < 37; i++) CHECK(Tick() == 0 || i > 0);
    CHECK(!GkTune_Playing());
    (void)Tick();
    CHECK(sQueue == NULL && sWrites == 2);
}

/* The driver still has our last silence when the next tune comes, and then an
 * effect, for which the driver is free again. */
static void At_Once(void)
{
    static unsigned char data[6 + 100];
    const int writes = sWrites;
    GkSnd s;
    int i;

    GkTune_Play(2, 0);
    for (i = 0; i < 37; i++) (void)Tick();
    CHECK(!GkTune_Playing() && sQueue != NULL);
    GkTune_Play(2, 0);
    CHECK(sWrites == writes + 2 && sQueue && Tick() == 0 && Tick() == FIRST);
    for (i = 0; i < 40; i++) (void)Tick();
    CHECK(sQueue == NULL);
    s.at = data + 6;
    s.length = 100;
    GkSpeaker_Start(0, &s);
    CHECK(sWrites == writes + 3 && sQueue);
    (void)Tick();
    sWrites = writes;                           /* for those that follow */
    sKills = 0;
}

/* An effect that plays goes on in the tune's hands from where it is. */
static void Takes_Over(void)
{
    static unsigned char data[6 + 1000];
    GkSnd s;
    int i;

    for (i = 0; i < 1000; i++) data[6 + i] = (unsigned char)(i < 370 ? 140 : 150);
    s.at = data + 6;
    s.length = 1000;
    GkSpeaker_Start(0, &s);
    CHECK(sWrites == 3);
    sNow += 2;
    GkTune_Play(0, 0);
    CHECK(sWrites == 4 && sKills == 1);
    (void)Tick();
    CHECK(Tick() == 22 && Tick() == 22 && Tick() == 22);
    (void)Tick();
    CHECK(Tick() == 105);
    GkTune_On(0);
    CHECK(sKills == 2 && sQueue == NULL && sTask == sRom.b + 0x1000 + 0x02D0);
    GkSpeaker_Start(0, &s);
    CHECK(sWrites == 5 && sQueue);              /* without the tune, to the driver */
    sNow += 6;                                  /* over, the driver has not said so */
    GkTune_On(1);
    (void)Tick();
    CHECK(GkTune_Playing() && Tick() == 105);
}

/* SysBeep, say: it waits behind us, and gets the driver. */
static void Somebody_Else(void)
{
    static ParamBlockRec beep;

    beep.ioParam.ioRefNum = -4;
    (void)PBWriteAsync(&beep);
    (void)Tick();
    CHECK(sQueue == &beep && sTask == sRom.b + 0x1000 + 0x02D0);
    (void)Tick();
    CHECK(sQueue == NULL && beep.ioParam.ioResult == 0);
    GkTune_On(1);                               /* and the tune comes back */
    (void)Tick();
    CHECK(sTask != sRom.b + 0x1000 + 0x02D0 && GkTune_Playing());
}

static void Will_Not(void)
{
    GkTune_On(0);
    sRefuses = 1;
    GkTune_On(1);
    CHECK(sQueue == NULL);
    sRefuses = 0;
    sOtherDriver = 1;                           /* it set a task we do not know */
    GkTune_Play(0, 0);
    CHECK(sQueue == NULL && sTask == NULL);
    sOtherDriver = 0;
    GkTune_Play(0, 0);
    (void)Tick();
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
    CHECK(sTask == sRom.b + 0x1000 + 0x02D0 && !GkTune_Playing());
}

TESTS(Mac_Tune)
{
    Make_Bank();
    Make_Rom();
    CHECK(GkSpeaker_Open() == 1);
    Known_Driver_Only();
    Plays();
    Effects_First();
    Over();
    At_Once();
    Takes_Over();
    Somebody_Else();
    Will_Not();
    Ways_Out();
}
#else
/* ---- Sound Manager 3 ---- */

const GkMusicOut kGkSe = { Not_Here, NULL, NULL, NULL, NULL, NULL };

static struct SndChannel { SndCallBackUPP back; int open; } sChannel;
static SndCommand sIn[8];       /* the queue */
static int sNoManager, sWaiting, sQuiet, sNoChannel, sUpps, sCommands;
static long sVolume;

int GkMac_Manager(void) { return !sNoManager; }

SndCallBackUPP NewSndCallBackUPP(SndCallBackProcPtr p) { sUpps++; return p; }
void DisposeSndCallBackUPP(SndCallBackUPP p) { CHECK(p != NULL); sUpps--; }

OSErr SndNewChannel(SndChannelPtr *c, short synth, long init, SndCallBackUPP back)
{
    CHECK(*c == NULL && synth == sampledSynth && init == initMono && back);
    if (sNoChannel) return -1;
    *c = &sChannel;
    sChannel.back = back;
    sChannel.open++;
    return noErr;
}

OSErr SndDisposeChannel(SndChannelPtr c, Boolean now)
{
    CHECK(c->open == 1 && now && sWaiting == 0);
    c->open--;
    return noErr;
}

OSErr SndDoCommand(SndChannelPtr c, const SndCommand *what, Boolean now)
{
    CHECK(c->open && now && sWaiting < 4);
    sIn[sWaiting++] = *what;
    sCommands++;
    return noErr;
}

OSErr SndDoImmediate(SndChannelPtr c, const SndCommand *what)
{
    CHECK(c->open && what->param1 == 0);
    if (what->cmd == flushCmd) sWaiting = 0;
    if (what->cmd == quietCmd) sQuiet++;
    if (what->cmd == volumeCmd) sVolume = what->param2;
    return noErr;
}

static short sSamples;          /* expected: a tick */
static unsigned char sHeard[4 * 370];

/* The Sound Manager plays a buffer and comes to the callback behind it; what
 * the buffer began with, or 999 if there was none. */
static int Buffer(void)
{
    SndCommand buffer = sIn[0], back = sIn[1];
    const SoundHeader *h = (const SoundHeader *)buffer.param2;
    int i;

    if (!sWaiting) return 999;
    CHECK(sWaiting >= 2 && buffer.cmd == bufferCmd && !buffer.param1 && back.cmd == callBackCmd);
    CHECK(h->length == 4UL * (unsigned long)sSamples && h->encode == 0);
    CHECK(h->sampleRate == (sSamples == 370 ? rate22khz : rate11khz));
    CHECK(h->baseFrequency == kMiddleC && h->loopStart == 0 && h->loopEnd == 0);
    memcpy(sHeard, h->samplePtr, h->length);
    sWaiting -= 2;
    for (i = 0; i < sWaiting; i++) sIn[i] = sIn[i + 2];
    (*sChannel.back)(&sChannel, &back);
    return sHeard[0] - 128;
}

static int Heard(int tick) { return sHeard[tick * sSamples] - 128; }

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
    sNoManager = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoManager = 0;
    sNoChannel = 1;
    CHECK(GkTune_Open() == GK_TUNE_NONE);
    sNoChannel = 0;
    CHECK(sLoaded == 0 && sRoom == 0 && sUpps == 0 && sTrap == &sExit);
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
    CHECK(sLoaded == 3 && sTrap != &sExit && !GkTune_Playing());
    GkTune_Play(1, 0);                          /* it is not there */
    GkTune_Play(32, 0);
    CHECK(!GkTune_Playing() && sWaiting == 0);
    GkTune_Play(0, 0);
    CHECK(GkTune_Playing() && sWaiting == 4);
    CHECK(Buffer() == FIRST && Heard(1) == 105 && sWaiting == 4);
    CHECK(Buffer() == 105);
    CHECK(Buffer() == 105 && Buffer() == 41 && Heard(3) == 41);
    CHECK(Buffer() == 41 && Heard(2) == 51 + 41);
    CHECK(Buffer() == 51 + 41);
    CHECK(Buffer() == SECOND);
    GkTune_Volume(50);
    CHECK(sVolume == (128L << 16 | 128));
}

/* Two buffers of what was made before come first. */
static void Orders(void)
{
    GkTune_Play(GK_SILENCE, 100);
    (void)Buffer();                             /* it fades now */
    CHECK(!GkTune_Playing());
    GkTune_Play(0, 100);
    CHECK(GkTune_Playing());
    (void)Buffer();
    CHECK(GkTune_Playing());
    GkTune_Take(1);
    GkTune_Play(0, 4);
    CHECK(GkTune_Playing());
    (void)Buffer();
    (void)Buffer();
    CHECK(Buffer() == 0 || Heard(0) != SECOND);
    CHECK(GkTune_Playing() && Heard(3) == SECOND);      /* the take after the fade */
    GkTune_Take(0);
    GkTune_Layers(1);
    GkTune_Play(0, 0);
    (void)Buffer();
    (void)Buffer();
    CHECK(Buffer() == 64);                      /* the first layer alone */
    GkTune_Layers(255);                         /* from tick 12 on, a bar */
    (void)Buffer();
    (void)Buffer();
    CHECK(Buffer() == 0 && Heard(3) == 0);
    CHECK(Buffer() == 0 && Heard(2) == 51);
    CHECK(Buffer() == 51 && Buffer() == 51);    /* the second comes in */
    GkTune_Break(12);
    (void)Buffer();
    (void)Buffer();
    CHECK(Buffer() == 0);
}

static void Figure_In_Time(void)
{
    GkTune_Play(0, 0);
    (void)Buffer();
    (void)Buffer();
    CHECK(Buffer() == 115 && Heard(1) == 105);
    CHECK(!GkTune_Figure(1) && !GkTune_Figure(-1) && GkTune_Figure(0));
    (void)Buffer();
    (void)Buffer();
    (void)Buffer();
    CHECK(Heard(0) == -2 && Heard(1) == -6);
}

/* So many ticks and no more: the first voice's next note is at tick 18. */
static void Break_In_Time(void)
{
    GkTune_Play(0, 0);
    (void)Buffer();
    (void)Buffer();
    (void)Buffer();
    GkTune_Break(5);                            /* from tick 12 on */
    (void)Buffer();
    (void)Buffer();
    CHECK(Buffer() == 0);
    CHECK(Buffer() == 0 && Heard(1) == 0 && Heard(2) == 51);
}

static void Ends(void)
{
    int i;

    GkTune_Play(2, 0);
    for (i = 0; i < 11; i++) CHECK(Buffer() != 999);
    CHECK(Heard(3) == SECOND && !GkTune_Playing());
    CHECK(Buffer() == 999 || Buffer() == 999);
    CHECK(!GkTune_Figure(0));
    GkTune_Play(2, 0);
    while (sWaiting == 4) (void)Buffer();
    CHECK(sWaiting == 2 && !GkTune_Playing());  /* the last buffer, silent */
    GkTune_Play(0, 100);                        /* nothing to fade: at once */
    CHECK(Buffer() == FIRST);
    GkTune_Play(GK_SILENCE, 0);
    CHECK(!GkTune_Playing());
    for (i = 0; i < 3; i++) (void)Buffer();
    CHECK(Buffer() == 999);
}

static void Off(void)
{
    int quiet;

    GkTune_On(0);
    GkTune_Play(0, 0);                          /* kept for later */
    CHECK(GkTune_Playing() && sWaiting == 0);
    GkTune_On(1);
    CHECK(sWaiting == 4 && Buffer() == FIRST);
    quiet = sQuiet;
    GkTune_On(1);                               /* it plays already */
    CHECK(sQuiet == quiet);
    GkTune_On(0);
    CHECK(sWaiting == 0 && sQuiet == quiet + 1 && GkTune_Playing());
    GkTune_On(1);
    CHECK(Buffer() == 41);                      /* where it was, 12 ticks on */
    GkTune_On(0);
    GkTune_Play(GK_SILENCE, 0);
    quiet = sQuiet;
    GkTune_On(1);
    CHECK(sWaiting == 0 && sQuiet == quiet);
}

static void Ways_Out(void)
{
    SndCommand late;

    GkTune_Play(0, 0);
    late = sIn[1];
    GkTune_On(0);
    (*sChannel.back)(&sChannel, &late);         /* one that was under way */
    CHECK(sWaiting == 0);
    GkTune_On(1);
    ExitToShell();
    CHECK(sExits == 1 && sTrap == &sExit && sChannel.open == 0 && sUpps == 0);
    CHECK(sLoaded == 0 && sRoom == 0);
    GkTune_Close();
    GkTune_Play(0, 0);
    CHECK(!GkTune_Playing() && sWaiting == 0);
    CHECK(GkTune_Open() == GK_TUNE_FREE);
    GkTune_Close();
    CHECK(sTrap == &sExit && sChannel.open == 0 && sLoaded == 0);
}

TESTS(Mac_Tune)
{
    Make_Bank();
    None();
#ifdef MAC_68K
    Kinds();
#endif
    Plays();
    Orders();
    Figure_In_Time();
    Break_In_Time();
    Ends();
    Off();
    Ways_Out();
}
#endif
