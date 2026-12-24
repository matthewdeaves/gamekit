/* cycles.c -- What the busy routines cost a Mac SE, in cycles of its 8 MHz
 * 68000 without the wait for video. A build compares it with cycles.txt, so
 * that a change of either is seen in the commit that makes it.
 *
 * Against the best copy in a game all are quicker or as quick but one: a fill
 * one row high takes 130 more than Deep Ping's, for the four bytes at a time
 * that halve every other fill. */
#include "ask.h"
#include "gk_bits1.h"
#include "gk_dirty.h"
#include "gk_font.h"
#include "gk_name.h"
#include "gk_wire.h"
#include "tune.h"
#include "tune_data.h"

#define ROW  64                 /* the SE's screen */
#define HIGH 342

static unsigned char sScreen[ROW * HIGH], sBuffer[ROW * HIGH];
static unsigned char sCell[32 * 8];
static const GkPic kScreen = { sScreen, ROW, 512, HIGH, 0 };
static unsigned sFrom, sEmpty;

#define COST(name, call) \
    do { \
        sFrom = (unsigned)Ask(3, 0); \
        call; \
        sFrom = (unsigned)Ask(3, 0) - sFrom - sEmpty; \
        Say(name); \
        Say(": "); \
        Number(sFrom); \
        Say("\n"); \
    } while (0)

static void Cells(void)
{
    static const struct { const char *name; short x, side, masked; } kCases[] = {
        { "cell 16, on the word grid", 32, 16, 1 },
        { "cell 16, off it by 5", 37, 16, 1 },
        { "cell 16, off it by 12", 44, 16, 1 },
        { "cell 24, on it", 48, 24, 1 },
        { "cell 24, off it by 12", 60, 24, 1 },
        { "cell 32, on it", 64, 32, 1 },
        { "cell 32, off it by 5", 69, 32, 1 },
        { "cell 32, over the left edge", -9, 32, 1 },
        { "cell 32, over the right edge", 500, 32, 1 },
        { "cell 24 without a mask, on it", 48, 24, 0 },
        { "cell 24 without a mask, off it by 12", 60, 24, 0 }
    };
    GkCell1 c;
    int i;

    for (i = 0; i < (int)sizeof(sCell); i++) sCell[i] = (unsigned char)(i * 37 | 1);
    c.bits = sCell + 4;
    c.step = 8;
    for (i = 0; i < (int)(sizeof(kCases) / sizeof(kCases[0])); i++) {
        c.mask = kCases[i].masked ? sCell : 0;
        c.w = c.h = kCases[i].side;
        COST(kCases[i].name, GkBits1_Cell(&kScreen, kCases[i].x, 40, &c));
    }
}

static void Copies(void)
{
    COST("copy 16 x 16", GkBits1_Copy(sScreen, ROW, sBuffer, ROW, 4, 6, 16));
    COST("copy 24 x 24", GkBits1_Copy(sScreen, ROW, sBuffer, ROW, 4, 7, 24));
    COST("copy 48 x 24", GkBits1_Copy(sScreen, ROW, sBuffer, ROW, 4, 10, 24));
    COST("copy 64 x 64", GkBits1_Copy(sScreen, ROW, sBuffer, ROW, 4, 12, 64));
    COST("copy 128 x 64", GkBits1_Copy(sScreen, ROW, sBuffer, ROW, 4, 20, 64));
    COST("copy the screen", GkBits1_Copy(sScreen, ROW, sBuffer, ROW, 0, ROW, HIGH));
}

static void Text(void)
{
    static const char kLine[] = "A line of news here.";

    COST("20 letters", GkFont_Text(&kScreen, 16, 40, kLine, GK_BLACK, GK_WHITE, 1));
    COST("20 letters over a picture",
         GkFont_Text(&kScreen, 16, 40, kLine, GK_WHITE, GK_NO_PAPER, 1));
    COST("20 letters between bytes",
         GkFont_Text(&kScreen, 19, 40, kLine, GK_BLACK, GK_WHITE, 1));
    COST("20 large letters", GkFont_Text(&kScreen, 16, 40, kLine, GK_BLACK, GK_WHITE, 2));
}

static void Rest(void)
{
    static GkDirty dirty;
    unsigned char bytes[16];
    char name[12];
    GkWire w;

    dirty.w = 512;
    dirty.h = HIGH;
    COST("fill 64 x 64", GkPic_Fill(&kScreen, 16, 16, 64, 64, GK_BLACK));
    COST("fill 200 x 20 at 19", GkPic_Fill(&kScreen, 19, 3, 200, 20, GK_BLACK));
    COST("frame 64 x 64", GkPic_Frame(&kScreen, 16, 16, 64, 64, GK_BLACK));
    COST("dirty, a new one", GkDirty_Add(&dirty, 20, 20, 16, 16));
    COST("dirty, joined", GkDirty_Add(&dirty, 30, 24, 16, 16));
    GkWire_Open(&w, bytes, sizeof(bytes));
    COST("put 8", GkWire_Put8(&w, 1));
    COST("put 16", GkWire_Put16(&w, 1));
    COST("put 32", GkWire_Put32(&w, 1));
    GkWire_Open(&w, bytes, sizeof(bytes));
    COST("get 32", (void)GkWire_Get32(&w));
    COST("tidy a name", (void)GkName_Tidy(name, sizeof(name), "Anna", 4, GK_ASCII));
}

/* All of this, 60 times a second, is what music takes of a Mac SE. */
static void Music(void)
{
    static unsigned char room[2 * 16 * 256], out[TUNE_SLOW], words[740];
    TuneBank bank;
    Tune t;

    Make_Bank();
    Tune_Bank(&bank, sBankBytes, room);
    (void)Tune_Start(&t, &bank, kTune, sizeof(kTune));
    COST("music, a tick of 2 voices and a drum", (void)Tune_Tick(&t, out));
    COST("music, a tick unheard", (void)Tune_Tick(&t, 0));
    COST("music, a tick to the hardware", Tune_Words(words, out, TUNE_SLOW));
}

void Sim_Main(int a, int b)
{
    (void)a;
    (void)b;
    sFrom = (unsigned)Ask(3, 0);
    sEmpty = (unsigned)Ask(3, 0) - sFrom;
    Cells();
    Copies();
    Text();
    Rest();
    Music();
    Ask(0, 0);
}
