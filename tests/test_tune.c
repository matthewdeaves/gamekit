/* test_tune.c -- The player, with a tune whose every sample is known. */
#include "check.h"
#include "tune.h"
#include "tune_data.h"
#include "demo_tunes.h"      /* the demo's, as bytes: cmake/demo.cmake */
#include "edge.h"

#define SIX_NOTES 36            /* the figure in the bank */

static unsigned char sRoom[2 * 16 * 256];
static TuneBank sBank;
static unsigned char sOut[TUNE_SLOW + 1];

/* The next tick's first sample over silence. 99: over; 98: not all the same,
 * apart from a drum that ends. */
static int Next(Tune *t)
{
    int i;

    sOut[TUNE_SLOW] = 77;
    if (!Tune_Tick(t, sOut)) return 99;
    CHECK(sOut[TUNE_SLOW] == 77);
    for (i = 1; i < TUNE_SLOW; i++)
        if (sOut[i] != sOut[0] && sOut[i] != sOut[0] - 10) return 98;
    return sOut[0] - 128;
}

static void Skip(Tune *t, int ticks)
{
    while (ticks-- > 0) (void)Tune_Tick(t, 0);
}

/* Nothing may be read that a start has not set. */
static int Start_This(Tune *t, const unsigned char *tune, long size)
{
    memset(t, 77, sizeof(*t));
    if (!Tune_Fits(&sBank, tune, size)) return 0;
    Tune_Start(t, &sBank, tune);
    return 1;
}

static int Start(Tune *t) { return Start_This(t, kTune, sizeof(kTune)); }

static void Banks(void)
{
    CHECK(Tune_BankSize(kTune, sizeof(kTune)) == 0);
    CHECK(Tune_BankSize(sBankBytes, sizeof(sBankBytes)) == (long)sizeof(sRoom));
    Tune_Bank(&sBank, sBankBytes, sRoom);
    CHECK(sBank.samples == TUNE_SLOW && sBank.figures == 1);
    CHECK((signed char)sRoom[0] == 2 && sRoom[15 * 256] == 64 && sRoom[14 * 256 + 255] == 51);
    CHECK((signed char)sRoom[31 * 256] == -32);
}

/* A place and what does not belong there; for the tune in place 3 a 2, as if for a Mac
 * of twice the samples */
typedef struct { unsigned char at, wrong; } Fault;
static const Fault kBankFaults[] = {
    { 0, 'X' }, { 1, 'X' }, { 2, 1 }, { 2, 3 }, { 3, 0 }, { 3, 3 },
    { 4, 0 }, { 5, 1 },         /* no instruments, too few waves */
    { 9, 128 }, { 11, 16 }, { 18, 0 }, { 18, 3 }, { 28, 2 },
    { 33, 1 }, { 34, 128 }, { 35, HITS + 1 },
    { 36, 2 }, { 38, 6 }, { 38, 57 }, { 40, 8 }
};
static const Fault kTuneFaults[] = {
    { 0, 'X' }, { 1, 'X' }, { 2, 1 }, { 2, 4 }, { 3, 2 }, { 4, 9 }, { 6, 0 }, { 9, 3 },
    { 12, 2 }, { 14, 254 }, { 19, 2 }, { 20, 128 }, { 21, 0 },
    { 40, 28 }, { 40, 128 }, { 41, 0 }, { 44, 97 }, { 45, 0 }, { 55, 3 }, { 52, 2 }
};

static void Refused(void)
{
    unsigned char bank[sizeof(sBankBytes)], tune[sizeof(kTune)];
    int i;

    for (i = 0; i < (int)(sizeof(kBankFaults) / sizeof(kBankFaults[0])); i++) {
        memcpy(bank, sBankBytes, sizeof(bank));
        bank[kBankFaults[i].at] = kBankFaults[i].wrong;
        CHECK(!Tune_BankSize(bank, sizeof(bank)));
    }
    for (i = 0; i < (int)(sizeof(kTuneFaults) / sizeof(kTuneFaults[0])); i++) {
        memcpy(tune, kTune, sizeof(tune));
        tune[kTuneFaults[i].at] = kTuneFaults[i].wrong;
        CHECK(!Tune_Fits(&sBank, tune, sizeof(tune)));
    }
    for (i = 2; i < 7; i++) sBankBytes[SIX_NOTES + 2 * i] = 1;
    CHECK(Tune_BankSize(sBankBytes, sizeof(sBankBytes)));       /* six notes, and the end */
    sBankBytes[SIX_NOTES + 2 * 7] = 1;
    CHECK(!Tune_BankSize(sBankBytes, sizeof(sBankBytes)));      /* and none */
    Make_Bank();
}

/* The largest of everything is not refused. */
static void Just_Fits(void)
{
    static const Fault kMost[] = { { 9, 127 }, { 38, 53 } };
    static unsigned char large[sizeof(kBankHead) + 2 * 256 + 32768];
    static unsigned char silent[50] = { 'T', 'U', 2, 1, 8, 1, 1, 4, 2, 0, 12, 255 };
    unsigned char tune[sizeof(kTune)];
    int i;

    for (i = 0; i < 2; i++) {
        memcpy(large, sBankBytes, sizeof(sBankBytes));
        large[kMost[i].at] = kMost[i].wrong;
        CHECK(Tune_BankSize(large, sizeof(sBankBytes)));
    }
    large[34] = 127;                            /* a drum of 32,767 samples, and one more */
    large[35] = 255;
    CHECK(Tune_BankSize(large, sizeof(large)));
    large[34] = 128;
    large[35] = 0;
    CHECK(!Tune_BankSize(large, sizeof(large)));
    large[34] = 0;                              /* and none at all */
    CHECK(Tune_BankSize(large, sizeof(kBankHead) + 2 * 256));
    silent[30] = 127;                           /* eight voices, one section, at the end */
    silent[31] = 255;
    CHECK(Tune_Fits(&sBank, silent, 50) && !Tune_Fits(&sBank, silent, 49));
    silent[30] = 128;
    CHECK(!Tune_Fits(&sBank, silent, 50));
    memcpy(tune, kTune, sizeof(tune));
    tune[31] = 16;                              /* 5 steps of 4 and 2 ticks, at the end */
    tune[55] = 5;
    CHECK(Tune_Fits(&sBank, tune, sizeof(tune)));
    tune[2] = 3;                                /* the length of a triad has 8 bits, of a note 6 */
    tune[41] = 64;
    tune[45] = SOFT | 4;
    CHECK(Tune_Fits(&sBank, tune, sizeof(tune)));
    tune[45] = SOFT | SHORT;
    CHECK(!Tune_Fits(&sBank, tune, sizeof(tune)));
}

/* The last of five drums and the second figure are looked at as the first */
static void Last_Of_Each(void)
{
    enum { DRUM = 32, FIGURES = DRUM + 5 * 4, WAVES = FIGURES + 32 };
    static unsigned char bank[WAVES + 2 * 256 + HITS];
    int i;

    memcpy(bank, sBankBytes, DRUM);
    for (i = DRUM; i < FIGURES; i += 4) memcpy(bank + i, sBankBytes + DRUM, 4);
    memcpy(bank + FIGURES, sBankBytes + SIX_NOTES, 16);
    memcpy(bank + FIGURES + 16, sBankBytes + SIX_NOTES, 16);
    bank[6] = 5;
    bank[7] = 2;
    CHECK(Tune_BankSize(bank, sizeof(bank)));
    bank[FIGURES - 1]++;                 /* one sample more than there are */
    CHECK(!Tune_BankSize(bank, sizeof(bank)));
    bank[FIGURES - 1]--;
    bank[FIGURES + 16] = 2;             /* no such instrument */
    CHECK(!Tune_BankSize(bank, sizeof(bank)));
}

/* Up to two voices go to the hardware, not three. */
static void Two_To_The_Hardware(void)
{
    Tune t;

    sBank.words = 1;
    (void)Start(&t);
    Tune_Layers(&t, 3);
    CHECK(Tune_Tick(&t, sOut) == TUNE_WORDS && t.many == 2);
    sBank.words = 0;
}

/* Cut short anywhere, and nothing is read behind the cut */
static void Every_Length(unsigned char *edge)
{
    int n;

    for (n = 0; n <= (int)sizeof(sBankBytes); n++) {
        memcpy(edge - n, sBankBytes, (size_t)n);
        CHECK(!Tune_BankSize(edge - n, n) == (n < (int)sizeof(sBankBytes)));
    }
    for (n = 0; n <= (int)sizeof(kTune); n++) {
        memcpy(edge - n, kTune, (size_t)n);
        CHECK(!Tune_Fits(&sBank, edge - n, n) == (n < (int)sizeof(kTune)));
    }
}

#ifdef __SANITIZE_ADDRESS__
#define STEP 1                  /* there it says something: every byte in every way */
#else
#define STEP (FEWER > 1 ? 211 : 13)
#endif
/* Any byte wrong in any way: refused, or it plays and reads nothing that is not its. */
static void Every_Byte(unsigned char *edge)
{
    static unsigned char room[256 * 16 * 256], out[TUNE_FAST];
    unsigned char *const tune = edge - sizeof(kTune);
    unsigned char *const bank = (unsigned char *)(((unsigned long)tune - sizeof(sBankBytes)) & ~1UL);
    TuneBank b;
    Tune t;
    long n, all = 0, played = 0;

    for (n = 0; n < 256L * (long)(sizeof(kBankHead) + sizeof(kTune)); n += STEP) {
        const int at = (int)(n >> 8), head = (int)sizeof(kBankHead);
        int i;

        memcpy(bank, sBankBytes, sizeof(sBankBytes));
        memcpy(tune, kTune, sizeof(kTune));
        *(at < head ? bank + at : tune + at - head) = (unsigned char)n;
        all++;
        if (!Tune_BankSize(bank, sizeof(sBankBytes))) continue;
        Tune_Bank(&b, bank, room);
        if (!Tune_Fits(&b, tune, sizeof(kTune))) continue;
        played++;
        Tune_Start(&t, &b, tune);
        for (i = 0; i < 80; i++) {
            if (i % 9 == 0) (void)Tune_Figure(&t, 0);
            (void)Tune_Tick(&t, i & 1 ? out : 0);
        }
    }
    CHECK(played > all / 8 && played < all);
}

/* A player that nothing was given yet, and one whose tune is over */
static void Without_A_Tune(void)
{
    Tune t;

    t.data = 0;
    t.bank = &sBank;
    CHECK(Next(&t) == 99 && sOut[0] == 128 && sOut[TUNE_SLOW - 1] == 128);
    CHECK(!Tune_Tick(&t, 0) && !Tune_Figure(&t, 0));
    Tune_Break(&t, 5);                  /* it has nothing to do */
}

/* What sounds in each tick: 64 + 41 (two levels less) + the drum's 10 */
static void Heard(void)
{
    Tune t;
    int i, round;

    CHECK(Start(&t));
    for (round = 0; round < 2; round++) {
        CHECK(Next(&t) == 64 + 41 + 10);
        CHECK(sOut[TUNE_SLOW - 1] == 128 + 115);
        CHECK(Next(&t) == 115 && sOut[HITS - TUNE_SLOW] == 128 + 105);  /* its end */
        for (i = 2; i < 12; i++) CHECK(Next(&t) == 105);
        for (i = 12; i < 18; i++) CHECK(Next(&t) == 41);                /* a rest */
        for (i = 18; i < 24; i++) CHECK(Next(&t) == 51 + 41);           /* no accent */
        for (i = 0; i < 12; i++) CHECK(Next(&t) == 51);                 /* the next section */
    }
}

static void Ends(void)
{
    unsigned char once[sizeof(kTune)];
    Tune t;

    memcpy(once, kTune, sizeof(once));
    once[5] = 0;
    Tune_Start(&t, &sBank, once);
    Skip(&t, 35);
    CHECK(Next(&t) == 51 && Next(&t) == 99 && Next(&t) == 99);
}

/* With nobody to hear it, it still comes to the same place. */
static void Unheard(void)
{
    Tune t;

    (void)Start(&t);
    Skip(&t, 1);
    CHECK(Next(&t) == 105);             /* the drum was not kept for later */
    Skip(&t, 17);
    CHECK(Next(&t) == 51 + 41);
}

static void Layers(void)
{
    Tune t;
    int i;

    (void)Start(&t);
    Tune_Layers(&t, 0);                 /* 0 is always there */
    CHECK(Next(&t) == 64);
    Tune_Layers(&t, 2);
    for (i = 1; i < 12; i++) CHECK(Next(&t) == 64);
    CHECK(Next(&t) == 0);               /* a bar, but its note began before */
    Skip(&t, 11);
    CHECK(Next(&t) == 51);
    Tune_Layers(&t, 1);
    Skip(&t, 10);
    CHECK(Next(&t) == 51);
    CHECK(Next(&t) == 64);              /* and gone where the bar ends */
}

static void Silences(void)
{
    Tune t;
    int i;

    (void)Start(&t);
    (void)Next(&t);
    Tune_Break(&t, 20);
    CHECK(Next(&t) == 10);              /* the drum's rest */
    for (i = 2; i < 24; i++) CHECK(Next(&t) == 0);      /* no note within begins */
    CHECK(Next(&t) == 51);
}

static void Fades(void)
{
    Tune t;
    int i;

    (void)Start(&t);
    Tune_Fade(&t, 16);                  /* a level a tick */
    CHECK(Next(&t) == 51 + 32 + 10);
    CHECK(Next(&t) == 41 + 26 + 10);
    for (i = 2; i < 12; i++) (void)Next(&t);
    CHECK(Next(&t) == 2 && Next(&t) == 0 && Next(&t) == 0);
    CHECK(Next(&t) == 99);
    (void)Start(&t);
    Tune_Fade(&t, 0);
    CHECK(Next(&t) == 99);
    (void)Start(&t);
    Tune_Fade(&t, 32767);               /* slower than it can count: still ends */
    Skip(&t, 4095);
    CHECK(Tune_Tick(&t, 0) == 0);
}

static void Drums_Do_Not_Fade(void)
{
    Tune t;

    (void)Start(&t);
    Tune_Fade(&t, 100);
    Skip(&t, 36);                       /* six levels less */
    (void)Next(&t);
    CHECK(t.voice[2].hits == 0);
    (void)Start(&t);
    Tune_Fade(&t, 1000);
    Skip(&t, 36);
    (void)Next(&t);
    CHECK(t.voice[2].hits == HITS - TUNE_SLOW);
}

/* In the place of the second voice: 4 levels a tick up to 15, one down */
static void Figures(void)
{
    Tune t;

    (void)Start(&t);
    Skip(&t, 2);
    CHECK(Tune_Has(&t, 0) && !Tune_Has(&t, 1) && !Tune_Has(&t, -1));
    CHECK(!Tune_Figure(&t, 1) && Tune_Figure(&t, 0));
    CHECK(Next(&t) == 64 - 2);          /* level 4 */
    CHECK(t.figure.wave == sBank.scaled + 16 * 256);
    CHECK(Next(&t) == 64 - 6 && Next(&t) == 64 - 16 && Next(&t) == 64 - 32);
    CHECK(Next(&t) == 64 - 5);          /* let go two ticks before its end */
    CHECK(Next(&t) == 64);
    CHECK(Next(&t) == 64 - 2);          /* the fifth */
    Skip(&t, 5);
    CHECK(Next(&t) == 41);              /* the voice is back */
    CHECK(Tune_Figure(&t, 0));          /* now it is A minor */
    Skip(&t, 1);
    CHECK(t.figure.step > 0 && t.figure.at);
    Skip(&t, 8);
    CHECK(Tune_Has(&t, 0));             /* the last tick with it */
    Skip(&t, 1);
    CHECK(!Tune_Figure(&t, 0));         /* no harmony is said for this section */
    (void)Start(&t);
    Skip(&t, 23);                       /* the last two ticks with it */
    CHECK(Tune_Figure(&t, 0));
    Skip(&t, 2);
    CHECK(t.figure.at && !t.chord);     /* its second note has nothing to go by */
    Skip(&t, 12);
    CHECK(!t.figure.at && !t.figure.on);
}

static void Pitches(void)
{
    Tune t;
    unsigned long c, a;

    (void)Start(&t);
    Skip(&t, 2);
    c = t.voice[0].step;
    CHECK(c == 6311482UL >> 4);         /* C4: four octaves under C8 */
    (void)Tune_Figure(&t, 0);
    Skip(&t, 1);
    CHECK(t.figure.step == c >> 1);
    Skip(&t, 9);
    (void)Tune_Figure(&t, 0);
    Skip(&t, 1);
    a = t.figure.step;
    CHECK(a == 10614605UL >> 5);
    Skip(&t, 6);
    CHECK(t.figure.step == 7951969UL >> 4);     /* and E above, a fifth */
}

/* Room for a tune of a test's own */
static unsigned char sOwn[sizeof(kTune) + 16];

static void Takes(void)
{
    Tune t;

    (void)Start(&t);
    Tune_Take(&t, 1);
    CHECK(Next(&t) == 51);
    Skip(&t, 11);
    CHECK(Next(&t) == 115);
    (void)Start(&t);
    Tune_Take(&t, 4);                   /* it wraps */
    CHECK(Next(&t) == 115);
    Tune_Take(&t, -1);                  /* that is none */
    CHECK(Next(&t) == 115);
    memcpy(sOwn, kTune, sizeof(kTune));
    sOwn[9] = 2;                        /* both sections are the only take */
    Tune_Start(&t, &sBank, sOwn);
    Tune_Take(&t, 1);
    CHECK(Next(&t) == 115 && t.section == 0);
}

/* Shape, sway and phase of a voice with the second instrument */
static void Shapes(void)
{
    unsigned char other[sizeof(kTune)];
    Tune t;
    unsigned long before;

    memcpy(other, kTune, sizeof(other));
    other[12] = 1;
    Tune_Start(&t, &sBank, other);
    Tune_Layers(&t, 0);
    CHECK(Next(&t) == -2 && Next(&t) == -6 && Next(&t) == -16 && Next(&t) == -32);
    CHECK(Next(&t) == -25 && Next(&t) == -20 && Next(&t) == -16);
    CHECK(Next(&t) == -13 && Next(&t) == -10 && Next(&t) == -8);
    before = t.voice[0].phase;
    CHECK(Next(&t) == -1 && Next(&t) == 0);     /* released: 8 levels at once */
    CHECK(t.voice[0].phase != before && !t.voice[0].on);
}

static void Swayed(void)
{
    unsigned char other[sizeof(kTune)];
    Tune t;
    unsigned long before, step;

    memcpy(other, kTune, sizeof(other));
    other[12] = 1;
    Tune_Start(&t, &sBank, other);
    (void)Next(&t);
    step = t.voice[0].step;
    CHECK(t.voice[0].phase == ((step * TUNE_SLOW) & 0xFFFFFFUL));
    before = t.voice[0].phase;
    (void)Next(&t);                     /* not before its delay */
    CHECK(t.voice[0].phase == ((before + step * TUNE_SLOW) & 0xFFFFFFUL));
    before = t.voice[0].phase;
    (void)Next(&t);
    step += (step >> 8) * 3 * 8 >> 6;
    CHECK(t.voice[0].phase == ((before + step * TUNE_SLOW) & 0xFFFFFFUL));
}

static void Muted(void)
{
    Tune t;

    (void)Start(&t);
    t.mute = 1;
    CHECK(Next(&t) == 41 + 10);
    t.mute = 4;
    CHECK(Next(&t) == 105);
    t.mute = 2;
    CHECK(Next(&t) == 64);
}

/* Any bytes for the first voice, in a section of 24 ticks, the others silent */
static void Start_Own(Tune *t, const unsigned char *events, int size)
{
    memcpy(sOwn, kTune, sizeof(kTune));
    memcpy(sOwn + sizeof(kTune), events, (size_t)size);
    sOwn[25] = sizeof(kTune);
    sOwn[27] = sOwn[29] = 0;
    memset(t, 77, sizeof(*t));
    Tune_Start(t, &sBank, sOwn);
}

/* A 3 has two bits of each length for how a note is touched. */
static void Start_Touched(Tune *t, const unsigned char *events, int size)
{
    Start_Own(t, events, size);
    sOwn[2] = 3;
    Tune_Start(t, &sBank, sOwn);
}

static void Touches(void)
{
    static const unsigned char kEvents[10] = {
        KEY | LOUD, 1, KEY, 1, KEY, SOFT | 1, KEY | LOUD, SOFT | 1, 0, 4
    };
    static const unsigned char kLong[2] = { KEY | LOUD, 63 };
    Tune t;
    int i;

    Start_Touched(&t, kEvents, 10);
    for (i = 0; i < 4; i++) CHECK(Next(&t) == 64);
    for (i = 0; i < 2; i++) CHECK(Next(&t) == 51);
    for (i = 0; i < 4; i++) CHECK(Next(&t) == 32);
    for (i = 0; i < 2; i++) CHECK(Next(&t) == 20);
    CHECK(Next(&t) == 0);
    Start_Touched(&t, kLong, 2);
    Skip(&t, 1);
    CHECK(t.voice[0].left == 31 * 6 + 4 - 1);
    /* in a 2 they are length */
    Start_Own(&t, kEvents + 4, 2);
    CHECK(Next(&t) == 51 && t.voice[0].left == 64 * 6 + 4 - 1);
}

/* Let go at half its length, and by its instrument if it is not short */
static void Short_Notes(void)
{
    static const unsigned char kEvents[4] = { KEY | LOUD, SHORT | 4, KEY | LOUD, 4 };
    Tune t;
    int i;

    Start_Touched(&t, kEvents, 4);
    for (i = 0; i < 6; i++) CHECK(Next(&t) == 64);
    for (i = 6; i < 12; i++) CHECK(Next(&t) == 0);
    for (i = 0; i < 12; i++) CHECK(Next(&t) == 64);
    /* a drum has neither, and keeps its time */
    sOwn[12] = 255;
    sOwn[sizeof(kTune)] = 1 | LOUD;
    Tune_Start(&t, &sBank, sOwn);
    CHECK(Next(&t) == 10 && t.voice[0].left == 11);
    /* nor has a figure, whatever its instrument played before */
    Start_Touched(&t, kEvents, 2);
    (void)Tune_Figure(&t, 0);
    Skip(&t, 1);
    CHECK(t.figure.gate == 2);
}

/* An odd number of steps begins with the even one of 4 ticks, or the odd of 2. */
static void Swings(void)
{
    static const unsigned char kEvents[8] = { KEY | LOUD, 3, 0, 3, KEY | LOUD, 1, 0, 1 };
    Tune t;
    int i;

    Start_Own(&t, kEvents, 8);
    for (i = 0; i < 10; i++) CHECK(Next(&t) == 64);
    for (i = 0; i < 8; i++) CHECK(Next(&t) == 0);
    for (i = 0; i < 4; i++) CHECK(Next(&t) == 64);
    CHECK(Next(&t) == 0 && Next(&t) == 0);
}

/* An even number of steps leaves the turn as it was. */
static void Swings_On(void)
{
    static const unsigned char kEvents[8] = { 0, 2, KEY | LOUD, 1, 0, 1, 0, 4 };
    Tune t;
    int i;

    Start_Own(&t, kEvents, 8);
    for (i = 0; i < 6; i++) CHECK(Next(&t) == 0);
    for (i = 0; i < 4; i++) CHECK(Next(&t) == 64);
    for (i = 0; i < 14; i++) CHECK(Next(&t) == 0);
}

/* Higher than its instrument has a wave for: the highest there is */
static void High(void)
{
    static const unsigned char kHigh[2] = { (KEY + 12) | LOUD, 4 };
    Tune t;

    Start_Own(&t, kHigh, 2);
    CHECK(Next(&t) == 64 && t.voice[0].wave == sBank.scaled);
}

/* What still sounds goes on over a bar, unless its layer goes there. */
static void Over_The_Bar(void)
{
    static const unsigned char kLong[2] = { KEY | LOUD, 8 };
    Tune t;

    Start_Own(&t, kLong, 2);
    Tune_Layers(&t, 3);
    Skip(&t, 5);
    Tune_Layers(&t, 1);
    Skip(&t, 8);
    CHECK(Next(&t) == 64);
    sOwn[13] = 0x10;                    /* the same in layer 1 */
    Tune_Start(&t, &sBank, sOwn);
    Skip(&t, 5);
    Tune_Layers(&t, 1);
    Skip(&t, 6);
    CHECK(Next(&t) == 64 && Next(&t) == 0);
}

/* The first two voices, then the first alone. */
static void Fewer(void)
{
    Tune t;

    (void)Start(&t);
    Tune_Voices(&t, 2);
    CHECK(Next(&t) == 64 + 41);
    Tune_Voices(&t, 3);                 /* they do not come back */
    Skip(&t, 35);
    CHECK(Next(&t) == 64 + 41);
    Tune_Voices(&t, 1);
    CHECK(Next(&t) == 64);              /* let go, and this one ends at once */
    Skip(&t, 34);
    CHECK(Next(&t) == 64);              /* a round later */
    CHECK(Start(&t) && Next(&t) == 64 + 41 + 10);
}

/* A second figure; its first note is the lowest there is. */
static void Low_Figure(void)
{
    unsigned char two[2 * 16];
    TuneBank bank = sBank;
    Tune t;

    memset(two, 0, sizeof(two));
    two[16 + 1] = 1;                    /* a level less */
    two[16 + 2] = 1;
    two[16 + 3] = 4;
    bank.figure = two;
    bank.figures = 2;
    (void)Start(&t);
    t.bank = &bank;
    Skip(&t, 2);
    CHECK(Tune_Figure(&t, 1));
    CHECK(Next(&t) == 64 + 51);
    CHECK(t.figure.step == 6311482UL >> 8);     /* C, an octave under C1 */
    Skip(&t, 3);
    CHECK(Next(&t) == 64 + 41);
    Skip(&t, 6);                        /* over A minor: lower than C1 all the same */
    CHECK(Tune_Figure(&t, 1));
    (void)Next(&t);
    CHECK(t.figure.step == 10614605UL >> 8);
}

/* As many voices as there can be, and a figure */
static void Eight(void)
{
    static const unsigned char kEight[] = {
        'T', 'U', 2, 1, 8, 1, 1, 4, 4, 1, 16, 0,
        0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
        0, 0,
        0, 16, 0, 52, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 50,
        KEY, 4, 0, 4
    };
    Tune t;

    memset(&t, 77, sizeof(t));
    Tune_Start(&t, &sBank, kEight);
    CHECK(Next(&t) == 51 && Tune_Figure(&t, 0));
    CHECK(Next(&t) == 51 - 2 && Next(&t) == 51 - 6 && Next(&t) == 51 - 16);
}

static void Drum_Of_A_Faded_Tune(void)
{
    Tune t;

    (void)Start(&t);
    Skip(&t, 36);
    t.faded = 3 << 8;
    (void)Next(&t);
    CHECK(t.voice[2].hits == 0);
}

/* A Mac SE's: the last nine samples first, each twice, and nothing in between */
static int From_The_Words(Tune *t, unsigned char *out)
{
    static unsigned char words[4 * TUNE_SLOW];
    int i;

    Tune_Words(t, words, 9);
    for (i = 0; i < TUNE_SLOW; i++) {
        const unsigned char *at = words + 4 * ((i + 9) % TUNE_SLOW);

        out[i] = at[0];
        CHECK(at[2] == out[i] && at[1] == 0 && at[3] == 0);
    }
    return 1;
}

/* The demo's music from end to end, with all that a game does to it, against
 * what it was when somebody listened. */
static unsigned long Play_Demo(const unsigned char *bank, long bank_size,
                               const unsigned char *tune, long size,
                               int straight)
{
    static unsigned char room[7 * 16 * 256], out[TUNE_FAST];
    unsigned long sum = 5381;
    TuneBank b;
    Tune t;
    int i, n, made, late = 0;

    n = (int)Tune_BankSize(bank, bank_size);
    CHECK(n - 1UL < sizeof(room));       /* and not 0 */
    Tune_Bank(&b, bank, room);
    b.words = (short)straight;
    memset(&t, 77, sizeof(t));
    CHECK(Tune_Fits(&b, tune, size));
    Tune_Start(&t, &b, tune);
    for (n = 0; n < 1000; n++) {
        if (n == 1 || n == 550 || n == 801) (void)Tune_Figure(&t, (short)(n & 1));
        if (n == 200) Tune_Layers(&t, 1);
        if (n == 300) Tune_Layers(&t, 3);
        if (n == 420) Tune_Break(&t, 40);
        if (n == 700) Tune_Take(&t, 1);
        if (n == 900) Tune_Fade(&t, 90);
        made = Tune_Tick(&t, out);
        if (!made) break;
        if (made == TUNE_WORDS) late += From_The_Words(&t, out);
        for (i = 0; i < b.samples; i++) sum = (sum * 33 + out[i]) & 0xFFFFFFFFUL;
    }
    CHECK(straight ? late > 100 && late < n : late == 0);
    return (sum + (unsigned long)n) & 0xFFFFFFFFUL;
}

static void Demo(void)
{
    const unsigned long slow = Play_Demo(kBandSe, sizeof(kBandSe), kBallSe, sizeof(kBallSe), 0);
    const unsigned long fast = Play_Demo(kBand22, sizeof(kBand22), kBall22, sizeof(kBall22), 0);

    CHECK(slow == 3389192767UL);
    CHECK(Play_Demo(kBandSe, sizeof(kBandSe), kBallSe, sizeof(kBallSe), 1) == slow);
    CHECK(fast == 2231118545UL);
    CHECK(Play_Demo(kBand22, sizeof(kBand22), kEnd22, sizeof(kEnd22), 0) == 1291872433UL);
}

TESTS(Test_Tune)
{
    unsigned char *const edge = Up_To_The_Edge(0);

    Make_Bank();
    Banks();
    Refused();
    Just_Fits();
    Last_Of_Each();
    Two_To_The_Hardware();
    Every_Length(edge);
    Every_Byte(edge);
    Without_A_Tune();
    Heard();
    Ends();
    Unheard();
    Layers();
    Silences();
    Fades();
    Drums_Do_Not_Fade();
    Figures();
    Pitches();
    Takes();
    Shapes();
    Swayed();
    Muted();
    Touches();
    Short_Notes();
    Swings();
    Swings_On();
    High();
    Over_The_Bar();
    Fewer();
    Low_Figure();
    Eight();
    Drum_Of_A_Faded_Tune();
    Demo();
}
