/* test_tune.c -- The player, with a tune whose every sample is known. */
#include "check.h"
#include "tune.h"
#include "tune_data.h"
#include "demo_tunes.h"      /* the demo's, as bytes: cmake/demo.cmake */
#include "edge.h"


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
    memset(&sBank, 0x55, sizeof(sBank));        /* it was something else before */
    Tune_Bank(&sBank, sBankBytes, sRoom);
    CHECK(sBank.samples == TUNE_SLOW && sBank.drums == 1 && sBank.words == 0);
    CHECK((signed char)sRoom[0] == 2 && sRoom[15 * 256] == 64 && sRoom[14 * 256 + 255] == 51);
    CHECK((signed char)sRoom[31 * 256] == -32);
}

/* A place and what does not belong there; for the tune in place 3 a 2, as if for a Mac
 * of twice the samples */
typedef struct { unsigned char at, wrong; } Fault;
static const Fault kBankFaults[] = {
    { 0, 'X' }, { 1, 'X' }, { 2, 1 }, { 2, 3 }, { 3, 0 }, { 3, 3 },
    { 4, 0 }, { 5, 1 },         /* no instruments, too few waves */
    { 8, 0 }, { 9, 128 }, { 11, 16 }, { 18, 0 }, { 18, 3 }, { 28, 2 },
    { 33, 1 }, { 34, 128 }, { 35, HITS + 1 }
};
static const Fault kTuneFaults[] = {
    { 0, 'X' }, { 1, 'X' }, { 2, 1 }, { 2, 4 }, { 3, 2 }, { 4, 9 }, { 6, 0 }, { 9, 3 },
    { 12, 2 }, { 14, 254 }, { 19, 2 }, { 20, 128 }, { 21, 0 },
    { 44, 97 }, { 45, 0 }, { 55, 3 }, { 52, 2 }, { 7, 0 }, { 10, 0 }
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
}

/* The largest of everything is not refused. */
static void Just_Fits(void)
{
    static const Fault kMost[] = { { 9, 127 }, { 11, 15 } };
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
    tune[2] = 3;                                /* the length of a note has 6 bits */
    tune[45] = SOFT | 4;
    CHECK(Tune_Fits(&sBank, tune, sizeof(tune)));
    tune[45] = SOFT | SHORT;
    CHECK(!Tune_Fits(&sBank, tune, sizeof(tune)));
}

/* An event of 32,767 ticks is the longest that the player can count down. */
static void Too_Long(void)
{
    static unsigned char tune[24] = {
        'T', 'U', 2, 1, 1, 1, 1, 128, 129, 0, 12, 0, 0, 0, 0, 0,
        0, 200, 0, 0, 0, 22, 1, 255             /* one section, one note of 255 steps */
    };

    CHECK(Tune_Fits(&sBank, tune, sizeof(tune)));
    tune[8] = 130;
    CHECK(!Tune_Fits(&sBank, tune, sizeof(tune)));
}

/* Steps of 2 and 5 ticks in turn: two notes of one step fill 7. */
static void Odd_Steps(void)
{
    static const unsigned char kTwo[26] = {
        'T', 'U', 2, 1, 1, 1, 1, 2, 5, 0, 12, 0, 0, 0, 0, 0,
        0, 7, 0, 0, 0, 22, 1, 1, 1, 1
    };

    static const unsigned char kNotes[2][2 * 3] = { { 1, 1, 1, 1, 1, 1 }, { 1, 2, 1, 1, 1, 255 } };
    unsigned char tune[28];
    int i;

    CHECK(Tune_Fits(&sBank, kTwo, sizeof(kTwo)));
    memcpy(tune, kTwo, 22);
    tune[7] = 5;                /* now of 5 and 2: 5 + 2 + 5, and 7 + 5 with a third unused */
    tune[8] = 2;
    tune[17] = 12;
    for (i = 0; i < 2; i++) {
        memcpy(tune + 22, kNotes[i], 6);
        CHECK(Tune_Fits(&sBank, tune, i ? 26 : 28));
    }
}

/* A voice behind the tune's own is not looked at, whatever it was. */
static void Only_Its_Own(void)
{
    Tune t;

    CHECK(Start(&t));
    CHECK(Next(&t) == 115);
    t.voice[t.voices] = t.voice[0];
    CHECK(Next(&t) == 115);
}

/* The last of five drums is looked at as the first; figures are only left out. */
static void Last_Of_Each(void)
{
    enum { DRUM = 32, FIGURES = DRUM + 5 * 4, WAVES = FIGURES + 2 * 16 };
    static unsigned char bank[WAVES + 2 * 256 + HITS];
    static unsigned char room[2 * 16 * 256];
    TuneBank b;
    int i;

    memcpy(bank, sBankBytes, DRUM);
    for (i = DRUM; i < FIGURES; i += 4) memcpy(bank + i, sBankBytes + DRUM, 4);
    memset(bank + FIGURES, 255, 2 * 16);
    memset(bank + WAVES, 64, 256);
    bank[6] = 5;
    bank[7] = 2;
    CHECK(Tune_BankSize(bank, sizeof(bank)));
    Tune_Bank(&b, bank, room);
    CHECK(b.drums == 5 && room[15 * 256] == 64 && room[31 * 256] == 0);
    bank[FIGURES - 1]++;                /* one sample more than there are */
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
/* Up to two bytes wrong in any way: refused, or it plays and reads nothing that is not
 * its. The places count through the bank's head and then the tune. 1: it played. */
static int Damaged(unsigned char *edge, const int *at, const int *wrong, int many)
{
    static unsigned char room[256 * 16 * 256], out[TUNE_FAST];
    const int head = (int)sizeof(kBankHead);
    unsigned char *const tune = edge - sizeof(kTune);
    unsigned char *const bank = (unsigned char *)(((unsigned long)tune - sizeof(sBankBytes)) & ~1UL);
    TuneBank b;
    Tune t;
    int i;

    memcpy(bank, sBankBytes, sizeof(sBankBytes));
    memcpy(tune, kTune, sizeof(kTune));
    for (i = 0; i < many; i++) *(at[i] < head ? bank + at[i] : tune + at[i] - head) = (unsigned char)wrong[i];
    if (!Tune_BankSize(bank, sizeof(sBankBytes))) return 0;
    Tune_Bank(&b, bank, room);
    if (!Tune_Fits(&b, tune, sizeof(kTune))) return 0;
    Tune_Start(&t, &b, tune);
    for (i = 0; i < 80; i++) (void)Tune_Tick(&t, i & 1 ? out : 0);
    return 1;
}

static void Every_Byte(unsigned char *edge)
{
    const int places = (int)(sizeof(kBankHead) + sizeof(kTune));
    long n, all = 0, played = 0;
    int at[2], wrong[2];

    for (n = 0; n < 256L * places; n += STEP) {
        at[0] = (int)(n >> 8);
        wrong[0] = (int)(n & 255);
        all++;
        played += Damaged(edge, at, wrong, 1);
    }
    CHECK(played > all / 8 && played < all);
    /* and two: one may hide what the other does; half of them in the tune's first bytes,
     * half with a small number, where a count is */
    for (n = 0; n < 20000L / STEP; n++) {
        at[0] = Roll(places);
        at[1] = Roll(2) ? Roll(places) : (int)sizeof(kBankHead) + Roll(16);
        wrong[0] = Roll(256);
        wrong[1] = Roll(Roll(2) ? 256 : 8);
        (void)Damaged(edge, at, wrong, 2);
    }
}

/* A player that nothing was given yet, and one whose tune is over */
static void Without_A_Tune(void)
{
    Tune t;

    t.data = 0;
    t.bank = &sBank;
    CHECK(Next(&t) == 99 && sOut[0] == 128 && sOut[TUNE_SLOW - 1] == 128);
    CHECK(!Tune_Tick(&t, 0));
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
    CHECK(t.data == 0);                 /* gk_tune.c asks */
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

static void Pitches(void)
{
    Tune t;
    unsigned long c;

    (void)Start(&t);
    Skip(&t, 2);
    c = t.voice[0].step;
    CHECK(c == 6311482UL >> 4);         /* C4: four octaves under C8 */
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

/* As many voices as there can be */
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
    CHECK(Next(&t) == 51 && Next(&t) == 51);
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
    CHECK(fast == 3196585284UL);
    CHECK(Play_Demo(kBand22, sizeof(kBand22), kEnd22, sizeof(kEnd22), 0) == 1291872433UL);
}

TESTS(Test_Tune)
{
    unsigned char *const edge = Up_To_The_Edge(0);

    Make_Bank();
    Banks();
    Refused();
    Just_Fits();
    Too_Long();
    Odd_Steps();
    Only_Its_Own();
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
    Eight();
    Drum_Of_A_Faded_Tune();
    Demo();
}
