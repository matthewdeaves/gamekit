/* test_report.c -- The report's lines on their way to a file and a picture. */
#include <string.h>
#include "check.h"
#include "gk_file.h"
#include "gk_font.h"
#include "gk_input.h"
#include "gk_report.h"
#include "gk_screen.h"
#include "gk_time.h"

#define ROW 64
#define HIGH 48

static unsigned char sGot[ROW * HIGH], sWant[ROW * HIGH];
static char sFile[2][GK_REPORT_MOST + 1];       /* the named one, and "out" */
static int sIsOut, sLocked, sShown;
static long sTouched;
static short sEvent[5], sAt, sCovered, sBefore, sDrained;  /* events, -1: none yet; keys from before */
static unsigned long sNow = (unsigned long)-3;

unsigned long GkTime_Ticks(void) { return sNow++; }
void GkScreen_Touched(short x, short y, short w, short h) { sTouched = x + y + (long)w * h; }
int GkScreen_Covered(void) { return sCovered > 0 && sCovered--; }
void GkScreen_Show(void) { CHECK(!sCovered && sTouched == ROW * 8L * HIGH); sShown++; }

int GkInput_Next(GkEvent *e, int flags)
{
    if (sBefore) return e->what = GK_KEY, sBefore--, 1;
    e->what = flags & GK_BUSY ? 0 : sEvent[sAt];
    if (e->what) sAt++;
    if (e->what < 0) e->what = 0;
    sDrained = !e->what;
    return e->what;
}

int GkFile_Text(const char *name, const char *text, long size, int make)
{
    int out = !strcmp(name, "out");

    CHECK(make == !out && size <= GK_REPORT_MOST);
    if (sLocked || (out && !sIsOut)) return 0;
    memcpy(sFile[out], text, (size_t)size);
    sFile[out][size] = 0;
    return 1;
}

static GkPic Picture(unsigned char *bits)
{
    GkPic p = { 0, ROW, ROW * 8, HIGH, 0 };

    p.bits = bits;
    return p;
}

static void Files(void)
{
    GkReport_Line("one");
    GkReport_Line("");
    GkReport_Line("three");
    CHECK(GkReport_Save("Bench") == GK_REPORT_SAVED);
    CHECK(!strcmp(sFile[0], "one\n\nthree\n"));
    sIsOut = 1;
    CHECK(GkReport_Save("Bench") == (GK_REPORT_SAVED | GK_REPORT_SENT));
    CHECK(!strcmp(sFile[1], sFile[0]));
    sLocked = 1;
    CHECK(GkReport_Save("Bench") == 0);
    sLocked = 0;
}

/* Two lines and one of 65 letters, on 64 */
static void Shown(void)
{
    static const char kLong[] =
        "0123456789012345678901234567890123456789012345678901234567890123X";
    GkPic got = Picture(sGot), want = Picture(sWant);
    char row[65];

    GkReport_Line(kLong);
    memcpy(row, kLong, 64);
    row[64] = 0;
    memset(sGot, 0x55, sizeof(sGot));
    GkFont_Text(&want, 0, 0, "one", GK_BLACK, GK_WHITE, 1);
    GkFont_Text(&want, 0, 18, "three", GK_BLACK, GK_WHITE, 1);
    GkFont_Text(&want, 0, 27, row, GK_BLACK, GK_WHITE, 1);
    GkFont_Text(&want, 0, 36, "X", GK_BLACK, GK_WHITE, 1);
    sBefore = 2;
    CHECK(GkReport_Show(&got, 5) == 0 && sShown == 1 && !sBefore);
    CHECK(sNow == 3);                   /* the clock wrapped on the way */
    CHECK(!memcmp(sGot, sWant, sizeof(sGot)));
    sNow = 0;
    CHECK(GkReport_Show(&got, 5) == 0 && sNow == 6);
    memset(sWant, 0, sizeof(sWant));
    CHECK(!memcmp(sGot, sWant, sizeof(sGot)));
    CHECK(GkReport_Save("Bench") == (GK_REPORT_SAVED | GK_REPORT_SENT));
    CHECK(sFile[0][0] == 0);            /* forgotten */
}

static void What_Ends_It(void)
{
    static const short kEnd[3] = { GK_KEY, GK_PRESS, GK_QUIT };
    GkPic got = Picture(sGot);
    int i;

    for (i = 0; i < 3; i++) {
        sEvent[0] = GK_AWAY;
        sEvent[1] = (short)(i == 0 ? GK_BACK : i == 1 ? GK_REDRAW : GK_AWAY);
        sEvent[2] = -1;
        sEvent[3] = kEnd[i];
        sAt = sShown = 0;
        CHECK(GkReport_Show(&got, 1000) == kEnd[i]);
        CHECK(sShown == (i < 2 ? 2 : 1) && sAt == 4 && sDrained);  /* until it says 0 */
    }
}

/* System 6 says nothing when the cover goes: what is owed is drawn then. */
static void Uncovered(void)
{
    GkPic got = Picture(sGot);

    sEvent[0] = sAt = sShown = 0;
    sCovered = 3;
    CHECK(GkReport_Show(&got, 10) == 0 && sShown == 1 && sCovered == 0);
}

/* What no longer fits is left out whole. */
static void Full(void)
{
    char line[100];
    int i;

    memset(line, 'x', 99);
    line[99] = 0;
    for (i = 0; i < 39; i++) GkReport_Line(line);
    line[98] = 0;
    GkReport_Line(line);                /* one letter is left */
    GkReport_Line("y");
    GkReport_Line("");
    GkReport_Line("");
    (void)GkReport_Save("Bench");
    CHECK(strlen(sFile[0]) == GK_REPORT_MOST && !strchr(sFile[0], 'y'));
}

TESTS(Report)
{
    Files();
    Shown();
    What_Ends_It();
    Uncovered();
    Full();
}
