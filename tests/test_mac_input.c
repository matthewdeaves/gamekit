/* test_mac_input.c -- What the Mac's events become, and how seldom the system
 * is asked for them in play. */
#include <string.h>
#include "events.h"
#include "gk_mac.h"
#include "gk_screen.h"
#include "gk_time.h"
#include "toolbox.h"

struct Menu { short id; };

#define APPLE 128
#define LEFT 10                 /* of the picture on the screen */
#define TOP 30

static struct Window sOurs, sTheirs;
static WindowPtr sOpen = &sOurs, sFront = &sOurs, sHit;
static EventRecord sQueue[20];
static short sWaiting, sTaken;  /* in sQueue */
static int sAsked, sUpdates, sOpened, sDeskClicks, sCovered, sDirect, sAway;
static int sLooked;             /* for what covers the picture */
static int sDown[2];            /* keys that are held, besides Left; 0: none */
static int sBars, sBusy;        /* how often the menu bar was thought of */
static struct Window sTheirs;   /* a desk accessory's */
static WindowPtr sPort = &sOurs;
static int sLit, sPorts, sShown, sBegun, sEnded;
static int sRound;              /* the queue ends where it began */
static UInt32 sSlept;
static unsigned long sNow = 1000;
static Point sMouse;
static Boolean sButton;
static short sPart;
static long sChoice;

/* ---- The rest of the platform ---- */

unsigned long GkTime_Ticks(void) { return sNow; }
WindowPtr GkMac_Window(void) { return sOpen; }
int GkMac_Desk(short menu, short item) { return menu == APPLE && item > 2; }
void GkMac_Bar(int busy) { sBars++; sBusy = busy; }
void GkMac_Exposed(void) { CHECK(sBegun == sEnded + 1); sUpdates++; }
void GkMac_Suspend(int away) { sAway = away; }
void GkMac_ToPicture(Point *p) { CHECK(sOpen); p->h -= LEFT; p->v -= TOP; }
void GkMac_Mouse(Point *p) { *p = sMouse; GkMac_ToPicture(p); }
int GkScreen_Direct(void) { return sDirect; }
int GkScreen_Covered(void) { sLooked++; return sCovered; }
void GkScreen_Pointer(int show) { CHECK(show); sShown++; }

/* ---- The Toolbox ---- */

QHdr *GetEvQHdr(void)
{
    static EvQEl list[20];
    static QHdr head;
    short i, n = 0;

    for (i = sTaken; i < sWaiting; i++, n++) {
        list[n].evtQWhat = sQueue[i].what;
        list[n].qLink = i + 1 < sWaiting ? &list[n + 1] : NULL;
    }
    if (n && sRound) list[n - 1].qLink = list;
    head.qHead = n ? list : NULL;
    return &head;
}

Boolean WaitNextEvent(int mask, EventRecord *e, UInt32 sleep, void *region)
{
    CHECK(region == NULL);
    sAsked++;
    sSlept += sleep;
    while (sTaken < sWaiting) {
        *e = sQueue[sTaken++];
        if (mask >> e->what & 1) return true;
    }
    return false;
}

void GetKeys(KeyMap map)
{
    unsigned char *k = (unsigned char *)map;
    int i;

    memset(map, 0, 16);
    k[GK_CODE_LEFT >> 3] |= 1 << (GK_CODE_LEFT & 7);
    for (i = 0; i < 2; i++) if (sDown[i]) k[sDown[i] >> 3] |= 1 << (sDown[i] & 7);
}
Boolean Button(void) { return sButton; }
void SetPort(GrafPtr w) { CHECK(w == &sOurs); sPort = w; sPorts++; }
void GetPort(GrafPtr *w) { *w = sPort; }
short FindWindow(Point p, WindowPtr *w) { (void)p; *w = sHit; return sPart; }
WindowPtr FrontWindow(void) { return sFront; }
void SelectWindow(WindowPtr w) { sFront = w; }
void SystemClick(const EventRecord *e, WindowPtr w) { (void)e; (void)w; sDeskClicks++; }
void BeginUpdate(WindowPtr w) { (void)w; sBegun++; }
void EndUpdate(WindowPtr w) { (void)w; sEnded++; }
long MenuSelect(Point p) { (void)p; return sChoice; }
long MenuKey(char c) { return c == 'q' ? (129L << 16 | 5) : 0; }
void HiliteMenu(short id) { CHECK(id == 0); sLit++; }
MenuHandle GetMenuHandle(short id) { static struct Menu m; m.id = id; return &m; }
void GetMenuItemText(MenuHandle m, short item, Str255 name)
{
    CHECK(m->id == APPLE);
    name[0] = 1;
    name[1] = (unsigned char)item;
}
short OpenDeskAcc(ConstStr255Param name) { sOpened = name[1]; sPort = &sTheirs; return 0; }

/* ---- */

static void Post(short what, unsigned long message, unsigned short modifiers)
{
    EventRecord *e = &sQueue[sWaiting++];

    e->what = what;
    e->message = message;
    e->modifiers = modifiers;
    e->when = 777;
    e->where.h = 110;
    e->where.v = 80;
}

/* One event for the game, and then none: into *e. */
static int One(GkEvent *e, int flags)
{
    GkEvent more;
    int got = Take_One(e, flags);

    if (got && Take_One(&more, flags)) got = 0;
    sWaiting = sTaken = 0;
    return got;
}

static int Key(GkEvent *e, int key, int code, unsigned short modifiers)
{
    Post(keyDown, (unsigned long)(code << 8 | key), modifiers);
    return One(e, 0) && e->what == GK_KEY && e->code == code;
}

static void Keys(void)
{
    GkEvent e;

    CHECK(Key(&e, 'a', 0, 0) && e.key == 'a' && e.held == 0 && e.when == 777 && !e.again);
    CHECK(Key(&e, 'A', 0, shiftKey) && e.held == GK_SHIFT);
    CHECK(Key(&e, 0x1C, 0x7B, 0) && e.key == GK_LEFT && e.code == GK_CODE_LEFT);
    CHECK(Key(&e, '`', 50, 0) && e.key == GK_ESC);
}

/* Option changes what a digit types, not which it is. */
static void Digits_And_Held(void)
{
    GkEvent e;
    int i;

    for (i = 0; i < 10; i++)
        CHECK(Key(&e, 0xC1, kCodeOf[26 + i], optionKey) && e.key == '0' + i);
    CHECK(Key(&e, 0xC1, 18, optionKey) && e.key == '1' && e.held == GK_OPTION);
    CHECK(Key(&e, 0x1F, 25, controlKey) && e.key == '9' && e.held == GK_OPTION);
    CHECK(Key(&e, 0xBC, 29, optionKey) && e.key == '0');
    CHECK(Key(&e, 0xC1, 18, 0) && e.key == 0xC1);
    Post(autoKey, 'x', 0);
    CHECK(One(&e, 0) && e.again && e.key == 'x');
    Post(autoKey, 'x', 0);
    CHECK(!One(&e, GK_BUSY));
}

static void Menus(void)
{
    GkEvent e;

    Post(keyDown, 'q', cmdKey);
    CHECK(One(&e, 0) && e.what == GK_MENU && e.menu == 129 && e.item == 5);
    Post(autoKey, 'q', cmdKey);
    CHECK(!One(&e, 0));
    Post(keyDown, 'z', cmdKey);
    CHECK(!One(&e, 0));
    CHECK(sLit == 2);
}

/* The Apple menu's first two items are the game's. */
static void Apple_Menu(void)
{
    GkEvent e;

    sPart = inMenuBar;
    sChoice = (long)APPLE << 16 | 1;
    Post(mouseDown, 0, 0);
    CHECK(One(&e, 0) && e.what == GK_MENU && e.menu == APPLE && e.item == 1);
    sChoice = (long)APPLE << 16 | 2;
    Post(mouseDown, 0, 0);
    CHECK(One(&e, 0) && e.menu == APPLE && e.item == 2 && !sOpened);    /* the game's too */
    sChoice = (long)APPLE << 16 | 4;
    Post(mouseDown, 0, 0);
    CHECK(!One(&e, 0) && sOpened == 4 && sPort == &sOurs);
    sChoice = 129L << 16 | 4;
    Post(mouseDown, 0, 0);
    CHECK(One(&e, 0) && e.menu == 129 && e.item == 4);
    CHECK(sLit == 6 && sPorts == 1 && sShown == 4);     /* a pointer to choose with */
}

static void Menu_Bar(void)
{
    GkEvent e;

    sBars = 0;
    CHECK(!One(&e, 0) && sBars == 1 && !sBusy);
    CHECK(!One(&e, GK_BUSY) && sBars == 2 && sBusy);
}

static void Mouse(void)
{
    GkEvent e;

    sPart = inContent;
    sHit = &sOurs;
    sMouse.h = 110;
    sMouse.v = 80;
    CHECK(Take_One(&e, GK_MOUSE) && e.what == GK_MOVE && e.x == 100 && e.y == 50);
    CHECK(e.when == sNow && e.held == 0);
    sLooked = 0;
    CHECK(!Take_One(&e, GK_MOUSE) && sLooked == 0);     /* it stands still */
    sButton = true;
    Post(mouseDown, 0, shiftKey);
    CHECK(One(&e, GK_BUSY | GK_MOUSE) && e.what == GK_PRESS);
    CHECK(e.x == 100 && e.y == 50 && e.held == GK_SHIFT);
    CHECK(!One(&e, GK_BUSY | GK_MOUSE) && sLooked == 0);
}

/* It moves with the button and a key held, which are looked at then only. */
static void Dragged(void)
{
    GkEvent e;

    sMouse.h = 111;
    sDown[0] = 0x38;
    CHECK(One(&e, GK_BUSY | GK_MOUSE) && e.what == GK_MOVE && e.x == 101);
    CHECK(e.held == GK_SHIFT && sLooked == 1);
    sMouse.v = 81;
    sDown[0] = 0x3A;
    CHECK(One(&e, GK_BUSY | GK_MOUSE) && e.y == 51 && e.held == GK_OPTION);
}

/* The button goes up while the picture is covered, and is told of later. */
static void Released(void)
{
    GkEvent e;

    sButton = false;
    sCovered = 1;
    CHECK(!One(&e, GK_BUSY | GK_MOUSE));
    sCovered = 0;
    CHECK(!One(&e, GK_BUSY));
    sDown[0] = 0x3B;
    sDown[1] = 0x38;
    CHECK(One(&e, GK_BUSY | GK_MOUSE) && e.what == GK_RELEASE && e.x == 101);
    CHECK(e.held == (GK_SHIFT | GK_OPTION) && e.when == sNow);
    sDown[0] = sDown[1] = 0;
    CHECK(!One(&e, GK_BUSY | GK_MOUSE));
}

static void Clicks_Elsewhere(void)
{
    GkEvent e;

    sFront = &sTheirs;                  /* the first click only brings us back */
    Post(mouseDown, 0, 0);
    CHECK(!One(&e, 0) && sFront == &sOurs);
    sPart = inSysWindow;
    Post(mouseDown, 0, 0);
    CHECK(!One(&e, 0) && sDeskClicks == 1);
    sPart = inDesk;
    Post(mouseDown, 0, 0);
    CHECK(!One(&e, 0));
}

/* gk_screen is closed: there is no picture for a click to be in. */
static void No_Picture(void)
{
    GkEvent e;

    sPart = inContent;
    sHit = sFront = &sTheirs;           /* a dialog of the game */
    Post(mouseDown, 0, 0);
    CHECK(!One(&e, 0));
    sOpen = NULL;
    sMouse.h++;
    CHECK(!One(&e, GK_MOUSE));
    sOpen = sFront = &sOurs;
    CHECK(One(&e, GK_MOUSE) && e.what == GK_MOVE);
}

static void Windows_And_Programs(void)
{
    GkEvent e;

    Post(updateEvt, (unsigned long)&sOurs, 0);
    CHECK(!One(&e, 0) && sUpdates == 1);
    sDirect = 1;
    Post(updateEvt, (unsigned long)&sOurs, 0);
    CHECK(One(&e, 0) && e.what == GK_REDRAW && sUpdates == 2);
    Post(updateEvt, (unsigned long)&sTheirs, 0);
    CHECK(!One(&e, 0) && sUpdates == 2 && sBegun == 3 && sEnded == 3);
    Post(osEvt, 1UL << 24, 0);
    CHECK(One(&e, 0) && e.what == GK_AWAY && sAway);
    Post(osEvt, 1UL << 24 | resumeFlag, 0);
    CHECK(One(&e, 0) && e.what == GK_BACK && !sAway);
    Post(osEvt, 0xFAUL << 24, 0);
    CHECK(!One(&e, 0));
}

/* In play the system is asked twice a second, or when a key waits; and one
 * pass takes no more than eight events. */
static void Seldom(void)
{
    GkEvent e;
    int i, n;

    sSlept = 0;
    CHECK(!GkInput_Next(&e, 0) && sSlept == 1);
    sAsked = 0;
    for (i = 0; i < 29; i++, sNow++) CHECK(!GkInput_Next(&e, GK_BUSY));
    CHECK(sAsked == 0);
    sNow++;
    CHECK(!GkInput_Next(&e, GK_BUSY) && sAsked == 1);
    Post(updateEvt, 0, 0);
    CHECK(!GkInput_Next(&e, GK_BUSY) && sAsked == 1);
    sRound = 1;                         /* a queue in disorder has an end too */
    CHECK(!GkInput_Next(&e, GK_BUSY) && sAsked == 1);
    sRound = 0;
    Post(keyDown, 'k', 0);
    CHECK(GkInput_Next(&e, GK_BUSY) && e.key == 'k');
    while (GkInput_Next(&e, GK_BUSY)) {}
    sWaiting = sTaken = 0;
    for (i = 0; i < 12; i++) Post(keyDown, 'k', 0);
    for (n = 0; GkInput_Next(&e, GK_BUSY); n++) {}
    CHECK(n == 8);
    for (n = 0; GkInput_Next(&e, GK_BUSY); n++) {}
    CHECK(n == 4 && sSlept == 1);
}

TESTS(Mac_Input)
{
    GkKeys keys;

    Keys();
    Digits_And_Held();
    Menus();
    Apple_Menu();
    Menu_Bar();
    Mouse();
    Dragged();
    Released();
    Clicks_Elsewhere();
    No_Picture();
    Windows_And_Programs();
    Seldom();
    GkInput_Keys(keys);
    CHECK(GK_IS_DOWN(keys, GK_CODE_LEFT) && !GK_IS_DOWN(keys, GK_CODE_RIGHT));
}
