/*
 * gk_full.c -- see gk_full.h. From FuseBots src/fullscreen.c b257184.
 *
 * The menu bar goes the way games always did it: no height, and its strip
 * added to the grey region so that windows may cover it.
 *
 * The resolution is the Display Manager's, version 2 (System 7.5.x and later;
 * asked of Gestalt). On a PowerPC its newer calls live in DisplayLib, which
 * is looked up at run time so that the game still starts without it, as is
 * the Control Strip, which floats above every window and so is put away. A mode
 * is taken only if the monitor is known to show it, so that no confirming
 * dialog, and no black screen, can follow.
 */
#include <ControlStrip.h>
#include <Displays.h>
#include <Gestalt.h>
#include <LowMem.h>
#include <Menus.h>
#include <Quickdraw.h>
#include <Video.h>
#include <Windows.h>
#if defined(__POWERPC__) || defined(__ppc__)
#include <CodeFragments.h>
#define FROM_LIBRARY
#endif
#include "gk_full.h"
#include "gk_leave.h"
#include "gk_screen.h"

#define WANT_DEPTH  8

typedef struct {
    GDHandle        device;
    VDSwitchInfoRec info;
    int             found;
} Search;

static RgnHandle sOldGrey = NULL;       /* the grey region we found */
static RgnHandle sStrip = NULL;         /* what hiding the bar adds to it */
static short     sBarHeight = 0;
static int       sHidden = FALSE;

static int       sStripAway = FALSE;    /* we hid the Control Strip */

static GDHandle        sSwitched = NULL;    /* the screen we changed */
static VDSwitchInfoRec sOldMode;

/* ---- the Display Manager calls that need a library on a PowerPC ---- */

#ifdef FROM_LIBRARY

typedef OSErr (*GetModeProc)(GDHandle, VDSwitchInfoPtr);
typedef OSErr (*NewListProc)(DisplayIDType, unsigned long, unsigned long,
                             DMListIndexType *, DMListType *);
typedef OSErr (*IndexedProc)(DMListType, DMListIndexType, unsigned long,
                             DMDisplayModeListIteratorUPP, void *);
typedef OSErr (*DisposeProc)(DMListType);

static GetModeProc pGetMode;
static NewListProc pNewList;
static IndexedProc pIndexed;
static DisposeProc pDispose;

#define GetMode     (*pGetMode)
#define NewList     (*pNewList)
#define Indexed     (*pIndexed)
#define DisposeList (*pDispose)

/* A name begins with its length, in octal: only some compilers know "\p". */
static Ptr Find(CFragConnectionID lib, ConstStr255Param name)
{
    Ptr p = NULL;
    CFragSymbolClass kind;

    return FindSymbol(lib, name, &p, &kind) == noErr ? p : NULL;
}

static int Library(ConstStr63Param name, CFragConnectionID *lib)
{
    Ptr entry;
    Str255 why;

    return GetSharedLibrary(name, kPowerPCCFragArch, kReferenceCFrag, lib,
                            &entry, why) == noErr;
}

static int HaveCalls(void)
{
    CFragConnectionID lib;

    if (!Library((ConstStr63Param)"\012DisplayLib", &lib)) return FALSE;
    pGetMode = (GetModeProc)Find(lib, (ConstStr255Param)"\020DMGetDisplayMode");
    pNewList = (NewListProc)Find(lib,
                                 (ConstStr255Param)"\024DMNewDisplayModeList");
    pIndexed = (IndexedProc)Find(lib,
                   (ConstStr255Param)"\037DMGetIndexedDisplayModeFromList");
    pDispose = (DisposeProc)Find(lib, (ConstStr255Param)"\015DMDisposeList");
    return pGetMode != NULL && pNewList != NULL && pIndexed != NULL
           && pDispose != NULL;
}

typedef Boolean (*StripVisibleProc)(void);
typedef void (*StripShowProc)(Boolean);

static StripVisibleProc pStripVisible;
static StripShowProc    pStripShow;

#define StripVisible (*pStripVisible)
#define StripShow    (*pStripShow)

static int HaveStrip(void)
{
    CFragConnectionID lib;

    if (!Library((ConstStr63Param)"\017ControlStripLib", &lib)) return FALSE;
    pStripVisible = (StripVisibleProc)Find(lib,
                        (ConstStr255Param)"\027SBIsControlStripVisible");
    pStripShow = (StripShowProc)Find(lib,
                        (ConstStr255Param)"\026SBShowHideControlStrip");
    return pStripVisible != NULL && pStripShow != NULL;
}

#else   /* the calls are traps */

#define GetMode     DMGetDisplayMode
#define NewList     DMNewDisplayModeList
#define Indexed     DMGetIndexedDisplayModeFromList
#define DisposeList DMDisposeList
#define HaveCalls() TRUE
#define StripVisible SBIsControlStripVisible
#define StripShow    SBShowHideControlStrip
#define HaveStrip() TRUE

#endif

/* ---- resolution ---- */

static int Safe(GDHandle device, const VDSwitchInfoRec *info)
{
    unsigned long flags;
    Boolean ok;

    if (DMCheckDisplayMode(device, info->csData, info->csMode, &flags, 0L,
                           &ok) != noErr) return FALSE;
    return ok && (flags & (1UL << kNoSwitchConfirmBit)) != 0;
}

/* Called for each resolution the monitor has; the data is only lent. */
static pascal void Consider(void *userData, DMListIndexType index,
                            DMDisplayModeListEntryPtr mode)
{
    Search *s = (Search *)userData;
    const DMDepthInfoBlockRec *depths = mode->displayModeDepthBlockInfo;
    unsigned long i;

    (void)index;
    if (s->found || depths == NULL
        || mode->displayModeResolutionInfo == NULL
        || mode->displayModeResolutionInfo->csHorizontalPixels != GK_BIG_W
        || mode->displayModeResolutionInfo->csVerticalLines != GK_BIG_H) return;
    /* mull-ignore-next: cxx_lt_to_le, the sanitizer stops */
    for (i = 0; i < depths->depthBlockCount && !s->found; i++) {
        const DMDepthInfoRec *d = &depths->depthVPBlock[i];

        if (d->depthVPBlock == NULL || d->depthSwitchInfo == NULL
            || d->depthVPBlock->vpPixelSize != WANT_DEPTH) continue;
        s->info = *d->depthSwitchInfo;
        s->found = Safe(s->device, &s->info);
    }
}

static void Search_Run(Search *s)
{
    DMDisplayModeListIteratorUPP each;
    DisplayIDType id;
    DMListIndexType count, i;
    DMListType list;

    if (DMGetDisplayIDByGDevice(s->device, &id, FALSE) != noErr
        || NewList(id, 0L, 0L, &count, &list) != noErr) return;
    each = NewDMDisplayModeListIteratorUPP(Consider);
    if (each != NULL) {
        for (i = 0; i < count && !s->found; i++)
            (void)Indexed(list, i, 0L, each, s);
        DisposeDMDisplayModeListIteratorUPP(each);
    }
    (void)DisposeList(list);
}

static OSErr Switch(GDHandle device, VDSwitchInfoRec *to)
{
    unsigned long depth = to->csMode;

    return DMSetDisplayMode(device, to->csData, &depth, (unsigned long)to,
                            NULL);
}

static int SetResolution(void)
{
    Search s;
    long version;
    const Rect *now;

    s.device = GetMainDevice();
    s.found = FALSE;
    now = &(**s.device).gdRect;
    if (now->right <= GK_BIG_W && now->bottom <= GK_BIG_H)
        return GK_FULL_SMALL;
    if (Gestalt(gestaltDisplayMgrVers, &version) != noErr
        || version < 0x00020000L || !HaveCalls()) return GK_FULL_NONE;
    if (GetMode(s.device, &sOldMode) != noErr) return GK_FULL_NONE;
    Search_Run(&s);
    if (!s.found) return GK_FULL_NONE;
    if (Switch(s.device, &s.info) != noErr) return GK_FULL_FAILED;
    sSwitched = s.device;
    return GK_FULL_SWITCHED;
}

/* ---- Control Strip ---- */

static void ShowControlStrip(int show)
{
    long attr;

    if (show) {
        if (sStripAway) StripShow(TRUE);
        sStripAway = FALSE;
    } else if (Gestalt(gestaltControlStripAttr, &attr) == noErr
               && (attr & (1L << gestaltControlStripExists)) != 0
               && HaveStrip() && StripVisible()) {
        StripShow(FALSE);
        sStripAway = TRUE;
    }
}

/* ---- menu bar ---- */

/* The strip changed hands: windows gain or lose it, and it is redrawn. */
static void Expose(void)
{
    WindowPtr front = FrontWindow();

    if (front != NULL) {
        CalcVisBehind((WindowRef)front, sStrip);
        PaintBehind((WindowRef)front, sStrip);
    }
}

void GkFull_Bar(int show)
{
    RgnHandle grey = LMGetGrayRgn();

    if (sStrip == NULL || show != sHidden) return;
    sHidden = !show;
    if (show) {
        LMSetMBarHeight(sBarHeight);
        CopyRgn(sOldGrey, grey);
    } else {
        LMSetMBarHeight(0);
        UnionRgn(sOldGrey, sStrip, grey);
    }
    Expose();
    if (show) DrawMenuBar();
}

void GkFull_MenuBar(int show)
{
    if (sStrip == NULL) return;
    ShowControlStrip(show);
    GkFull_Bar(show);
}

void GkFull_Keep(void)
{
    if (sHidden && !sStripAway) ShowControlStrip(FALSE);
}

int GkFull_Enter(void)
{
    RgnHandle old, strip;
    int size = SetResolution();
    Rect all = (**GetMainDevice()).gdRect;

    GkLeave_Do(GkFull_Leave);
    old = NewRgn();
    strip = NewRgn();
    if (old == NULL || strip == NULL) {                 /* the bar just stays */
        if (old != NULL) DisposeRgn(old);
        if (strip != NULL) DisposeRgn(strip);
        return size;
    }
    CopyRgn(LMGetGrayRgn(), old);
    RectRgn(strip, &all);
    DiffRgn(strip, old, strip);
    sBarHeight = LMGetMBarHeight();
    sOldGrey = old;
    sStrip = strip;
    GkFull_MenuBar(FALSE);
    return size;
}

void GkFull_Leave(void)
{
    GkLeave_Forget(GkFull_Leave);
    GkFull_MenuBar(TRUE);
    if (sStrip != NULL) {
        DisposeRgn(sOldGrey);
        DisposeRgn(sStrip);
        sOldGrey = sStrip = NULL;
    }
    if (sSwitched != NULL) {
        (void)Switch(sSwitched, &sOldMode);
        sSwitched = NULL;
    }
}
