/* test_mac_app.c -- Starting up on a Mac, and whose it is. OLD_MAC: a 68k. */
#include <string.h>
#include "check.h"
#include "gk_app.h"
#include "gk_mac.h"
#include "gk_screen.h"
#include "toolbox.h"

struct Menu { short id, items, inserted, checked; };

__typeof__(qd) qd;

static struct Menu sMenu[3] = { { 128, 3, 0, 0 }, { 129, 0, 0, 0 }, { 130, 6, 0, 0 } };
static int sSteps, sDrawn, sLeft, sMasters, sFlushed, sArrow;
static long sCpu;
static struct Window sBoxIs, sGame, sManager;
static WindowPtr sBox, sPort;
static int sShown = 1;          /* the pointer */
static int sNoBox, sWaited, sWorked, sBoxes, sMoved, sSeen, sNoText, sTexts;
static short sHigh;             /* of the text in the box */
static char sSaid[40];
static const char *sOwner, *sMachine;   /* Pascal strings */
static int sUnloaded;                   /* there, but no room to load it */

/* ---- In the order in which they must come ---- */

static void Step(int n) { CHECK(sSteps == n - 1); sSteps = n; }

static char sMemory[9000], *sLimit = sMemory + 5000;     /* the stack: from its end down to here */

Ptr  GetApplLimit(void) { return sLimit; }
void SetApplLimit(void *limit) { CHECK(sSteps == 0); sLimit = (char *)limit; }
Ptr  LMGetCurStackBase(void) { return sMemory + sizeof(sMemory); }
void MaxApplZone(void) { Step(1); }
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
    Step(8);
}
void SetCursor(const Cursor *c) { CHECK(c == &qd.arrow && sBox && sShown); sArrow++; }

int GkScreen_Pointer(int show)
{
    const int was = sShown;

    sShown = show;
    return was;
}

/* ---- Edit, and the desk accessories ---- */

static int sFront, sEdits, sOpened;     /* sFront: a desk accessory is */

Boolean SystemEdit(short what) { CHECK(what >= 0 && what < 6); sEdits += sFront; return (Boolean)sFront; }
void GetMenuItemText(MenuHandle m, short item, Str255 name)
{
    CHECK(m == &sMenu[0]);
    name[0] = 1;
    name[1] = (unsigned char)item;
}
short OpenDeskAcc(ConstStr255Param name) { sOpened = name[1]; sPort = NULL; return 0; }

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
    CHECK(!room && title[0] == 0 && !seen && kind == dBoxProc && behind == (WindowPtr)-1L);
    CHECK(!goAway && !about && r->right - r->left == 320);
    if (!sNoBox) sBox = &sBoxIs;
    return sBox;
}

/* The port must not be a window that is gone. */
void DisposeWindow(WindowPtr w)
{
    CHECK(w == sBox && w != NULL && sPort != w && sPort != NULL);
    sBox = NULL;
    sMoved = sSeen = 0;
    sBoxes++;
}
void SetPort(GrafPtr w) { sPort = w; }
void GetPort(GrafPtr *w) { *w = sPort; }
void GetWMgrPort(GrafPtr *w) { *w = &sManager; }
void ShowWindow(WindowPtr w) { CHECK(w == sBox && sMoved); sSeen = 1; }
void SizeWindow(WindowPtr w, short wide, short high, Boolean update)
{
    CHECK(w == sBox && !sSeen && !update && wide == 320);
    sHigh = (short)(high - 24);
}
void MoveWindow(WindowPtr w, short left, short top, Boolean front)
{
    CHECK(w == sBox && !front && left == 96 && top == (342 - sHigh) / 2 - 12);
    sMoved = 1;
}

/* 39 letters a line, of 16 pixels */
TEHandle TENew(const Rect *to, const Rect *seen)
{
    static __typeof__(**(TEHandle)0) text, *at = &text;

    CHECK(sPort == sBox && to->right - to->left == 296 && seen == to);
    if (sNoText) return NULL;
    sTexts++;
    text.nLines = 0;
    text.lineHeight = 16;
    return &at;
}
void TESetText(const void *text, long length, TEHandle to)
{
    CHECK(text != NULL);
    (**to).nLines = (short)((length + 38) / 39);
}
void TEDispose(TEHandle t) { CHECK(t != NULL); sTexts--; }
void SystemTask(void) { sWaited++; }
void GkMac_Work(void) { CHECK(sSeen && sSaid[0]); sWorked++; }

void TETextBox(const void *text, long length, const Rect *box, int just)
{
    CHECK(sPort == sBox && sBox && sSeen && just == teFlushDefault);
    CHECK(length == (long)strlen((const char *)text));
    CHECK(box->left == 12 && box->top == 12 && box->right == 308 && box->bottom == 12 + sHigh);
    strncpy(sSaid, (const char *)text, length < 39 ? (size_t)length : 39);
}

/* What ends the box, and how often it was taken */
static EventRecord sEnd;
static short sPart = inContent;
static int sTaken;

Boolean EventAvail(int mask, EventRecord *e)
{
    CHECK(mask == (mDownMask | keyDownMask) && sSaid[0]);
    *e = sEnd;
    return sWaited == 2;
}
Boolean GetNextEvent(int mask, EventRecord *e)
{
    CHECK(mask == (mDownMask | keyDownMask) && e != NULL && sSeen);
    sTaken++;
    return true;
}
short FindWindow(Point p, WindowPtr *w)
{
    CHECK(p.h == sEnd.where.h && w != NULL && sEnd.what == mouseDown);
    return sPart;
}

MenuHandle GetMenu(short id) { return GetMenuHandle(id); }

MenuHandle GetMenuHandle(short id)
{
    return id >= 128 && id <= 130 ? &sMenu[id - 128] : NULL;
}

void AppendResMenu(MenuHandle m, ResType type) { CHECK(type == 'DRVR'); m->items++; }
short CountMenuItems(MenuHandle m) { return m->items; }
void InsertMenu(MenuHandle m, short before) { CHECK(before == 0); m->inserted++; }
void DrawMenuBar(void) { sDrawn++; }
void CheckItem(MenuHandle m, short item, Boolean on) { m->checked = (short)(on ? item : 0); }
void ExitToShell(void) { sLeft++; }

#define GESTALT(what) ((what) == gestaltProcessorType ? sCpu : 0L)
#include "trap_table.h"

StringHandle GetString(short id)
{
    static const char *s;

    CHECK(id == -16096 || id == -16413);
    s = id == -16096 ? sOwner : sMachine;
    if (sUnloaded) s = NULL;
    return s || sUnloaded ? (StringHandle)&s : NULL;
}

/* ---- */

static void Start(void)
{
    static const short kMenus[4] = { 128, 129, 130, 0 }, kMissing[3] = { 128, 131, 0 };

    CHECK(GkApp_Start(5000, kMenus));
    CHECK(sSteps == 8 && sDrawn == 1);
    CHECK(sLimit == sMemory + sizeof(sMemory) - 5000);
    CHECK(sMasters == 4 && sFlushed == 1);
    CHECK(sMenu[0].items == 4 && sMenu[1].items == 0);
    CHECK(sMenu[0].inserted == 1 && sMenu[1].inserted == 1);
    sSteps = 0;
    sWaited = 0;
    CHECK(!GkApp_Start(5000, kMissing) && sBoxes == 1 && strstr(sSaid, "menu"));
    sWaited = sBoxes = sSteps = sArrow = 0;
    sPort = NULL;
    memset(sSaid, 0, sizeof(sSaid));
    CHECK(GkApp_Start(3000, NULL) && sDrawn == 1);
    CHECK(sLimit == sMemory + sizeof(sMemory) - 5000);  /* never less than it had */
    GkApp_Check(129, 3, 2);
    CHECK(sMenu[1].checked == 3);
    GkApp_Check(129, 3, 0);
    CHECK(sMenu[1].checked == 0);
    GkApp_Check(140, 3, 1);
}

/* What is not the game's: a desk accessory, and Edit while one is in front */
static void Systems(void)
{
    static const short kTwo[3] = { 128, 129, 0 }, kThree[4] = { 128, 129, 130, 0 };

    sSteps = 0;
    sMenu[0].items = 3;
    CHECK(GkApp_Start(5000, kThree));
    sPort = &sGame;
    CHECK(!GkMac_System(128, 1) && !GkMac_System(128, 3) && !GkMac_System(129, 4) && !sOpened);
    CHECK(GkMac_System(128, 4) && sOpened == 4 && sPort == &sGame);
    CHECK(!GkMac_System(130, 3));               /* then Edit is the game's */
    sFront = 1;
    CHECK(GkMac_System(130, 1) && GkMac_System(130, 6) && sEdits == 2);
    CHECK(!GkMac_System(130, 7) && !GkMac_System(129, 1));
    sSteps = 0;
    CHECK(GkApp_Start(5000, kTwo) && !GkMac_System(130, 1));
    sFront = 0;
}

static void Speed(void)
{
#ifdef OLD_MAC
    CHECK(GkApp_Speed() == GK_68000);   /* no Gestalt at all */
    sCpu = 1;
    CHECK(GkApp_Speed() == GK_68000);
    sCpu = 2;
    CHECK(GkApp_Speed() == GK_68K);
    sNoGestalt = 1;
    CHECK(GkApp_Speed() == GK_68000);   /* nor is it asked */
    sNoGestalt = 0;
#else
    CHECK(GkApp_Speed() == GK_FAST);
#endif
}

static void Owner(void)
{
    char name[12];

    name[0] = 'x';
    CHECK(GkApp_Owner(name, 12, 126) == 0 && name[0] == 0);
    sMachine = "\006Attic ";
    CHECK(GkApp_Owner(name, 12, 126) == 5 && !strcmp(name, "Attic"));
    sOwner = "\002  ";
    CHECK(GkApp_Owner(name, 12, 126) == 5 && !strcmp(name, "Attic"));
    sOwner = "\016Annabel Lee xx";
    CHECK(GkApp_Owner(name, 12, 126) == 11 && !strcmp(name, "Annabel Lee"));
    sUnloaded = 1;
    CHECK(GkApp_Owner(name, 12, 126) == 0 && name[0] == 0);
    sUnloaded = 0;
}

/* Whether the box took what ended it */
static int Took(short what, short modifiers, short part)
{
    sEnd.what = what;
    sEnd.modifiers = modifiers;
    sPart = part;
    sWaited = sTaken = 0;
    GkApp_Say("No room");
    return sTaken;
}

static void Left_For_A_Menu(void)
{
    CHECK(Took(keyDown, 0, inMenuBar) == 1 && Took(keyDown, cmdKey, inContent) == 0);
    CHECK(Took(mouseDown, cmdKey, inContent) == 1 && Took(mouseDown, 0, inMenuBar) == 0);
}

static void Say(void)
{
    sFlushed = sWorked = 0;
    GkApp_Say("No room");
    CHECK(!strcmp(sSaid, "No room") && sWaited == 2 && sBoxes == 1 && sFlushed == 1 && sArrow == 1);
    CHECK(sHigh == 16 && sPort == &sManager && sShown); /* there was none */
    CHECK(sWorked == 2);                /* the network went on in each pass */
    sShown = 0;                                         /* a game without the mouse */
    sPort = &sGame;
    sWaited = 0;
    GkApp_Say("A text of five lines at 39 letters each, so that nobody has to guess what it "
              "says in the end: how a game gets more memory, which is the one thing a player "
              "can do about it.");
    CHECK(sHigh == 5 * 16 && sPort == &sGame && sBoxes == 2 && !sTexts && !sShown);
    sNoText = 1;
    sWaited = 0;
    GkApp_Say("No room");
    CHECK(sHigh == 32 && sBoxes == 3 && !sTexts);
    sNoBox = 1;
    GkApp_Say("");
    CHECK(sWaited == 2 && sBoxes == 3 && sPort == &sGame);
}

TESTS(Mac_App)
{
    sEnd.what = keyDown;
    qd.screenBits.bounds.right = 512;
    qd.screenBits.bounds.bottom = 342;
    Start();
    Speed();
    Owner();
    Say();
    sNoBox = sNoText = 0;
    Left_For_A_Menu();
    Systems();
    GkApp_End();
    CHECK(sLeft == 1);
}
