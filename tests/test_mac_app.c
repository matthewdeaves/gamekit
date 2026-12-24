/* test_mac_app.c -- Starting up on a Mac, and whose it is. OLD_MAC: a 68k. */
#include <string.h>
#include "check.h"
#include "gk_app.h"
#include "gk_mac.h"
#include "gk_stack.h"
#include "toolbox.h"

struct Menu { short id, items, inserted, checked; };

__typeof__(qd) qd;

static struct Menu sMenu[2] = { { 128, 0, 0, 0 }, { 129, 0, 0, 0 } };
static int sSteps, sDrawn, sLeft, sMasters, sFlushed, sArrow;
static long sCpu;
static struct Window sBoxIs;
static WindowPtr sBox, sPort;
static int sNoBox, sWaited, sBoxes;
static char sSaid[40];
static const char *sOwner, *sMachine;   /* Pascal strings */

/* ---- In the order in which they must come ---- */

static void Step(int n) { CHECK(sSteps == n - 1); sSteps = n; }

void GkStack_Make(long bytes) { CHECK(bytes == 5000); Step(1); }
void MoreMasters(void) { CHECK(sSteps == 1); sMasters++; }
void InitGraf(void *port) { CHECK(port == &qd.thePort); Step(2); }
void InitFonts(void) { Step(3); }
void FlushEvents(int which, int until)
{
    CHECK(which == (sBox ? mDownMask | keyDownMask : everyEvent) && !until);
    sFlushed++;
}
void InitWindows(void) { Step(4); }
void InitMenus(void) { Step(5); }
void TEInit(void) { Step(6); }
void InitDialogs(void *resume) { CHECK(!resume); Step(7); }
void InitCursor(void)
{
    if (!sBox) Step(8);
    else sArrow++;
}

void SetRect(Rect *r, short left, short top, short right, short bottom)
{
    r->left = left;
    r->top = top;
    r->right = right;
    r->bottom = bottom;
}

/* A box, its line, and what ends it: the third look finds a key. */
WindowPtr NewWindow(void *room, const Rect *r, ConstStr255Param title, Boolean seen,
                    short kind, WindowPtr behind, Boolean goAway, long about)
{
    /* #lizard forgives: the Toolbox wants eight parameters */
    CHECK(!room && title[0] == 0 && seen && kind == dBoxProc && behind == (WindowPtr)-1L);
    CHECK(!goAway && !about && r->left == 96 && r->right == 416 && r->bottom == 160);
    if (!sNoBox) sBox = &sBoxIs;
    return sBox;
}

void DisposeWindow(WindowPtr w) { CHECK(w == sBox && w != NULL); sBox = NULL; sBoxes++; }
void SetPort(WindowPtr w) { sPort = w; }
void SystemTask(void) { sWaited++; }

void TETextBox(const void *text, long length, const Rect *box, int just)
{
    CHECK(sPort == sBox && sBox && just == teFlushDefault && length < 39);
    CHECK(box->left == 12 && box->top == 12 && box->right == 308 && box->bottom == 52);
    memcpy(sSaid, text, (size_t)length);
}

Boolean GetNextEvent(int mask, EventRecord *e)
{
    CHECK(mask == (mDownMask | keyDownMask) && sSaid[0] && e != NULL);
    return sWaited == 2;
}

MenuHandle GetMenu(short id) { return GetMenuHandle(id); }

MenuHandle GetMenuHandle(short id)
{
    return id == 128 || id == 129 ? &sMenu[id - 128] : NULL;
}

void AppendResMenu(MenuHandle m, ResType type) { CHECK(type == 'DRVR'); m->items++; }
void InsertMenu(MenuHandle m, short before) { CHECK(before == 0); m->inserted++; }
void DrawMenuBar(void) { sDrawn++; }
void CheckItem(MenuHandle m, short item, Boolean on) { m->checked = (short)(on ? item : 0); }
void ExitToShell(void) { sLeft++; }

OSErr Gestalt(OSType what, long *answer)
{
    CHECK(what == gestaltProcessorType);
    *answer = sCpu;
    return (OSErr)(sCpu ? noErr : -1);
}

StringHandle GetString(short id)
{
    static const char *s;

    CHECK(id == -16096 || id == -16413);
    s = id == -16096 ? sOwner : sMachine;
    return s ? (StringHandle)&s : NULL;
}

/* ---- */

static void Start(void)
{
    static const short kMenus[3] = { 128, 129, 0 }, kMissing[3] = { 128, 131, 0 };

    CHECK(GkApp_Start(5000, kMenus));
    CHECK(sSteps == 8 && sDrawn == 1 && GkMac_Apple() == 128);
    CHECK(sMasters == 4 && sFlushed == 1);
    CHECK(sMenu[0].items == 1 && sMenu[1].items == 0);
    CHECK(sMenu[0].inserted == 1 && sMenu[1].inserted == 1);
    sSteps = 0;
    CHECK(!GkApp_Start(5000, kMissing));
    sSteps = 0;
    CHECK(GkApp_Start(5000, NULL) && sDrawn == 1);
    GkApp_Check(129, 3, 2);
    CHECK(sMenu[1].checked == 3);
    GkApp_Check(129, 3, 0);
    CHECK(sMenu[1].checked == 0);
    GkApp_Check(140, 3, 1);
}

static void Speed(void)
{
#ifdef OLD_MAC
    CHECK(GkApp_Speed() == GK_68000);   /* no Gestalt at all */
    sCpu = 1;
    CHECK(GkApp_Speed() == GK_68000);
    sCpu = 2;
    CHECK(GkApp_Speed() == GK_68K);
#else
    CHECK(GkApp_Speed() == GK_FAST);
#endif
}

static void Owner(void)
{
    char name[12];

    CHECK(GkApp_Owner(name, 12, 126) == 0 && name[0] == 0);
    sMachine = "\006Attic ";
    CHECK(GkApp_Owner(name, 12, 126) == 5 && !strcmp(name, "Attic"));
    sOwner = "\002  ";
    CHECK(GkApp_Owner(name, 12, 126) == 5 && !strcmp(name, "Attic"));
    sOwner = "\016Annabel Lee xx";
    CHECK(GkApp_Owner(name, 12, 126) == 11 && !strcmp(name, "Annabel Lee"));
}

TESTS(Mac_App)
{
    Start();
    Speed();
    Owner();
    sFlushed = 0;
    GkApp_Say("No room");
    CHECK(!strcmp(sSaid, "No room") && sWaited == 2 && sBoxes == 1 && sFlushed == 1 && sArrow == 1);
    sNoBox = 1;
    GkApp_Say("");
    CHECK(sWaited == 2 && sBoxes == 1);
    GkApp_End();
    CHECK(sLeft == 1);
}
