/* gk_app.c -- see gk_app.h. All four games' mac/main.c begins like this;
 * from Deep Ping's 8a3c798. */
#include <Dialogs.h>
#include <Events.h>
#include <Fonts.h>
#include <Gestalt.h>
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
#include "gk_stack.h"

static short sApple;

short GkMac_Apple(void) { return sApple; }

int GkApp_Start(long stack, const short *menus)
{
    GkStack_Make(stack);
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
    for (; *menus; menus++) {
        MenuHandle m = GetMenu(*menus);

        if (m == NULL) return 0;
        if (*menus == sApple) AppendResMenu(m, 'DRVR');
        InsertMenu(m, 0);
    }
    DrawMenuBar();
    return 1;
}

void GkApp_End(void)
{
    ExitToShell();
}

/* No Alert: that needs resources, and this comes when little works. */
void GkApp_Say(const char *line)
{
    WindowPtr box;
    EventRecord e;
    Rect r;

    SetRect(&r, 96, 100, 416, 160);
    box = NewWindow(NULL, &r, (ConstStr255Param)"", true, dBoxProc,
                    (WindowPtr)-1L, false, 0);
    if (box == NULL) return;
    SetPort(box);
    InitCursor();
    SetRect(&r, 12, 12, 308, 52);
    TETextBox(line, (long)strlen(line), &r, teFlushDefault);
    FlushEvents(mDownMask | keyDownMask, 0);
    while (!GetNextEvent(mDownMask | keyDownMask, &e)) SystemTask();
    DisposeWindow(box);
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
