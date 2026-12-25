/* gk_app.c -- see gk_app.h. All four games' mac/main.c begins like this;
 * from Deep Ping's 8a3c798. */
#include <Devices.h>
#include <Dialogs.h>
#include <Events.h>
#include <Fonts.h>
#include <Gestalt.h>
#include <LowMem.h>
#include <Memory.h>
#include <Menus.h>
#include <Processes.h>
#include <Quickdraw.h>
#include <Resources.h>
#include <TextEdit.h>
#include <ToolUtils.h>
#include <Windows.h>
#include <string.h>
#include "gk_app.h"
#include "gk_mac.h"
#include "gk_name.h"
#include "gk_screen.h"

static short sApple, sOwn;      /* the Apple menu, and its items that are the game's */
static short sEdit;             /* the third menu; 0: there is none */

int GkMac_System(short menu, short item)
{
    Str255 name;
    GrafPtr was;

    if (menu == sEdit && item <= 6) return SystemEdit((short)(item - 1));
    if (menu != sApple || item <= sOwn) return 0;
    GetMenuItemText(GetMenuHandle(menu), item, name);
    GetPort(&was);
    (void)OpenDeskAcc(name);
    SetPort(was);
    return 1;
}

/* A Mac SE gives a program 8 KB, and interrupts, MacTCP's too, use the same. So many
 * in all, never less than it had, and the heap as large as it can then be */
static void Make_Stack(long bytes)
{
    char *base = (char *)LMGetCurStackBase();

    /* mull-ignore-next: cxx_lt_to_le, to where it is */
    if (base - (char *)GetApplLimit() < bytes) SetApplLimit(base - bytes);
    MaxApplZone();
}

int GkApp_Start(long stack, const short *menus)
{
    Make_Stack(stack);
    MoreMasters();
    MoreMasters();
    MoreMasters();
    MoreMasters();
    InitGraf(&qd.thePort);
    InitFonts();
    FlushEvents(everyEvent, 0);
    InitWindows();
    InitMenus();
    TEInit();
    InitDialogs(NULL);
    InitCursor();
    if (menus == NULL) return 1;
    sApple = menus[0];
    sEdit = (short)(sApple && menus[1] ? menus[2] : 0);
    for (; *menus; menus++) {
        MenuHandle m = GetMenu(*menus);

        if (m == NULL) {
            GkApp_Say("A menu is missing: this copy of the program is damaged.");
            return 0;
        }
        if (*menus == sApple) {
            sOwn = CountMenuItems(m);
            AppendResMenu(m, 'DRVR');
        }
        InsertMenu(m, 0);
    }
    DrawMenuBar();
    return 1;
}

void GkApp_End(void)
{
    ExitToShell();
}

/* As many rows of pixels as the text takes in the port, so wide */
static short Height(const char *line, short wide)
{
    TEHandle text;
    Rect r;
    short high;

    SetRect(&r, 0, 0, wide, 32);
    text = TENew(&r, &r);
    if (text == NULL) return 32;
    TESetText(line, (long)strlen(line), text);
    high = (short)((**text).nLines * (**text).lineHeight);
    TEDispose(text);
    return high;
}

/* No Alert: that needs resources, and this comes when little works. */
void GkApp_Say(const char *line)
{
    enum { WIDE = 320, EDGE = 12 };
    const Rect *all = &qd.screenBits.bounds;
    WindowPtr box;
    GrafPtr was;
    EventRecord e;
    Rect r;
    short high;
    int shown;

    GetPort(&was);              /* the box's goes away with it */
    if (was == NULL) GetWMgrPort(&was);
    SetRect(&r, 0, 0, WIDE, 2 * EDGE);
    box = NewWindow(NULL, &r, (ConstStr255Param)"", false, dBoxProc,
                    (WindowPtr)-1L, false, 0);
    if (box == NULL) return;
    SetPort(box);
    shown = GkScreen_Pointer(1);
    SetCursor(&qd.arrow);
    high = Height(line, WIDE - 2 * EDGE);
    SizeWindow(box, WIDE, (short)(high + 2 * EDGE), false);
    MoveWindow(box, (short)((all->right - WIDE) / 2),
               (short)((all->bottom - high) / 2 - EDGE), false);
    ShowWindow(box);
    SetRect(&r, EDGE, EDGE, WIDE - EDGE, (short)(EDGE + high));
    TETextBox(line, (long)strlen(line), &r, teFlushDefault);
    FlushEvents(mDownMask | keyDownMask, 0);
    while (!GetNextEvent(mDownMask | keyDownMask, &e)) SystemTask();
    SetPort(was);
    DisposeWindow(box);
    (void)GkScreen_Pointer(shown);
}

void GkApp_Check(short menu, short item, int on)
{
    MenuHandle m = GetMenuHandle(menu);

    if (m) CheckItem(m, item, (Boolean)(on != 0));
}

int GkApp_Speed(void)
{
#if defined(__powerpc__) || defined(__ppc__)
    return GK_FAST;
#else
    long cpu;

    if (Gestalt(gestaltProcessorType, &cpu) != noErr) return GK_68000;
    return cpu > gestalt68000 ? GK_68K : GK_68000;
#endif
}

/* As given in the Chooser or in File Sharing, else the name of the Mac. */
int GkApp_Owner(char *out, int size, int last)
{
    static const short kFrom[2] = { -16096, -16413 };
    int i, n = 0;

    out[0] = 0;
    for (i = 0; i < 2 && n == 0; i++) {
        StringHandle h = GetString(kFrom[i]);

        if (h) n = GkName_Tidy(out, size, (const char *)*h + 1, (*h)[0], last);
    }
    return n;
}
