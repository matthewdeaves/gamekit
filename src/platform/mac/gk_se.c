/*
 * gk_se.c -- see gk_se.h. Tried on an emulated Mac SE that writes down every
 * word its hardware plays: 37,818 of 37,852 ticks of music came as made, two
 * began a few words late, while the disk was busy too. With MacTCP open it is one
 * tick in nine: some task in the system's heap holds interrupts back for 1.6 ms, and
 * the first 10 samples are then those of the tick before.
 *
 * A Write of a free-form record starts the driver. While it plays, a task of the
 * driver's steps through the record and fills the hardware's 370 words in every
 * vertical blank, for a fifth of an SE's time. We put our own in its place, as
 * FuseBots does (src/sound_mac.c 1f7223f), and never say that any of the record
 * has been played: so the request has no end, and the driver starts, stops and
 * is killed as ever.
 *
 * The hardware plays the same words in each tick until others are written. So
 * silence costs nothing, nor does a hum that goes evenly into a tick (that from
 * the composer's player/engine.c b82ce42). To start the driver takes 2 ms: it is
 * kept for a while after a sound, for the next.
 */
#if defined(__powerpc__) || defined(__ppc__)
typedef int GkNo_Se;            /* C wants something in a file */
#else
#include <Devices.h>
#include <Files.h>
#include <LowMem.h>
#include <Memory.h>
#include <string.h>
#include "gk_mac.h"
#include "gk_se.h"
#include "gk_se_words.h"

#define DRIVER   (-4)           /* .Sound */
#define SILENT   (4 * 370)      /* bytes in the record: a few ticks, in case the
                                   driver's own task has its turn */
#define FIRST    176            /* samples that go to the words from LEAD on */
#define LEAD     18             /* words: see Copy */
#define FILL_AT  0x02D0         /* from the driver's header to its task */
#define ROM_SIZE 0x40000L
#define LINGER   120            /* ticks */

#ifdef __mc68000__
/* The driver's task uses more registers than a C function may. */
static void Call_Fill(Ptr fill)
{
    __asm__ volatile ("jsr (%0)" : : "a" (fill)
                      : "d0", "d1", "d2", "d3", "a1", "a2", "a3", "cc", "memory");
}
#endif

/* The driver's variables */
#define SOUND_WORDS (*(unsigned char **)LowMem(0x0266))
#define TASK        (*(Ptr volatile *)LowMem(0x0270))   /* its VBLTask's */
#define TASK_COUNT  (*(volatile short *)LowMem(0x0274))
#define SOUND_DCE   (*(DCtlPtr *)LowMem(0x027A))
#define LAST_BYTE   (*(unsigned char *)LowMem(0x027F))

/* The driver's free-form task in the Mac SE's ROM; from FuseBots. */
static const unsigned short kFill[] = {
#include "gk_se_fill.h"
};

static Ptr sFill;               /* the driver's own task */
static Ptr sJump;               /* to ours: see GkSe_Open */
static short sOpens;
static ParamBlockRec sWrite;    /* the request without an end */
/* Mode 0, free form, at the hardware's own speed: silence, see GkSe_Open */
static struct { short mode, step[2]; unsigned char at[SILENT]; } sRecord;  /* cppcheck-suppress unusedStructMember ; the driver's */
static volatile short sRunning;

/* What is to be heard. Each is changed so that an interrupt between two steps
 * finds the old or the new. */
static volatile GkSnd sEffect;
static volatile GkNextTick sNext;
static unsigned char sLoop[2][GK_SND_TICK];
static volatile short sHum = -1;        /* which of them; -1: none */
static volatile short sFresh;           /* it is another, though the number be the same */

/* The next tick, made in the last */
static unsigned char sTick[2 * GK_SND_TICK];
static const unsigned char *volatile sFrom;      /* it is there; NULL: as the hardware has it */
static int sDouble;             /* it is one of 370 samples */
static int sLate;               /* not yet: the tune puts it into the words itself */
static short sSame;             /* what it holds: SILENCE, or 0 and 1 a loop */
static volatile short sQuiet;   /* ticks of silence so far; 0 keeps the driver */
enum { OTHER = -2, SILENCE = -1 };

/* ---- At interrupt level ---- */

/* The hardware plays a word a screen line and is at word 0 when a task runs.
 * So the first words belong to the next tick, and may only be written once it
 * has passed them: after the copy of all others it has, by some 600 cycles, and
 * a real SE's memory is slower, which makes that more. */
static void Copy(void)
{
    unsigned char *words = SOUND_WORDS;
    const GkNextTick next = sNext;

    if (sDouble) {              /* quicker, so it begins the next tick with fewer words */
        GkSe_Words(words, sFrom);
        LAST_BYTE = words[2 * GK_SE_LEAD - 2];
        return;
    }
    if (!sLate) {
        GkSnd_Words(words + 2 * LEAD, sFrom, FIRST);
        GkSnd_Words(words, sFrom + FIRST, GK_SND_TICK - FIRST);
    } else if (next) (void)(*next)(words, GK_SND_TICK - FIRST);     /* else it was just ended */
    LAST_BYTE = words[2 * LEAD - 2];
}

static void Make_Effect(long n)
{
    const long tick = sEffect.tick;

    sDouble = tick > GK_SND_TICK;
    if (n >= tick) {            /* mull-ignore: cxx_ge_to_gt, equal is equal */
        n = tick;
        sFrom = sEffect.at;
    } else {
        memcpy(sTick, sEffect.at, (size_t)n);
        memset(sTick + n, 128, (size_t)(tick - n));      /* mull-ignore: cxx_sub_to_add, the sanitizer stops */
    }
    sEffect.at += n;
    sEffect.length -= n;
    if (sNext) (void)(*sNext)(NULL, 0);
}

static void Make(void)
{
    const long n = sEffect.length;
    const short hum = sHum;
    int made = 0;

    sFrom = sTick;
    sDouble = 0;
    if (n <= 0 && sNext) made = (*sNext)(sTick, 0);
    sLate = made == GK_WORDS;
    if (n > 0 || made) {
        if (n > 0) Make_Effect(n);
        sSame = OTHER;
        return;
    }
    sNext = NULL;
    if (hum < 0) sQuiet++;      /* 0 since the last thing asked for */
    if (hum == sSame && !sFresh) {
        sFrom = NULL;
        return;
    }
    sFresh = 0;
    sSame = hum;
    if (hum < 0) memset(sTick, 128, GK_SND_TICK);
    else sFrom = sLoop[hum];
}

/* In the place of the driver's task, once a tick */
static void Task(void)
{
    const QElemPtr head = SOUND_DCE->dCtlQHdr.qHead;
    const int ours = head == (QElemPtr)&sWrite; /* cppcheck-suppress clarifyCondition ; a cast, no bits */

    if (ours && head->qLink == NULL && sQuiet < LINGER) {
        TASK_COUNT = 1;                         /* again in the next one */
        if (sFrom) Copy();
        Make();
        return;
    }
    /* It is over, or somebody else waits, SysBeep perhaps. The driver plays our
     * record to its end, silence, and goes on. */
    if (ours) {
        TASK = sFill;
        sRunning = 0;
        sEffect.length = 0;
        sNext = NULL;
    }
    Call_Fill(sFill);
}

/* ---- */

/* Changed by the driver at interrupt level */
static int Writing(void)
{
    return *(volatile short *)&sWrite.ioParam.ioResult > 0;
}

/* The driver's task, if this Mac's is the one above */
static Ptr Find(void)
{
    const DCtlHandle dce = ((DCtlHandle *)LMGetUTableBase())[-DRIVER - 1];
    const Ptr rom = LMGetROMBase();
    Ptr task;

    if (dce == NULL || *dce == NULL) return NULL;
    task = (Ptr)(*dce)->dCtlDriver + FILL_AT;
    /* mull-ignore-next: cxx_ge_to_gt, nor does a task begin where the ROM ends */
    if ((unsigned long)task - (unsigned long)rom >= ROM_SIZE || ((long)task & 1) != 0
        || memcmp(task, kFill, sizeof(kFill)) != 0) return NULL;
    return task;
}

static void Halt(void)
{
    sRunning = 0;
    while (Writing()) (void)KillIO(DRIVER);
    if (TASK == sJump) TASK = sFill;            /* it may outlive the request by a tick */
}

/* Something is to be heard: the first tick of it is made at once. */
static void Go(void)
{
    if (sRunning) return;
    Halt();                                     /* the last ticks of silence */
    Make();
    memset(&sWrite, 0, sizeof(sWrite));
    sWrite.ioParam.ioRefNum = DRIVER;
    sWrite.ioParam.ioBuffer = (Ptr)&sRecord;
    sWrite.ioParam.ioReqCount = sizeof(sRecord);
    (void)PBWriteAsync(&sWrite);
    if (Writing() && TASK == sFill) {
        sRunning = 1;
        TASK = sJump;
    } else {
        Halt();
    }
}

/* The task's address must lie in the system's heap: MultiFinder holds back one
 * in a program's own memory while another program has its turn, and the sound
 * would stop each time. So a jump lies there, six bytes, until the last Close. */
int GkSe_Open(void)
{
    const unsigned short jump = 0x4EF9;
    const ProcPtr task = (ProcPtr)Task;

    if (sOpens == 0) {
        sFill = Find();
        sJump = sFill ? NewPtrSys((long)(sizeof(jump) + sizeof(task))) : NULL;
        if (sJump == NULL) return 0;
        sRecord.step[0] = 1;
        memset(sRecord.at, 128, sizeof(sRecord.at));
        memcpy(sJump, &jump, sizeof(jump));
        memcpy(sJump + sizeof(jump), &task, sizeof(task));
    }
    return ++sOpens;
}

void GkSe_Close(void)
{
    if (--sOpens > 0) return;
    Halt();
    DisposePtr(sJump);
}

void GkSe_Effect(const GkSnd *s)
{
    sEffect.length = 0;
    if (s == NULL) {
        /* its samples may be given back now: the tick before is heard once more,
         * then what is next */
        if (sSame == OTHER && sFrom != sTick) sFrom = NULL;
        return;
    }
    sQuiet = 0;                 /* mull-ignore: cxx_assign_const, any number below LINGER does */
    sEffect.at = s->at;
    sEffect.tick = s->tick;
    sEffect.length = s->length;
    Go();
}

void GkSe_Hum(const unsigned char *loop)
{
    const short other = (short)(sHum == 0);

    sQuiet = 0;                 /* mull-ignore: cxx_assign_const, any number below LINGER does */
    if (loop) memcpy(sLoop[other], loop, sizeof(sLoop[other]));
    sHum = (short)(loop ? other : SILENCE);
    sFresh = 1;
    if (loop) Go();
}

unsigned char *GkSe_Double(GkSnd *s, unsigned char *data)
{
    const Handle h = RecoverHandle((Ptr)data);
    const long head = (long)(s->at - data);

    HUnlock(h);
    SetHandleSize(h, head + 2 * s->length);     /* too little: it is as it was */
    MoveHHi(h);
    HLock(h);
    s->at = (unsigned char *)*h + head;
    if (GetHandleSize(h) >= head + 2 * s->length) GkSnd_Double(s);
    return (unsigned char *)*h;
}

/* ---- The tune ---- */

static int Open(short samples) { return samples == GK_SND_TICK && GkSe_Open(); }

static int Running(void) { return sRunning && sNext != NULL; }

static void Quiet(void) { sNext = NULL; }

static void Close(void)
{
    Quiet();                    /* mull-ignore: cxx_remove_void_call, leave-out: without its data it ends too */
    GkSe_Close();
}

static void Play(GkNextTick next)
{
    sQuiet = 0;                 /* mull-ignore: cxx_assign_const, any number below LINGER does */
    sNext = next;
    Go();
}

/* The hardware's own is for all sounds, and it is the user's. */
static void Volume(short percent) { (void)percent; }

const GkMusicOut kGkSe = { Open, Close, Play, Quiet, Running, Volume };
#endif
