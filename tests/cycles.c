/* cycles.c -- What the busy routines cost a Mac SE, in cycles of its 8 MHz
 * 68000 without the wait for video. A build compares it with cycles.txt, so
 * that a change of either is seen in the commit that makes it.
 */
#include <string.h>
#include "ask.h"
#include "cycles_mac.h"
#include "gk_bits1.h"
#include "gk_dirty.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_name.h"
#include "gk_text.h"
#include "gk_screen.h"
#include "gk_wire.h"
#include "gk_data.h"
#include "gk_se_words.h"
#include "gk_snd.h"
#include "gk_sound.h"
#include "gk_speaker.h"
#include "gk_time.h"
#include "tune.h"
#include "demo_tunes.h"
#include "tune_data.h"

#define ROW  64                 /* the SE's screen */
#define HIGH 342

static unsigned char sScreen[ROW * HIGH], sBuffer[ROW * HIGH];
static unsigned char sCell[32 * 8];
static const GkPic kScreen = { sScreen, ROW, 512, HIGH, 0 };
static const GkPic kDeep = { sScreen, 176, 176, 120, 1 };      /* a part of a colour one */
static unsigned sFrom, sEmpty;

/* the C beside the assembler, see twins.c */
extern __typeof__(GkBits1_Cell) C_GkBits1_Cell;
extern __typeof__(GkBits1_Copy) C_GkBits1_Copy;
extern __typeof__(GkPic_Fill) C_GkPic_Fill;
extern __typeof__(GkFont_Text) C_GkFont_Text;

#define TIME(call) \
    do { \
        sFrom = (unsigned)Ask(3, 0); \
        call; \
        sFrom = (unsigned)Ask(3, 0) - sFrom - sEmpty; \
        Say(": "); \
        Number(sFrom); \
    } while (0)

#define COST(name, call) \
    do { \
        Say(name); \
        TIME(call); \
        Say("\n"); \
    } while (0)

/* a routine written for the 68000, and its C */
#define BOTH(name, fn, args) \
    do { \
        Say(name); \
        TIME(fn args); \
        Say(", in C"); \
        TIME(C_##fn args); \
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
        { "cell 32 of two sheets, on it", 64, 32, 2 },
        { "cell 24 without a mask, on it", 48, 24, 0 },
        { "cell 24 without a mask, off it by 12", 60, 24, 0 }
    };
    GkCell1 c;
    int i;

    for (i = 0; i < (int)sizeof(sCell); i++) sCell[i] = (unsigned char)(i * 37 | 1);
    c.bits = sCell + 4;
    c.step = 8;
    for (i = 0; i < (int)(sizeof(kCases) / sizeof(kCases[0])); i++) {
        c.mask = kCases[i].masked == 2 ? sCell + 2 : kCases[i].masked ? sCell : 0;
        c.w = c.h = kCases[i].side;
        BOTH(kCases[i].name, GkBits1_Cell, (&kScreen, kCases[i].x, 40, &c));
    }
}

static void Copies(void)
{
    BOTH("copy 16 x 16", GkBits1_Copy, (sScreen, ROW, sBuffer, ROW, 4, 6, 16));
    BOTH("copy 24 x 24", GkBits1_Copy, (sScreen, ROW, sBuffer, ROW, 4, 7, 24));
    BOTH("copy 48 x 24", GkBits1_Copy, (sScreen, ROW, sBuffer, ROW, 4, 10, 24));
    BOTH("copy 64 x 64", GkBits1_Copy, (sScreen, ROW, sBuffer, ROW, 4, 12, 64));
    BOTH("copy 128 x 64", GkBits1_Copy, (sScreen, ROW, sBuffer, ROW, 4, 20, 64));
    BOTH("copy 64 x 64 in 8 bits", GkBits1_Copy, (sScreen, 320, sBuffer, 320, 0, 64, 64));
    BOTH("copy the screen", GkBits1_Copy, (sScreen, ROW, sBuffer, ROW, 0, ROW, HIGH));
    BOTH("copy 512 x 100 out of 1024", GkBits1_Copy, (sScreen, ROW, sBuffer, 2 * ROW, 0, ROW, 100));
}

static void Text(void)
{
    static const char kLine[] = "A line of news here.";

    BOTH("20 letters", GkFont_Text, (&kScreen, 16, 40, kLine, GK_BLACK, GK_WHITE, 1));
    BOTH("20 letters over a picture", GkFont_Text, (&kScreen, 16, 40, kLine, GK_WHITE, GK_NO_PAPER, 1));
    BOTH("20 letters between bytes", GkFont_Text, (&kScreen, 19, 40, kLine, GK_BLACK, GK_WHITE, 1));
    BOTH("3 letters", GkFont_Text, (&kScreen, 16, 40, "120", GK_BLACK, GK_WHITE, 1));
    BOTH("3 letters between bytes", GkFont_Text, (&kScreen, 19, 40, "120", GK_BLACK, GK_WHITE, 1));
    COST("20 letters in 8 bits", GkFont_Text(&kDeep, 5, 40, kLine, GK_BLACK, GK_WHITE, 1));
    COST("20 letters in 8 bits over a picture", GkFont_Text(&kDeep, 5, 40, kLine, GK_BLACK, GK_NO_PAPER, 1));
    COST("10 large letters in 8 bits", GkFont_Text(&kDeep, 5, 40, kLine + 10, GK_BLACK, GK_WHITE, 2));
    BOTH("20 large letters", GkFont_Text, (&kScreen, 16, 40, kLine, GK_BLACK, GK_WHITE, 2));
}

static void Rest(void)
{
    static GkDirty dirty;
    unsigned char bytes[16];
    char name[12];
    char line[40];
    GkWire w;

    dirty.w = 512;
    dirty.h = HIGH;
    BOTH("fill 64 x 64", GkPic_Fill, (&kScreen, 16, 16, 64, 64, GK_BLACK));
    BOTH("fill 16 x 16 at 7", GkPic_Fill, (&kScreen, 7, 16, 16, 16, GK_WHITE));
    BOTH("fill 200 x 20 at 19", GkPic_Fill, (&kScreen, 19, 3, 200, 20, GK_BLACK));
    BOTH("fill 24 x 16 at 8", GkPic_Fill, (&kScreen, 8, 16, 24, 16, GK_BLACK));
    BOTH("fill 100 x 1 at 5", GkPic_Fill, (&kScreen, 5, 16, 100, 1, GK_WHITE));
    BOTH("fill the screen", GkPic_Fill, (&kScreen, 0, 0, 512, HIGH, GK_WHITE));
    COST("fill 64 x 64 in 8 bits", GkPic_Fill(&kDeep, 16, 16, 64, 64, GK_BLACK));
    COST("frame 64 x 64", GkPic_Frame(&kScreen, 16, 16, 64, 64, GK_BLACK));
    COST("dirty, a new one", GkDirty_Add(&dirty, 20, 20, 16, 16));
    COST("dirty, joined", GkDirty_Add(&dirty, 30, 24, 16, 16));
    GkWire_Open(&w, bytes, sizeof(bytes));
    COST("put 8", GkWire_Put8(&w, 1));
    COST("put 16", GkWire_Put16(&w, 1));
    COST("put 32", GkWire_Put32(&w, 1));
    GkWire_Read(&w, bytes, sizeof(bytes));
    COST("get 32", (void)GkWire_Get32(&w));
    COST("tidy a name", (void)GkName_Tidy(name, sizeof(name), "Anna", 4, GK_ASCII));
    COST("a line of 33 letters with a number and a name",
         (void)GkText_Form(GK_FIELD(line), "Round %d: %s is out of the game", 12, "Anna"));
}

/* As gk_se.c does it */
static void To_The_Words(Tune *t, unsigned char *words)
{
    static unsigned char out[TUNE_SLOW];

    if (Tune_Tick(t, out) == TUNE_WORDS) {
        Tune_Words(t, words, 9);
    } else {
        GkSnd_Words(words, out, 176);
        GkSnd_Words(words, out, TUNE_SLOW - 176);
    }
}

/* All of this, 60 times a second, is what music takes of a Mac SE. */
static void Music(void)
{
    static unsigned char room[2 * 16 * 256], out[TUNE_SLOW], words[740], touched[sizeof(kTune)];
    TuneBank bank;
    Tune t;
    int i;

    Make_Bank();
    Tune_Bank(&bank, sBankBytes, room);
    Tune_Start(&t, &bank, kTune);
    COST("music, a tick of 2 voices and a drum", (void)Tune_Tick(&t, out));
    for (i = 0; i < 23; i++) (void)Tune_Tick(&t, 0);
    COST("music, a tick of 1 voice", (void)Tune_Tick(&t, out));
    Tune_Start(&t, &bank, kTune);
    COST("music, unheard, 3 notes begin", (void)Tune_Tick(&t, 0));
    memcpy(touched, kTune, sizeof(touched));
    touched[2] = 3;
    Tune_Start(&t, &bank, touched);
    COST("music, the same in format 3", (void)Tune_Tick(&t, 0));
    for (i = 0; i < 24; i++) (void)Tune_Tick(&t, 0);
    bank.words = 1;
    COST("music, a tick of 1 voice, to the hardware", To_The_Words(&t, words));
    COST("music, a tick unheard", (void)Tune_Tick(&t, 0));
    COST("another hum, halved once", GkSnd_Soft(out, (signed char *)words, 1));
    COST("music, a tick to the hardware", GkSnd_Words(words, out, TUNE_SLOW));
}

/* What gk_sound.c needs of a machine, and here is none */
unsigned char *GkData_Load(unsigned long type, short id, long *size) { (void)type; (void)id; (void)size; return 0; }
void GkData_Free(unsigned char *bytes) { (void)bytes; }
unsigned long GkTime_Ticks(void) { return 0; }
short GkSpeaker_Open(void) { return 1; }
void GkSpeaker_Close(void) { }
void GkSpeaker_Start(short voice, const GkSnd *s) { (void)voice; (void)s; }
void GkSpeaker_Stop(short voice) { (void)voice; }
unsigned char *GkSpeaker_Double(GkSnd *s, unsigned char *data) { (void)s; return data; }
int GkSpeaker_Hum(const unsigned char *loop) { return loop != 0; }

static void Hums(void)
{
    static signed char loop[GK_SND_TICK];

    (void)GkSound_Open(0, 0, 0);
    COST("GkSound_Hum, a motor's next loop", GkSound_Hum((loop[0] = 9, loop), 1));
    COST("GkSound_Hum, the same again", GkSound_Hum(loop, 1));
}

/* The budget: so many hundredths of an SE's time, which has 130,240 cycles in a
 * tick. The build fails when it is not kept. */
static void Within(const char *name, unsigned took, unsigned percent)
{
    Say(name);
    Say(": ");
    Number(took);
    Say(took > percent * 1302 ? " OVER BUDGET\n" : "\n");
}

/* The demo's ball, three voices and drums, from end to end and to the hardware */
static void Whole_Tune(void)
{
    static unsigned char room[7 * 16 * 256], words[740];
    TuneBank bank;
    Tune t;
    unsigned sum = 0, most = 0, n;

    Tune_Bank(&bank, kBandSe, room);
    bank.words = 1;
    COST("music, the demo's, looked over when it is loaded",
         (void)Tune_Fits(&bank, kBallSe, sizeof(kBallSe)));
    Tune_Start(&t, &bank, kBallSe);
    for (n = 0; n < 1000; n++) {
        const unsigned from = (unsigned)Ask(3, 0);
        unsigned took;

        To_The_Words(&t, words);
        took = (unsigned)Ask(3, 0) - from - sEmpty;
        sum += took;
        if (took > most) most = took;
    }
    Within("music, the demo's, a tick on average", sum / n, 20);
    Within("music, the demo's, the dearest tick", most, 30);
}

#define SHARE(name, call, percent) \
    do { \
        sFrom = (unsigned)Ask(3, 0); \
        call; \
        Within(name, (unsigned)Ask(3, 0) - sFrom - sEmpty, percent); \
    } while (0)

/* What a game asks for in every pass. The Mac's own calls in it cost nothing here, and
 * more than all of this on a Mac: demo/bench-se.txt. */
static void Passes(void)
{
    GkEvent e;
    GkKeys keys;
    short i;

    Mac_Is_Open(sBuffer, sScreen);
    Mac_Mouse(100, 100);
    (void)GkInput_Next(&e, GK_BUSY | GK_MOUSE);
    (void)GkInput_Next(&e, GK_BUSY | GK_MOUSE);
    SHARE("GkInput_Next, nothing new", (void)GkInput_Next(&e, GK_BUSY), 1);
    SHARE("GkInput_Next, the mouse too, at rest", (void)GkInput_Next(&e, GK_BUSY | GK_MOUSE), 1);
    Mac_Mouse(101, 100);
    SHARE("GkInput_Next, the mouse moved", (void)GkInput_Next(&e, GK_BUSY | GK_MOUSE), 2);
    SHARE("GkInput_Keys", GkInput_Keys(keys), 1);
    SHARE("GkScreen_Covered", (void)GkScreen_Covered(), 1);
    GkScreen_Touched(96, 96, 32, 24);
    SHARE("GkScreen_Show, 32 x 24 out of the buffer", GkScreen_Show(), 3);
    for (i = 0; i < 6; i++) GkScreen_Touched((short)(16 + 80 * i), (short)(40 * i), 32, 24);
    SHARE("GkScreen_Show, six of them", GkScreen_Show(), 14);
    Mac_Is_Open(sScreen, sScreen);
    SHARE("GkScreen_Touched and _Show without a buffer", (GkScreen_Touched(96, 96, 32, 24), GkScreen_Show()), 1);
}

/* What gk_se.c does in a tick of an effect */
static void Effect(void)
{
    static unsigned char in[2 * TUNE_SLOW], words[740];
    unsigned from = (unsigned)Ask(3, 0);

    GkSnd_Words(words, in, TUNE_SLOW);
    Within("an effect, a tick", (unsigned)Ask(3, 0) - from - sEmpty, 5);
    from = (unsigned)Ask(3, 0);
    GkSe_Words(words, in);
    Within("an effect of 370 samples, a tick", (unsigned)Ask(3, 0) - from - sEmpty, 3);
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
    Hums();
    Whole_Tune();
    Effect();
    Passes();
    Ask(0, 0);
}
