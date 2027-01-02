/*
 * gk_tune.c -- see gk_tune.h. What the game says is an order. The interrupt that
 * makes the next tick takes it: from then on the tune is its alone, so neither
 * ever waits for the other. While nothing runs, the tune is the game's.
 */
#include <Gestalt.h>
#include <Memory.h>
#include "gk_data.h"
#include "gk_given.h"
#include "gk_leave.h"
#include "gk_mac.h"
#include "gk_music.h"
#include "gk_time.h"
#include "gk_tune.h"
#include "tune.h"

#define BANK  128               /* 'TBNK': + 0 a 68000, + 1 a 68020, + 2 better */
#define TUNE  1000              /* 'TUNE': + 100 for each step */
#define A_VOICE 1350            /* microseconds a tick, on a Mac SE */

/* Whether music is measured, and loses voices where there is no time for them. Not on a
 * PowerPC: on one of the slowest, a 603 of 75 MHz, a tick of all voices takes 200 microseconds,
 * 1.2 %, and to ask the clock twice took 110 more. No 68040 was measured: it stays there. */
#if defined(__powerpc__) || defined(__ppc__)
#define WEIGHED 0
#else
#define WEIGHED 1
#endif

typedef struct { short piece, fade, take; } Order;

static const GkMusicOut *sOut;  /* NULL: no music, and why */
static unsigned char *sPiece[GK_TUNE_MOST];
static unsigned char *sBankData;
static Ptr sWaves;
static TuneBank sBank;
static Tune sTune;
static short sTake, sPercent = 100;
static short sOff;              /* 1: switched off, 2: another program is in front; or both */

/* From the game to the interrupt; `given` is set last. */
static Order sOrder;
static volatile short sGiven, sBreak = -1, sLayers = 255, sSpare = 125;
/* The interrupt's */
static Order sNext;
static short *sHas;             /* of the piece that sounds: see sVoices */
static short sVoices[GK_TUNE_MOST];    /* so many this Mac has the time for */
static unsigned long sSpent;    /* microseconds in this bar */
static short sTicks;
static volatile short sWaits;   /* sNext comes after the fade */

/* ---- At interrupt level ---- */

/* A break that was said after an order waits for its piece, as Tune_Start ends all others. */
static void Rest(void)
{
    if (sBreak >= 0) Tune_Break(&sTune, sBreak);
    sBreak = -1;                        /* nothing said; mull-ignore: cxx_assign_const, as all below 0 */
}

static void Begin(void)
{
    sWaits = 0;
    if (sNext.piece < 0) return;
    Tune_Start(&sTune, &sBank, sPiece[sNext.piece]);
    Tune_Take(&sTune, sNext.take);
    Tune_Layers(&sTune, (unsigned char)sLayers);
    Rest();
    sHas = sVoices + sNext.piece;
    /* mull-ignore-next: cxx_gt_to_ge, equal is equal */
    if (*sHas > sTune.voices) *sHas = sTune.voices;
    Tune_Voices(&sTune, *sHas);
    sSpent = 0;                         /* mull-ignore: cxx_assign_const, a microsecond */
    sTicks = 0;
}

/* A tick is made. Where a bar ends: did it take more than it may? */
static void Weigh(unsigned long spent)
{
    unsigned long may;

    /* no time went by: the clock of System 6 stands still in an interrupt */
    sSpent += spent ? spent : (unsigned long)*sHas * A_VOICE;
    sTicks++;
    if (sTune.bar) return;
    may = (unsigned long)sTicks * (unsigned short)sSpare * 133 / 8;    /* a tick has 16,626 */
    if (sSpent > may) {                 /* mull-ignore: cxx_gt_to_ge, equal is as many as before */
        *sHas = (short)((unsigned short)*sHas * may / sSpent);
        if (*sHas < 1) *sHas = 1;       /* mull-ignore: cxx_lt_to_le, 1 is 1 */
        Tune_Voices(&sTune, *sHas);
    }
    sSpent = 0;                         /* mull-ignore: cxx_assign_const, a microsecond */
    sTicks = 0;
}

static void Obey(void)
{
    if (sGiven) {
        sNext = sOrder;
        sGiven = 0;
        sWaits = 1;
        Tune_Fade(&sTune, sNext.fade);
    }
    Tune_Layers(&sTune, (unsigned char)sLayers);
    if (!sWaits) Rest();
}

static int Next(unsigned char *out, short last)
{
    unsigned long was;
    int made;

    if (last) {
        Tune_Words(&sTune, out, last);
        return 1;
    }
    if (sOff) return 0;                 /* only effects are wanted */
    was = WEIGHED ? GkTime_Micros() : 0;
    Obey();
    made = Tune_Tick(&sTune, out);
    if (made && WEIGHED) {
        was = GkTime_Micros() - was;
        Weigh(was && made == GK_WORDS ? was + A_VOICE : was);   /* what it has yet to do */
    }
    if (made) return made;
    if (!sWaits) return 0;
    Begin();
    return Tune_Tick(&sTune, out);
}

/* ---- */

/* Which of the three banks */
static short Kind(void)
{
#if defined(__powerpc__) || defined(__ppc__)
    return 2;
#else
    const long cpu = GkMac_Gestalt(gestaltProcessorType);

    if (cpu < gestalt68020) return 0;
    return (short)(cpu < gestalt68040 ? 1 : 2);
#endif
}

static int Load(short kind)
{
    long size;
    short i;

    sBankData = GkData_Load(GK_TYPE('T', 'B', 'N', 'K'), (short)(BANK + kind), &size);
    if (sBankData == NULL) return 0;
    size = Tune_BankSize(sBankData, size);
    sWaves = size ? NewPtr(size) : NULL;
    if (sWaves == NULL) return 0;
    Tune_Bank(&sBank, sBankData, sWaves);
    sTune.bank = &sBank;
    for (i = 0; i < GK_TUNE_MOST; i++) {
        sPiece[i] = GkData_Load(GK_TYPE('T', 'U', 'N', 'E'), (short)(TUNE + 100 * kind + i), &size);
        if (sPiece[i] && !Tune_Fits(&sBank, sPiece[i], size)) {
            GkData_Free(sPiece[i]);
            sPiece[i] = NULL;
        }
        sVoices[i] = TUNE_VOICES;       /* mull-ignore: cxx_assign_const, no piece has more */
    }
    return 1;
}

static void Unload(void)
{
    short i;

    for (i = 0; i < GK_TUNE_MOST; i++) {
        GkData_Free(sPiece[i]);
        sPiece[i] = NULL;
    }
    if (sWaves) DisposePtr(sWaves);
    GkData_Free(sBankData);
    sWaves = NULL;
}

/* cppcheck-suppress-begin knownConditionTrueFalse ; kind, only on a PowerPC */
int GkTune_Open(void)
{
    const short kind = Kind();

    if (Load(kind)) {
        if (kGkChannel.open(sBank.samples)) sOut = &kGkChannel;
#if !defined(__powerpc__) && !defined(__ppc__)
        else if (kGkSe.open(sBank.samples)) {
            sOut = &kGkSe;
            sBank.words = 1;
        }
#endif
    }
    if (sOut == NULL) {
        Unload();
        return GK_TUNE_NONE;
    }
    GkLeave_Do(GkTune_Close);
    sOut->volume(sPercent);
    return kind ? GK_TUNE_FREE : GK_TUNE_DEAR;
}
/* cppcheck-suppress-end knownConditionTrueFalse */

void GkTune_Close(void)
{
    if (sOut == NULL) return;
    GkLeave_Forget(GkTune_Close);
    sOut->close();
    sOut = NULL;
    sTune.data = NULL;
    sGiven = 0;
    Unload();
}

void GkTune_Play(short piece, short fade)
{
    if (sOut == NULL) return;
    /* mull-ignore-next: cxx_assign_const, all below 0 are silence */
    if (piece >= GK_TUNE_MOST || piece < 0 || sPiece[piece] == NULL) piece = GK_SILENCE;
    if (!sOut->running()) sTune.data = NULL;    /* there is nothing to fade */
    sGiven = 0;                         /* mull-ignore: cxx_assign_const, leave-out: only an interrupt here could tell */
    sOrder.piece = piece;
    sOrder.fade = fade;
    sOrder.take = sTake;
    sBreak = -1;                        /* that was the last piece's; mull-ignore: cxx_assign_const, as all below 0 */
    sGiven = 1;
    if (!sOff && piece >= 0 && !sOut->running()) sOut->go(Next);
}

void GkTune_Begin_At(short take)
{
    sTake = take;
}

void GkTune_Layers(short bits)
{
    sLayers = bits;
}

void GkTune_Spare(short thousandths)
{
    sSpare = thousandths;
}

void GkTune_Break(short ticks)
{
    GK_GIVEN(ticks >= 0);
    sBreak = ticks;
}

void GkTune_Volume(short percent)
{
    GK_GIVEN(percent >= 0 && percent <= 100);
    sPercent = percent;
    if (sOut) sOut->volume(percent);
}

static void Hush(short why, int silent)
{
    const int plays = sGiven ? sOrder.piece >= 0 : sTune.data != NULL;      /* or will */

    sOff = (short)(silent ? sOff | why : sOff & ~why);
    if (sOut == NULL) return;
    if (sOff) sOut->halt();
    else if (plays && !sOut->running()) sOut->go(Next);
}

void GkTune_On(int on) { Hush(1, !on); }
void GkTune_Away(int away) { Hush(2, away); }
