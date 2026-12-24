/*
 * gk_se_music.c -- see gk_music.h. Music from the sound driver in a Mac SE's
 * ROM. Tried on an emulated Mac SE that writes down every word its hardware
 * plays: 37,818 of 37,852 ticks came as made, two began a few words late,
 * while the disk was busy too.
 *
 * A Write of a free-form record starts the driver. While it plays, a task of the
 * driver's fills the hardware's 370 words in every vertical blank. We put our
 * own in its place, as FuseBots does for its effects (src/sound_mac.c 1f7223f),
 * and never say that any of the record has been played: so the request has no
 * end, and the driver starts, stops and is killed as ever. An effect meanwhile
 * comes from gk_speaker.c, and our task plays it in the place of the tune.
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
#include "gk_music.h"
#include "tune.h"

#define DRIVER   (-4)           /* .Sound */
#define SILENT   (4 * 370)      /* bytes in the record: a few ticks, in case the
                                   driver's own task has its turn */
#define FIRST    176            /* samples that go to the words from LEAD on */
#define LEAD     18             /* words: see Copy */
#define FILL_AT  0x02D0         /* from the driver's header to its task */
#define ROM_SIZE 0x40000L

#ifdef __mc68000__
/* A fixed address, which the compiler would take for a mistake */
static Ptr LowMem(long address)
{
    __asm__ ("" : "+a" (address));
    return (Ptr)address;
}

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
static Ptr sJump;               /* to ours: see Open */
static ParamBlockRec sWrite;    /* the request without an end */
static struct { short mode, step[2]; unsigned char at[SILENT]; } sRecord;
static unsigned char sTick[TUNE_SLOW];  /* the next one, made in the last */
static GkNextTick sNext;
static volatile short sRunning;

/* ---- At interrupt level ---- */

/* The hardware plays a word a screen line and is at word 0 when a task runs.
 * So the first words belong to the next tick, and may only be written once it
 * has passed them: after the copy of all others it has, by some 600 cycles, and
 * a real SE's memory is slower, which makes that more. */
static void Copy(void)
{
    unsigned char *words = SOUND_WORDS;

    Tune_Words(words + 2 * LEAD, sTick, FIRST);
    Tune_Words(words, sTick + FIRST, TUNE_SLOW - FIRST);
    LAST_BYTE = sTick[TUNE_SLOW - 1];
}

/* The next tick, an effect's if there is one. 0: there is nothing more. */
static int Make(void)
{
    volatile GkSnd *effect = GkMac_Lent();
    long n = effect->length;

    if (n <= 0) return (*sNext)(sTick);
    if (n > TUNE_SLOW) n = TUNE_SLOW;           /* mull-ignore: cxx_gt_to_ge, equal is equal */
    memcpy(sTick, effect->at, (size_t)n);
    memset(sTick + n, 128, (size_t)(TUNE_SLOW - n));
    effect->at += n;
    effect->length -= n;
    (void)(*sNext)(NULL);
    return 1;
}

/* In the place of the driver's task, once a tick */
static void Task(void)
{
    const QElemPtr head = SOUND_DCE->dCtlQHdr.qHead;
    const int ours = head == (QElemPtr)&sWrite;

    if (ours && sRunning && head->qLink == NULL) {
        TASK_COUNT = 1;                         /* again in the next one */
        Copy();
        sRunning = (short)Make();
        return;
    }
    /* It is over, or somebody else waits, SysBeep perhaps. The driver plays our
     * record to its end, silence, and goes on. */
    if (ours) {
        TASK = sFill;
        sRunning = 0;
        GkMac_Lend(0);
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

/* The task's address must lie in the system's heap: MultiFinder holds back one
 * in a program's own memory while another program has its turn, and the sound
 * would stop each time. So a jump lies there, six bytes, until Close. */
static int Open(short samples)
{
    const unsigned short jump = 0x4EF9;
    const ProcPtr task = (ProcPtr)Task;

    sFill = Find();
    if (sFill == NULL || samples != TUNE_SLOW) return 0;
    sJump = NewPtrSys((long)(sizeof(jump) + sizeof(task)));
    if (sJump == NULL) return 0;
    memcpy(sJump, &jump, sizeof(jump));
    memcpy(sJump + sizeof(jump), &task, sizeof(task));
    return 1;
}

static void Halt(void)
{
    sRunning = 0;
    while (Writing()) (void)KillIO(DRIVER);
    if (TASK == sJump) TASK = sFill;            /* it may outlive the request by a tick */
    GkMac_Lend(0);
}

static void Close(void)
{
    Halt();
    DisposePtr(sJump);
    sJump = NULL;
}

static int Go(GkNextTick next)
{
    Halt();                                     /* the last ticks of silence */
    GkMac_Lend(1);
    sNext = next;
    memset(sTick, 128, sizeof(sTick));
    memset(&sRecord, 0, sizeof(sRecord));       /* mode 0: free form */
    sRecord.step[0] = 1;                        /* the hardware's own speed */
    memset(sRecord.at, 128, sizeof(sRecord.at));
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
    return sRunning;
}

static int Running(void) { return sRunning; }

/* The hardware's own is for all sounds, and it is the user's. */
static void Volume(short percent) { (void)percent; }

const GkMusicOut kGkSe = { Open, Close, Go, Halt, Running, Volume };
#endif
