/* gk_input.c -- see gk_input.h. From Crown and Tusk mac/main.c 15eb569 and
 * Deep Ping mac/main.c 8a3c798. */
#include <Devices.h>
#include <Events.h>
#include <Menus.h>
#include <OSUtils.h>
#include <Windows.h>
#include "gk_input.h"
#include "gk_mac.h"
#include "gk_screen.h"
#include "gk_time.h"

#define LOOK_EVERY 30           /* ticks, in play */
#define A_PASS 8                /* events, so that a pass has an end */
#define QUEUE 32                /* the system's queue has fewer */

/* ---- What the system says ---- */

/* Only reads its queue: no time is given away. */
static int Waiting(void)
{
    const EvQEl *e = (const EvQEl *)GetEvQHdr()->qHead;
    short n;

    /* mull-ignore-next: cxx_assign_const,cxx_lt_to_le,cxx_post_inc_to_post_dec, it ends sooner or later */
    for (n = 0; e != NULL && n < QUEUE; n++) {
        if (e->evtQWhat == keyDown || e->evtQWhat == mouseDown) return 1;
        e = (const EvQEl *)e->qLink;
    }
    return 0;
}

static unsigned char Held(const EventRecord *e)
{
    return (unsigned char)((e->modifiers & shiftKey ? GK_SHIFT : 0)
        | (e->modifiers & (optionKey | controlKey) ? GK_OPTION : 0));
}

/* The Apple menu but for its first item is the system's. */
static int Take_Menu(GkEvent *out, long choice)
{
    Str255 name;

    out->what = GK_MENU;
    out->menu = (short)(choice >> 16);
    out->item = (short)(choice & 0xFFFF);
    HiliteMenu(0);
    if (out->menu == 0) return 0;
    if (out->item == 1 || out->menu != GkMac_Apple()) return 1;
    GetMenuItemText(GetMenuHandle(out->menu), out->item, name);
    (void)OpenDeskAcc(name);
    SetPort(GkMac_Window());
    return 0;
}

static int Take_Key(GkEvent *out, const EventRecord *e)
{
    static const unsigned char kDigit[10] = {   /* the keys 0 to 9 */
        29, 18, 19, 20, 21, 23, 22, 26, 28, 25
    };
    short n;

    out->key = (unsigned char)(e->message & charCodeMask);
    out->again = (unsigned char)(e->what == autoKey);
    if (e->modifiers & cmdKey)
        return !out->again && Take_Menu(out, MenuKey((char)out->key));
    out->what = GK_KEY;
    out->code = (unsigned char)((e->message & keyCodeMask) >> 8);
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
        GkScreen_Pointer(1);
        return Take_Menu(out, MenuSelect(p));
    case inSysWindow:
        SystemClick(e, w);
        return 0;
    case inContent:
        if (w != FrontWindow()) {
            SelectWindow(w);
            return 0;
        }
        GkMac_ToPicture(&p);
        out->what = GK_PRESS;
        out->x = p.h;
        out->y = p.v;
        return 1;
    }
    return 0;
}

static int Take_Update(GkEvent *out, WindowPtr w)
{
    int ours = w == GkMac_Window();

    BeginUpdate(w);
    if (ours) GkMac_Exposed();
    EndUpdate(w);
    out->what = GK_REDRAW;
    return ours && GkScreen_Direct();
}

static int Take_Switch(GkEvent *out, unsigned long message)
{
    int away = (message & resumeFlag) == 0;

    if ((message >> 24 & 0xFF) != suspendResumeMessage) return 0;
    GkMac_Suspend(away);
    out->what = (short)(away ? GK_AWAY : GK_BACK);
    return 1;
}

/* 0: it is not for the game. */
static int Take(GkEvent *out, const EventRecord *e)
{
    out->held = Held(e);
    out->when = (unsigned long)e->when;
    switch (e->what) {
    case mouseDown: return Take_Click(out, e);
    case keyDown:
    case autoKey:   return Take_Key(out, e);
    case updateEvt: return Take_Update(out, (WindowPtr)e->message);
    case osEvt:     return Take_Switch(out, e->message);
    }
    return 0;
}

/* ---- The pointer ---- */

/* Read directly: no time is given away for it. */
static int Take_Pointer(GkEvent *out, int pressed)
{
    static short x, y, down;
    Point p;

    if (pressed) down = 1;
    if (GkScreen_Covered()) return 0;
    GkMac_Mouse(&p);
    out->x = p.h;
    out->y = p.v;
    if (p.h != x || p.v != y) {
        x = p.h;
        y = p.v;
        out->what = GK_MOVE;
        return 1;
    }
    if (!down || Button()) return 0;
    down = 0;
    out->what = GK_RELEASE;
    return 1;
}

/* ---- */

int GkInput_Next(GkEvent *out, int flags)
{
    static unsigned long looked;
    static short left = A_PASS, pressed;    /* events left in this pass */
    unsigned long now = GkTime_Ticks();
    EventRecord e;

    if (left == A_PASS && (flags & GK_BUSY) && now - looked < LOOK_EVERY
        && !Waiting()) left = 0;
    while (left > 0) {
        /* idle, the first may wait a tick: other programs get the time */
        long sleep = left == A_PASS && !(flags & GK_BUSY);

        looked = now;
        /* a held key would never let a pass in play run dry */
        if (!WaitNextEvent(flags & GK_BUSY ? everyEvent & ~autoKeyMask
                                           : everyEvent, &e, sleep, NULL)) {
            left = 0;
        } else {
            left--;
            if (Take(out, &e)) {
                if (out->what == GK_PRESS) pressed = 1;
                return 1;
            }
        }
    }
    if ((flags & GK_MOUSE) && Take_Pointer(out, pressed)) {
        pressed = 0;
        return 1;
    }
    pressed = 0;
    left = A_PASS;
    return 0;
}

void GkInput_Keys(GkKeys keys)
{
    GetKeys(*(KeyMap *)keys);
}
