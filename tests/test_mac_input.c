/* test_mac_input.c -- What the Mac's events become, and when the system
 * is asked for them in play. */
#include <string.h>
#include "events.h"
#include "gk_mac.h"
#include "gk_screen.h"
#include "gk_time.h"
#include "toolbox.h"

#define APPLE 128
#define LEFT 10                 /* of the picture on the screen */
#define TOP 30

static struct Region sLost, *sLostAt = &sLost;  /* of the picture */
static struct Window sOurs = { { 0, 0, { 0, 0, 0, 0 } }, { 0, 0, 0, 0 }, 0, 0, &sLostAt }, sTheirs;
static WindowPtr sOpen = &sOurs, sFront = &sOurs, sHit;
static EventRecord sQueue[20];
static short sWaiting, sTaken;  /* in sQueue */
static int sAsked, sUpdates, sOpened, sDeskClicks, sCovered, sDirect, sAway;
static int sLooked;             /* for what covers the picture */
static int sDown[2];            /* keys that are held, besides Left; 0: none */
static int sBars, sBusy;        /* how often the menu bar was thought of */
static struct Window sTheirs;   /* a desk accessory's */
static int sLit, sShown, sBegun, sEnded;
static int sRound;              /* the queue ends where it began */
static UInt32 sSlept;
static unsigned long sNow = 1000;
static Point sMouse;
static Boolean sButton;
static short sPart;
static long sChoice;
static struct Window sMenus;
static GrafPtr sPort = &sOurs;
static MenuHookUPP sHook, sDrag;
static void (*sUndo)(void);
static int sUpps, sWorked, sMended;
static long sA5 = 1;            /* the program's own; a desk accessory may have another */

/* ---- The rest of the platform ---- */

unsigned long GkTime_Ticks(void) { return sNow; }
WindowPtr GkMac_Window(void) { return sOpen; }
int GkMac_System(short menu, short item) { return menu == APPLE && item > 2 ? ++sOpened : 0; }
void GkMac_Bar(int busy) { sBars++; sBusy = busy; }
int GkMac_Exposed(void) { CHECK(sBegun == sEnded + 1); sUpdates++; return sDirect; }
void GkMac_Mend(void) { CHECK(sBegun == sEnded); sMended++; }
void GkMac_Suspend(int away) { sAway = away; }
void GkMac_ToPicture(Point *p) { CHECK(sOpen); p->h -= LEFT; p->v -= TOP; }
void GkMac_Mouse(Point *p) { *p = sMouse; GkMac_ToPicture(p); }
int GkScreen_Covered(void) { sLooked++; return sCovered; }
int GkScreen_Pointer(int show) { CHECK(show); sShown++; return 1; }

/* ---- The Toolbox ---- */

QHdr *GetEvQHdr(void)
{
    static EvQEl list[20];
    static QHdr head;
    short i, n = 0;

    for (i = sTaken; i < sWaiting; i++, n++) {
        list[n].evtQWhat = sQueue[i].what;
        list[n].evtQWhere = sQueue[i].where;
        list[n].evtQModifiers = sQueue[i].modifiers;
        list[n].qLink = i + 1 < sWaiting ? &list[n + 1] : NULL;
    }
    if (n && sRound) list[n - 1].qLink = list;
    head.qHead = n ? list : NULL;
    return &head;
}

/* The first of this kind, and the others stay. */
Boolean GetOSEvent(int mask, EventRecord *e)
{
    short i;

    for (i = sTaken; i < sWaiting; i++)
        if (mask >> sQueue[i].what & 1) {
            *e = sQueue[i];
            for (; i > sTaken; i--) sQueue[i] = sQueue[i - 1];
            sTaken++;
            return true;
        }
    return false;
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

    CHECK(((unsigned long)map & 1) == 0);       /* a 68000 stops at an odd address */
    memset(map, 0, 16);
    k[GK_CODE_LEFT >> 3] |= 1 << (GK_CODE_LEFT & 7);
    for (i = 0; i < 2; i++) if (sDown[i]) k[sDown[i] >> 3] |= 1 << (sDown[i] & 7);
}
Boolean Button(void) { return sButton; }
short FindWindow(Point p, WindowPtr *w) { (void)p; *w = sHit; return sPart; }
WindowPtr FrontWindow(void) { return sFront; }
void SelectWindow(WindowPtr w) { sFront = w; }
void SystemClick(const EventRecord *e, WindowPtr w) { (void)e; (void)w; sDeskClicks++; }
void BeginUpdate(WindowPtr w) { (void)w; sBegun++; }
void EndUpdate(WindowPtr w) { (void)w; sEnded++; sLost.rgnBBox.bottom = 0; }

Boolean CheckUpdate(EventRecord *e)
{
    memset(e, 0, sizeof(*e));
    e->what = updateEvt;
    e->message = (unsigned long)&sOurs;
    return sLost.rgnBBox.bottom != 0;
}

/* A port of the Menu Manager's; the hook is asked while the button is down */
long MenuSelect(Point p)
{
    (void)p;
    sPort = &sMenus;
    if (sHook) sHook(), sHook();
    CHECK(sPort == &sMenus);
    return sChoice;
}
void GetPort(GrafPtr *p) { CHECK(sA5 == 1); *p = sPort; }
long SetCurrentA5(void) { return SetA5(1); }
long SetA5(long a5)
{
    const long was = sA5;

    sA5 = a5;
    return was;
}
void SetPort(GrafPtr p) { CHECK(sA5 == 1); sPort = p; }
MenuHookUPP NewMenuHookUPP(MenuHookUPP p) { sUpps++; return p; }
DragGrayRgnUPP NewDragGrayRgnUPP(DragGrayRgnUPP p) { sUpps++; return p; }
MenuHookUPP LMGetMenuHook(void) { return sHook; }
DragGrayRgnUPP LMGetDragHook(void) { return sDrag; }
void LMSetMenuHook(MenuHookUPP p) { sHook = p; }
void LMSetDragHook(DragGrayRgnUPP p) { sDrag = p; }
void GkLeave_Do(void (*undo)(void)) { CHECK(!sUndo || sUndo == undo); sUndo = undo; }
void GkLeave_Forget(void (*undo)(void)) { if (sUndo == undo) sUndo = NULL; }
/* Item 5 of menu 129 is Quit, and has its key */
static struct Menu { short id; } sMenu;
MenuHandle GetMenuHandle(short id)
{
    sMenu.id = id;
    return &sMenu;
}
void GetItemCmd(MenuHandle m, short item, CharParameter *key)
{
    *key = (CharParameter)(m->id == 129 ? (item == 5 ? 'Q' : 'O') : 0);
}
long MenuKey(char c) { return c == 'q' ? (129L << 16 | 5) : 0; }
void HiliteMenu(short id) { CHECK(id == 0); sLit++; }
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

static void Work(void) { CHECK(sA5 == 1); sWorked++; sPort = &sOurs; }

/* While a menu is held the network goes on */
static void Meanwhile(void)
{
    GkEvent e;

    sPart = inMenuBar;
    sChoice = 0;
    GkInput_Meanwhile(Work);
    GkInput_Meanwhile(Work);
    CHECK(sUpps == 2 && sHook && sDrag == sHook && sUndo);
    Post(mouseDown, 0, 0);
    CHECK(!One(&e, 0) && sWorked == 2);
    sUndo();                            /* the program ends */
    CHECK(!sHook && !sDrag);
    GkInput_Meanwhile(Work);
    sA5 = 2;
    sDrag();
    CHECK(sA5 == 2 && sWorked == 3);
    sA5 = 1;
    GkMac_Work();
    CHECK(sWorked == 4);
    GkInput_Meanwhile(0);
    GkMac_Work();
    CHECK(sWorked == 4);
    CHECK(!sHook && !sDrag && !sUndo && sUpps == 2);
}

static int Switch(unsigned long back)
{
    GkEvent e;

    Post(osEvt, 1UL << 24 | back, 0);
    return One(&e, 0) && e.what == (back ? GK_BACK : GK_AWAY);
}

static void Theirs(void) { }

/* The system has these two once, for all programs: in another's menu ours is not
 * called, and what another put there meanwhile is not touched. */
static void Meanwhile_Away(void)
{
    GkInput_Meanwhile(Work);
    CHECK(sHook && Switch(0) && !sHook && !sDrag);
    CHECK(Switch(resumeFlag) && sHook && sDrag == sHook);
    CHECK(Switch(0));
    sHook = sDrag = Theirs;
    GkInput_Meanwhile(Work);            /* set while away: when we are back */
    CHECK(sHook == Theirs && sDrag == Theirs);
    sUndo();                            /* it ends while away */
    CHECK(sHook == Theirs && sDrag == Theirs);
    sHook = sDrag = NULL;
    CHECK(Switch(resumeFlag) && sHook && sDrag);
    CHECK(Switch(0));
    GkInput_Meanwhile(0);
    CHECK(Switch(resumeFlag) && !sHook && !sDrag);
}

/* What was there before us comes back, what came after us stays. */
static void Others_Hooks(void)
{
    MenuHookUPP ours;

    sHook = sDrag = Theirs;
    GkInput_Meanwhile(Work);
    ours = sHook;
    CHECK(ours != Theirs && sDrag == ours);
    CHECK(Switch(0) && sHook == Theirs && sDrag == Theirs && Switch(resumeFlag));
    GkInput_Meanwhile(0);
    CHECK(sHook == Theirs && sDrag == Theirs);
    sHook = sDrag = NULL;
    GkInput_Meanwhile(Work);
    sHook = sDrag = Theirs;
    GkInput_Meanwhile(0);
    CHECK(sHook == Theirs && sDrag == Theirs);
    sHook = sDrag = ours;               /* he gave back what he found: it is no one's */
    GkInput_Meanwhile(Work);
    GkInput_Meanwhile(0);
    CHECK(sHook != ours && sDrag != ours);
    sHook = sDrag = NULL;
}

static void Keys(void)
{
    GkEvent e;

    CHECK(Key(&e, 'a', 0, 0) && e.key == 'a' && e.held == 0 && e.when == 777 && !e.again);
    CHECK(Key(&e, 'A', 0, shiftKey) && e.held == GK_SHIFT);
    CHECK(Key(&e, 0x1C, 0x7B, 0) && e.key == GK_LEFT && e.code == GK_CODE_LEFT);
    CHECK(Key(&e, '`', 50, 0) && e.key == GK_ESC);
}

/* The arrows of a Mac Plus are the arrows. */
static void Plus(void)
{
    static const struct { short key, theirs, code; } kArrow[4] = {
        { GK_LEFT, 0x46, GK_CODE_LEFT }, { GK_RIGHT, 0x42, GK_CODE_RIGHT },
        { GK_UP, 0x4D, GK_CODE_UP }, { GK_DOWN, 0x48, GK_CODE_DOWN }
    };
    GkKeys keys;
    GkEvent e;
    int i;

    for (i = 0; i < 4; i++) {
        Post(keyDown, (unsigned long)(kArrow[i].theirs << 8 | kArrow[i].key), 0);
        CHECK(One(&e, 0) && e.key == kArrow[i].key && e.code == kArrow[i].code);
        sDown[0] = kArrow[i].theirs;
        GkInput_Keys(keys);
        CHECK(GK_IS_DOWN(keys, kArrow[i].code));
        CHECK(GK_IS_DOWN(keys, GK_CODE_UP) == (kArrow[i].key == GK_UP));
    }
    sDown[0] = 0;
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
    CHECK(Key(&e, 0xC1, 18, 0) && !e.key);      /* typed so, it is no letter here */
    Post(autoKey, 'x', 0);
    CHECK(One(&e, 0) && e.again && e.key == 'x');
    Post(autoKey, 'x', 0);
    CHECK(!One(&e, GK_BUSY));
}

/* Home, End, Help, page up and down, the function keys, forward delete, an accent: a key,
 * and no letter; and all that gk_input.h names is itself. */
static void Any_Key(void)
{
    static const unsigned char kNone[] = { 0, 1, 2, 4, 5, 7, 10, 11, 12, 14, 16, 26, 127, 128, 0x8E, 255 };
    static const unsigned char kNamed[] = { GK_ENTER, GK_DELETE, GK_TAB, GK_RETURN, GK_ESC,
        GK_LEFT, GK_RIGHT, GK_UP, GK_DOWN, ' ', '~' };
    GkEvent e;
    unsigned i;

    for (i = 0; i < sizeof(kNone); i++) CHECK(Key(&e, kNone[i], 0x73, 0) && !e.key);
    for (i = 0; i < sizeof(kNamed); i++) CHECK(Key(&e, kNamed[i], 0x24, 0) && e.key == kNamed[i]);
}

static void Menus(void)
{
    GkEvent e;

    Post(keyDown, 'q', cmdKey);
    CHECK(One(&e, 0) && e.what == GK_QUIT && e.menu == 129 && e.item == 5);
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
    CHECK(!One(&e, 0) && sOpened == 1);
    sChoice = 129L << 16 | 4;
    Post(mouseDown, 0, 0);
    CHECK(One(&e, 0) && e.what == GK_MENU && e.menu == 129 && e.item == 4);
    CHECK(sLit == 6 && sShown == 4);     /* a pointer to choose with */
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

/* Down and up again before anybody looked: one release. None where only the press is
 * wanted, not later either. */
static void Quick(void)
{
    GkEvent e;

    Post(mouseDown, 0, 0);
    CHECK(Take_One(&e, GK_BUSY | GK_MOUSE) && e.what == GK_PRESS);
    CHECK(One(&e, GK_BUSY | GK_MOUSE) && e.what == GK_RELEASE);
    CHECK(!One(&e, GK_BUSY | GK_MOUSE));
    Post(mouseDown, 0, 0);
    CHECK(One(&e, GK_BUSY) && e.what == GK_PRESS);
    CHECK(!One(&e, GK_BUSY | GK_MOUSE));
}

static void Post_At(short what, int x, unsigned long when)
{
    Post(what, 0, 0);
    sQueue[sWaiting - 1].where.h = (short)(x + LEFT);
    sQueue[sWaiting - 1].when = when;
}

static int Told(int flags, int what, int x, unsigned long when)
{
    GkEvent e;

    return Take_One(&e, flags) && e.what == what && e.x == x && e.when == when && e.y == 80 - TOP;
}

/* Each release after its press, with the place and the time that it had, though the
 * hand went on. */
static void Each_Release(void)
{
    GkEvent e;
    int i;

    while (Take_One(&e, GK_BUSY | GK_MOUSE)) {}
    sWaiting = sTaken = 0;
    for (i = 0; i < 6; i++) {
        Post_At(mouseDown, 40 * i, 800UL + i);
        Post_At(mouseUp, 40 * i + 7, 850UL + i);
    }
    for (i = 0; i < 6; i++) {
        CHECK(Told(GK_BUSY | GK_MOUSE, GK_PRESS, 40 * i, 800UL + i));
        CHECK(Told(GK_BUSY | GK_MOUSE, GK_RELEASE, 40 * i + 7, 850UL + i));
        if (i == 3) CHECK(!Take_One(&e, GK_BUSY | GK_MOUSE));   /* a pass has eight */
    }
    CHECK(!One(&e, GK_BUSY | GK_MOUSE));
    Post_At(mouseDown, 40, 900);
    CHECK(Told(GK_BUSY | GK_MOUSE, GK_PRESS, 40, 900) && !Take_One(&e, GK_BUSY));
    Post_At(mouseUp, 41, 901);          /* asked for at the press, and not now: it is gone */
    CHECK(!One(&e, 0) && !One(&e, GK_MOUSE));
    Post_At(mouseUp, 41, 901);          /* of a press that the game never saw */
    CHECK(!One(&e, GK_MOUSE));
    /* one that comes in play is asked for at once, and not taken from the pointer */
    sButton = true;
    Post_At(mouseDown, 40, 902);
    CHECK(Told(GK_BUSY | GK_MOUSE, GK_PRESS, 40, 902) && !Take_One(&e, GK_BUSY | GK_MOUSE));
    sButton = false;
    Post_At(mouseUp, 44, 903);
    CHECK(Told(GK_BUSY | GK_MOUSE, GK_RELEASE, 44, 903) && !One(&e, GK_BUSY | GK_MOUSE));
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
    union { long even; struct { char pad; GkKeys odd; } at; } u;
    GkEvent e;
    GkKeys keys;

    Post(updateEvt, (unsigned long)&sOurs, 0);
    CHECK(!One(&e, 0) && sUpdates == 1);
    sDirect = 1;
    Post(updateEvt, (unsigned long)&sOurs, 0);
    CHECK(One(&e, 0) && e.what == GK_REDRAW && sUpdates == 2);
    Post(updateEvt, (unsigned long)&sTheirs, 0);
    CHECK(!One(&e, 0) && sUpdates == 2 && sBegun == 3 && sEnded == 3 && sMended == 2);
    Post(mouseUp, 0, 0);
    CHECK(!GkInput_Waits());            /* nobody waits for that one */
    Post(keyDown, 'x', 0);
    CHECK(GkInput_Waits());             /* behind it */
    sWaiting = sTaken = 0;
    Post(osEvt, 1UL << 24, 0);
    CHECK(One(&e, 0) && e.what == GK_AWAY && sAway);
    Post(keyDown, 'x', 0);
    CHECK(!GkInput_Waits());            /* nor is that */
    sWaiting = sTaken = 0;
    memset(keys, 0xFF, sizeof(keys));
    GkInput_Keys(keys);
    CHECK(!GK_IS_DOWN(keys, GK_CODE_LEFT));     /* that one is another program's */
    Post(osEvt, 1UL << 24 | resumeFlag, 0);
    CHECK(One(&e, 0) && e.what == GK_BACK && !sAway);
    sDown[0] = GK_CODE_SPACE;
    memset(&u, 0, sizeof(u));
    GkInput_Keys(u.at.odd);
    CHECK(GK_IS_DOWN(u.at.odd, GK_CODE_LEFT) && GK_IS_DOWN(u.at.odd, GK_CODE_SPACE));
    sDown[0] = 0;
    Post(osEvt, 0xFAUL << 24, 0);
    CHECK(!One(&e, 0));
}

/* So many passes in play; how often the system was asked */
static int Asked(int passes)
{
    GkEvent e;

    for (sAsked = 0; passes > 0; passes--, sNow++) CHECK(!GkInput_Next(&e, GK_BUSY));
    return sAsked;
}

/* In play no other program gets time: keys without Command, clicks in the picture and
 * releases come past the system. */
static void Alone(void)
{
    GkEvent e;

    (void)Asked(100);
    sSlept = 0;
    CHECK(Asked(2000) == 0);
    Post(updateEvt, 0, 0);              /* another program's, maybe */
    CHECK(Asked(5) == 0);
    sRound = 1;                         /* a queue in disorder has an end too */
    CHECK(Asked(1) == 0);
    sRound = sWaiting = sTaken = 0;
    Post(keyDown, 'k', shiftKey);
    CHECK(One(&e, GK_BUSY) && e.key == 'k' && e.held == GK_SHIFT && sAsked == 0);
    sPart = inContent;
    sHit = sFront = &sOurs;
    Post(mouseUp, 0, 0);                /* of no press: taken all the same, or they fill the queue */
    Post(mouseDown, 0, 0);
    Post(mouseUp, 0, 0);
    Post(keyDown, 'l', 0);
    CHECK(GkInput_Next(&e, GK_BUSY) && e.what == GK_PRESS);
    CHECK(GkInput_Next(&e, GK_BUSY) && e.key == 'l' && !GkInput_Next(&e, GK_BUSY));
    CHECK(sTaken == 4 && sAsked == 0 && sSlept == 0);
    sWaiting = sTaken = 0;
}

/* What is the system's or another program's goes through it, and for some passes after. */
static void Not_Ours(void)
{
    static const short kPart[3] = { inMenuBar, inDesk, inSysWindow };
    GkEvent e;
    int i;

    sChoice = 0;
    for (i = 0; i < 3; i++) {
        sPart = kPart[i];
        Post(mouseDown, 0, 0);
        CHECK(Asked(1) == 2 && sTaken == i + 1 && Asked(40) == 28);
    }
    sPart = inContent;
    sHit = &sTheirs;                    /* a dialog's */
    Post(mouseDown, 0, 0);
    CHECK(Asked(1) == 2 && Asked(40) == 28);
    sHit = &sOurs;
    sFront = &sTheirs;
    Post(mouseDown, 0, 0);
    CHECK(Asked(1) == 2 && sFront == &sOurs && Asked(40) == 28);
    Post(diskEvt, 0, 0);
    CHECK(Asked(1) == 2 && Asked(40) == 28);
    Post(keyDown, 'q', cmdKey);
    CHECK(GkInput_Next(&e, GK_BUSY) && e.what == GK_QUIT);
    CHECK(Asked(40) == 29);
    CHECK(Asked(40) == 0 && sSlept == 0);
    sDirect = 1;
    sLost.rgnBBox.bottom = 1;           /* the picture has a hole */
    CHECK(GkInput_Next(&e, GK_BUSY) && e.what == GK_REDRAW);
    sDirect = 0;
    CHECK(Asked(3) == 0);
    sLost.rgnBBox.bottom = 1;           /* gk_screen mends it by itself */
    i = sUpdates;
    CHECK(Asked(3) == 0 && sUpdates == i + 1);
    sLost.rgnBBox.bottom = 1;
    sOpen = NULL;
    CHECK(Asked(1) == 0);               /* gk_screen is closed */
    sOpen = &sOurs;
    sLost.rgnBBox.bottom = 0;
    sWaiting = sTaken = 0;
    CHECK(Switch(0));                   /* another program is in front: it has the time */
    sSlept = 0;
    CHECK(Asked(5) == 5 && sSlept == 5 && Switch(resumeFlag));
}

/* One pass takes no more than eight events. */
static void A_Pass(int flags)
{
    GkEvent e;
    int i, n;

    while (GkInput_Next(&e, flags)) {}
    sWaiting = sTaken = 0;
    for (i = 0; i < 12; i++) Post(keyDown, 'k', 0);
    for (n = 0; GkInput_Next(&e, flags); n++) {}
    CHECK(n == 8);
    for (n = 0; GkInput_Next(&e, flags); n++) {}
    CHECK(n == 4);
    sSlept = 0;
    CHECK(!GkInput_Next(&e, flags) && sSlept == (flags ? 0u : 1u));
}

/* ---- A hand that types ---- */

#define STROKES 400

static struct { unsigned char key; unsigned long down; } sStroke[STROKES];
static int sCome;                       /* so many of them have been pressed */

/* Time goes on, and the strokes of that time are in the system's queue. */
static void Later(int ticks)
{
    sNow += (unsigned long)ticks;
    if (sTaken == sWaiting) sTaken = sWaiting = 0;
    for (; sCome < STROKES && sStroke[sCome].down <= sNow; sCome++) {
        if (sWaiting == 20) {
            memmove(sQueue, sQueue + sTaken, (size_t)(sWaiting - sTaken) * sizeof(sQueue[0]));
            sWaiting = (short)(sWaiting - sTaken);
            sTaken = 0;
        }
        Post(keyDown, sStroke[sCome].key, 0);
    }
}

/* Strokes at any pace over pictures of any length: each counts once and in its turn, and
 * the picture that is begun after it has it. So a page takes all that waits, and then
 * draws once. */
static void Types(int flags)
{
    int i, told = 0, slow = 0;
    GkEvent e;

    for (i = 0; i < STROKES; i++) {
        const int pace = 9 + 50 * (i / 40 % 2);

        sStroke[i].key = (unsigned char)('a' + Roll(26));
        sStroke[i].down = (i ? sStroke[i - 1].down : sNow) + (unsigned long)(pace + Roll(3));
    }
    sCome = sWaiting = sTaken = 0;
    while (told < STROKES) {
        CHECK(GkInput_Waits() == (sTaken < sWaiting));
        while (GkInput_Next(&e, flags)) {
            if (e.what != GK_KEY) continue;
            CHECK(told < sCome && e.key == sStroke[told].key);
            CHECK(sNow - sStroke[told].down <= 2 * (unsigned long)slow + 2);
            told++;
        }
        if (told % 40 == 0) slow = Roll(130);
        Later(1 + Roll(slow + 1));
    }
    CHECK(!GkInput_Waits());
}

TESTS(Mac_Input)
{
    GkKeys keys;

    Keys();
    Plus();
    Digits_And_Held();
    Any_Key();
    Menus();
    Apple_Menu();
    Menu_Bar();
    Mouse();
    Dragged();
    Released();
    Quick();
    Each_Release();
    Clicks_Elsewhere();
    No_Picture();
    Windows_And_Programs();
    Alone();
    Not_Ours();
    A_Pass(0);
    A_Pass(GK_BUSY);
    Meanwhile();
    Meanwhile_Away();
    Others_Hooks();
    Types(0);
    Types(GK_BUSY);
    Types(GK_BUSY | GK_MOUSE);
    GkInput_Keys(keys);
    CHECK(GK_IS_DOWN(keys, GK_CODE_LEFT) && !GK_IS_DOWN(keys, GK_CODE_RIGHT));
}
