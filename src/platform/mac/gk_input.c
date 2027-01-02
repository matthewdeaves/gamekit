/* gk_input.c -- see gk_input.h. */
#include <Events.h>
#include <LowMem.h>
#include <Menus.h>
#include <OSUtils.h>
#include <Quickdraw.h>
#include <Windows.h>
#include <string.h>
#include "gk_input.h"
#include "gk_leave.h"
#include "gk_mac.h"
#include "gk_screen.h"
#include "gk_time.h"

#define ASKS 30                 /* passes in play: see Play_On */
#define A_PASS 8                /* events, so that a pass has an end */
#define DRY (-1)
#define QUEUE 32                /* the system's queue has fewer */
#define CODE_SHIFT   0x38       /* the right one too, as the system tells it */
#define CODE_OPTION  0x3A
#define CODE_CONTROL 0x3B

/* The arrows of a Mac Plus's keyboard have codes that no later one uses, and the
 * codes that a game asks for */
static const unsigned char kPlus[4][2] = {
    { 0x46, GK_CODE_LEFT }, { 0x42, GK_CODE_RIGHT }, { 0x48, GK_CODE_DOWN }, { 0x4D, GK_CODE_UP }
};
static short sAway;             /* another program is in front */
static short sPressed;          /* a press was told, and is owed its release */

/* ---- While the system keeps the program ---- */

static void (*sWork)(void);

/* The menu's own drawing goes on in the port that it left. A desk accessory may have
 * an A5 of its own, and Quickdraw wants ours. */
static pascal void Held(void)
{
    const long theirs = SetCurrentA5();
    GrafPtr port;

    GetPort(&port);
    sWork();
    SetPort(port);
    (void)SetA5(theirs);
}

/* The system has the two once, for all programs: with another one in front they are
 * not ours, neither to be called from its menus nor to be cleared. What was there
 * comes back, unless another has put its own over ours. */
static void Hooks(int ours)
{
    static MenuHookUPP menu, menuWas;
    static DragGrayRgnUPP drag, dragWas;
    const MenuHookUPP menuIs = LMGetMenuHook();
    const DragGrayRgnUPP dragIs = LMGetDragHook();

    if (!ours) {
        if (menuIs == menu) LMSetMenuHook(menuWas);
        if (dragIs == drag) LMSetDragHook(dragWas);
        return;
    }
    if (menu == NULL) menu = NewMenuHookUPP(Held);
    if (drag == NULL) drag = NewDragGrayRgnUPP(Held);
    if (menuIs != menu) menuWas = menuIs;
    if (dragIs != drag) dragWas = dragIs;
    LMSetMenuHook(menu);
    LMSetDragHook(drag);
}

void GkMac_Work(void)
{
    if (sWork) sWork();
}

/* They must not outlive the program: the next one would call them. */
static void Not_Held(void)
{
    Hooks(0);
}

void GkInput_Meanwhile(void (*work)(void))
{
    if (work) GkLeave_Do(Not_Held);
    else GkLeave_Forget(Not_Held);
    sWork = work;
    Hooks(work && !sAway);
}

/* ---- What the system says ---- */

/* A key, a click, a disk: the first in the system's queue, which is only read, and no time
 * is given away. In place, or each pass in play pays for it. A release, if it is owed. */
static __inline__ const EvQEl *Waiting(int owed)
{
    const EvQEl *e = (const EvQEl *)GetEvQHdr()->qHead;
    short n;

    /* mull-ignore-next: cxx_assign_const,cxx_lt_to_le,cxx_post_inc_to_post_dec, it ends sooner or later */
    for (n = 0; e != NULL && n < QUEUE; n++) {
        if (e->evtQWhat == keyDown || e->evtQWhat == mouseDown || e->evtQWhat == diskEvt
            || (owed && e->evtQWhat == mouseUp)) return e;
        e = (const EvQEl *)e->qLink;
    }
    return NULL;
}

int GkInput_Waits(void) { return !sAway && Waiting(sPressed) != NULL; }

static void Begin(GkEvent *out, int shift, int option, unsigned long when)
{
    memset(out, 0, sizeof(*out));
    out->held = (unsigned char)((shift ? GK_SHIFT : 0) | (option ? GK_OPTION : 0));
    out->when = when;
}

/* Quit, by what all programs have in common: its key. Shut Down chooses it too, for a
 * program that takes no Apple events. */
static int Quits(short menu, short item)
{
    CharParameter key = 0;

    GetItemCmd(GetMenuHandle(menu), item, &key);
    return key == 'Q';
}

static int Take_Menu(GkEvent *out, long choice)
{
    out->menu = (short)(choice >> 16);
    out->item = (short)(choice & 0xFFFF);
    HiliteMenu(0);
    if (out->menu == 0) return 0;
    out->what = (short)(Quits(out->menu, out->item) ? GK_QUIT : GK_MENU);
    return !GkMac_System(out->menu, out->item);
}

/* What gk_input.h names, or 0: Home comes as 1, F1 as 16, an accent as 128 and more. */
static unsigned char Named(unsigned char c)
{
    if ((c >= ' ' && c <= '~') || (c >= GK_ESC && c <= GK_DOWN)) return c;
    return c == GK_ENTER || c == GK_DELETE || c == GK_TAB || c == GK_RETURN ? c : 0;
}

static int Take_Key(GkEvent *out, const EventRecord *e)
{
    static const unsigned char kDigit[10] = {   /* the keys 0 to 9 */
        29, 18, 19, 20, 21, 23, 22, 26, 28, 25
    };
    unsigned char key = (unsigned char)(e->message & charCodeMask);
    short n;

    if (e->modifiers & cmdKey)
        return e->what == keyDown && Take_Menu(out, MenuKey((char)key));
    out->what = GK_KEY;
    out->key = Named(key);
    out->again = (unsigned char)(e->what == autoKey);
    out->code = (unsigned char)((e->message & keyCodeMask) >> 8);
    for (n = 0; n < 4; n++)             /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        if (out->code == kPlus[n][0]) out->code = kPlus[n][1];
    if (out->held & GK_OPTION)          /* it changes what a digit types */
        for (n = 0; n < 10; n++)        /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
            if (out->code == kDigit[n]) out->key = (unsigned char)('0' + n);
    if (out->key == '`') out->key = GK_ESC;     /* some keyboards lack Esc */
    return 1;
}

static int Take_Click(GkEvent *out, const EventRecord *e)
{
    WindowPtr w;
    Point p = e->where;

    switch (FindWindow(p, &w)) {
    case inMenuBar:
        (void)GkScreen_Pointer(1);
        return Take_Menu(out, MenuSelect(p));
    case inSysWindow:
        SystemClick(e, w);
        return 0;
    case inContent:
        if (w != FrontWindow()) {
            SelectWindow(w);
            return 0;
        }
        if (w != GkMac_Window()) return 0;      /* a dialog's, or gk_screen is closed */
        GkMac_ToPicture(&p);
        out->what = GK_PRESS;
        out->x = p.h;
        out->y = p.v;
        return 1;
    }
    return 0;
}

/* Where and when it went up: the hand may have gone on since. */
static int Take_Up(GkEvent *out, const EventRecord *e)
{
    Point p = e->where;

    if (!sPressed || GkMac_Window() == NULL) return 0;
    sPressed = 0;
    GkMac_ToPicture(&p);
    out->what = GK_RELEASE;
    out->x = p.h;
    out->y = p.v;
    return 1;
}

static int Take_Update(GkEvent *out, WindowPtr w)
{
    int lost;

    BeginUpdate(w);
    lost = w == GkMac_Window() && GkMac_Exposed();
    EndUpdate(w);
    if (w == GkMac_Window()) GkMac_Mend();
    out->what = GK_REDRAW;
    return lost;
}

static int Take_Switch(GkEvent *out, unsigned long message)
{
    if ((message >> 24 & 0xFF) != suspendResumeMessage) return 0;
    sAway = (message & resumeFlag) == 0;
    GkMac_Suspend(sAway);
    Hooks(sWork && !sAway);
    out->what = (short)(sAway ? GK_AWAY : GK_BACK);
    return 1;
}

/* 0: it is not for the game. */
static int Take(GkEvent *out, const EventRecord *e)
{
    Begin(out, e->modifiers & shiftKey, e->modifiers & (optionKey | controlKey),
          (unsigned long)e->when);
    switch (e->what) {
    case mouseDown: return Take_Click(out, e);
    case mouseUp:   return Take_Up(out, e);
    case keyDown:
    case autoKey:   return Take_Key(out, e);
    case updateEvt: return Take_Update(out, (WindowPtr)e->message);
    case osEvt:     return Take_Switch(out, e->message);
    }
    return 0;
}

/* ---- The pointer ---- */

/* Read directly: no time is given away for it. Whether something covers the
 * picture takes a Mac SE longer than all the rest, so that comes last. A release is
 * told from here only if its event was lost, to a menu or another program: `dry`, the
 * queue holds it no more. */
static int Take_Pointer(GkEvent *out, int dry)
{
    static Point last;
    GkKeys keys;
    Point p;
    int moved;

    if (GkMac_Window() == NULL) return 0;       /* gk_screen is closed */
    GkMac_Mouse(&p);
    moved = p.h != last.h || p.v != last.v;
    if ((!moved && (!sPressed || !dry || Button())) || GkScreen_Covered()) return 0;
    GkInput_Keys(keys);
    Begin(out, GK_IS_DOWN(keys, CODE_SHIFT),
          GK_IS_DOWN(keys, CODE_OPTION) | GK_IS_DOWN(keys, CODE_CONTROL),
          GkTime_Ticks());
    out->what = (short)(moved ? GK_MOVE : GK_RELEASE);
    out->x = p.h;
    out->y = p.v;
    if (!moved) sPressed = 0;
    last = p;
    return 1;
}

/* ---- */

/* Is this for the game alone, and nothing that the system or another program must see? */
static int Ours(const EvQEl *e)
{
    WindowPtr w;

    if (e->evtQWhat == keyDown) return !(e->evtQModifiers & cmdKey);
    if (e->evtQWhat == mouseDown)
        return FindWindow(e->evtQWhere, &w) == inContent && w == GkMac_Window() && w == FrontWindow();
    return e->evtQWhat == mouseUp;
}

/* A part of the picture is lost: seen without a call, for it is asked in each pass. */
static __inline__ int Torn(WindowPtr w)
{
    return w && (**((WindowPeek)w)->updateRgn).rgnBBox.bottom != 0;
}

/* The next event in play, past the system: each time that it is asked, another program may
 * keep the machine, on a Power Mac for more than a second now and then. It is asked all the
 * same when something waits that is not ours alone, and then for some passes: that another
 * program comes in front it says in a later one. */
static int Play_On(EventRecord *e)
{
    static short asks;
    const EvQEl *first = Waiting(1);

    if (first && Ours(first)) return GetOSEvent(1 << first->evtQWhat, e);
    if (first) asks = ASKS;
    if (asks == 0) return Torn(GkMac_Window()) && CheckUpdate(e);
    asks--;
    /* a held key would never let a pass run dry */
    return WaitNextEvent(everyEvent & ~autoKeyMask, e, 0, NULL);
}

int GkInput_Next(GkEvent *out, int flags)
{
    static short left = A_PASS;             /* events left in this pass; DRY: there are no more */
    EventRecord e;

    while (left > 0) {
        /* idle, the first may wait a tick: other programs get the time */
        if (!((flags & GK_BUSY) && !sAway ? Play_On(&e)
                                          : WaitNextEvent(everyEvent, &e, left == A_PASS, NULL))) {
            left = DRY;
        } else {
            left--;
            if (Take(out, &e) && (out->what != GK_RELEASE || (flags & GK_MOUSE))) {
                if (out->what == GK_PRESS) sPressed = (short)(flags & GK_MOUSE);
                return 1;
            }
        }
    }
    if ((flags & GK_MOUSE) && Take_Pointer(out, left == DRY)) return 1;
    left = A_PASS;
    GkMac_Bar(flags & GK_BUSY);
    return 0;
}

/* ---- */

void GkInput_Keys(GkKeys keys)
{
    KeyMap now;
    short i;

    if (sAway) {
        memset(keys, 0, sizeof(GkKeys));
        return;
    }
    /* The system writes longs there, and a 68000 stops at an odd address. */
    if ((unsigned long)keys & 1) {      /* mull-ignore: cxx_and_to_or, a copy each time is only slower */
        GetKeys(now);
        memcpy(keys, now, sizeof(GkKeys));      /* 0.1 ms on a Mac SE */
    } else GetKeys(*(KeyMap *)keys);
    if ((keys[8] | keys[9]) == 0) return;       /* where those four are: 0.1 ms */
    /* mull-ignore-next: cxx_lt_to_le,cxx_assign_const, the sanitizer stops */
    for (i = 0; i < 4; i++) {
        const short code = kPlus[i][1];

        if (GK_IS_DOWN(keys, kPlus[i][0])) keys[code >> 3] |= (unsigned char)(1 << (code & 7));
    }
}
