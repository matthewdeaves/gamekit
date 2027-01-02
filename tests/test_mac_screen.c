/* test_mac_screen.c -- The picture on a Mac's screen, and that the Mac is as it
 * was afterwards: on several pretended machines, with no memory at every place
 * where some is asked for. */
#include <stdlib.h>
#include <string.h>
#include "check.h"
#include "gk_full.h"
#include "gk_mac.h"
#include "gk_screen.h"
#include "open.h"
#include "toolbox.h"

#define CELLS_H (sMac->h / 2)   /* a region's, of 2 x 2 pixels */
#define CELLS_W (sMac->w / 2)
#define BAR 20

typedef struct {
    const char *name;
    short w, h, depth;
    long quickdraw, displays;   /* versions; 0: Gestalt does not know them */
    int strip, safe;            /* a Control Strip; 640 x 480 without asking */
    short big, wAfter;          /* what is expected: the picture, the screen */
    int size;                   /* of GkFull_Enter */
} Machine;

static const Machine kMachine[] = {
    { "a Mac SE", 512, 342, 1, 0, 0, 0, 0, 0, 512, 0 },
    { "a Mac Portable", 640, 400, 1, 0, 0, 0, 0, 0, 640, 0 },
    { "512 x 384 in colour", 512, 384, 8, 0x230, 0, 0, 0, 0, 512, GK_FULL_SMALL },
    { "early Color QuickDraw", 640, 480, 8, 0x100, 0, 0, 0, 0, 640, GK_FULL_SMALL },
    { "640 x 480", 640, 480, 8, 0x200, 0, 1, 0, 1, 640, GK_FULL_SMALL },
    { "640 x 480 in grey, 1 bit", 640, 480, 1, 0x230, 0, 1, 0, 0, 640, GK_FULL_SMALL },
    { "832 x 624, old", 832, 624, 8, 0x230, 0x10000, 0, 1, 1, 832, GK_FULL_NONE },
    { "832 x 624", 832, 624, 8, 0x230, 0x20000, 1, 1, 1, 640, GK_FULL_SWITCHED },
    { "thousands of colours", 832, 624, 16, 0x230, 0x20000, 1, 1, 1, 640, GK_FULL_SWITCHED },
    { "would ask", 832, 624, 8, 0x230, 0x20000, 1, 0, 1, 832, GK_FULL_NONE }
};
static const Machine kThousands = { "640 x 480, thousands", 640, 480, 16, 0x230, 0, 1, 0, 1, 640, GK_FULL_SMALL };
static const Machine kSixteen = { "640 x 480, 16 colours", 640, 480, 4, 0x230, 0, 1, 0, 1, 640, GK_FULL_SMALL };
#define MACHINES ((int)(sizeof(kMachine) / sizeof(kMachine[0])))

__typeof__(qd) qd;

static const Machine *sMac;
static unsigned char sGlass[624 * 832];        /* what is seen: 1 bit or 8 */
static struct Region sGreyIs, *sGreyAt = &sGreyIs;
static struct Window sOurs, *sFront;
static PixMap sTube, *sTubeAt = &sTube, sPixels, *sPixelsAt = &sPixels;
static struct World sWorldIs = { &sPixelsAt };
static GDevice sDevice, *sDeviceAt = &sDevice;
static ColorTable sTubeColours, *sTubeColoursAt = &sTubeColours;
static ColorTable sWorldColours, *sWorldColoursAt = &sWorldColours, sPalette;
static int sHasPalette, sSet;   /* the window has it; the screen's entries were set */
static short sBar, sMode, sBarDrawn;
static struct Window sManager;  /* the window manager's port */
static int sMouseV = 200, sButton;
static int sPointer, sStrip, sSetFails, sNoList;
static int sLive, sFailAt;      /* what is not given back; which one is refused */
static int sSlow, sCopies, sShields, sPainted, sShown, sUnlockable;
static SInt8 sLockState;
static long sFore, sBack;
static Rect sShielded;
static int sBackwards;          /* the list of sizes */
static int sNoStrip;            /* Gestalt knows of the Control Strip: there is none */

#define GESTALT(what) ((what) == gestaltQuickdrawVersion ? sMac->quickdraw \
    : (what) == gestaltDisplayMgrVers ? sMac->displays \
    : (what) == gestaltControlStripAttr ? (sNoStrip ? 2L : (long)sMac->strip) : 0L)
#include "exit.h"

/* ---- Memory: every piece is counted ---- */

static void *New(size_t size)
{
    if (sFailAt > 0 && --sFailAt == 0) return NULL;
    sLive++;
    return calloc(1, size);
}

static void Gone(void *p) { CHECK(p != NULL); sLive--; free(p); }

Ptr NewPtrClear(long size) { return (Ptr)New((size_t)size); }
void DisposePtr(Ptr p) { Gone(p); }

Handle NewHandleClear(long size)
{
    Ptr *h = (Ptr *)New(sizeof(Ptr) + (size_t)size);

    if (h) *h = (Ptr)(h + 1);
    return h;
}

void DisposeHandle(Handle h) { Gone(h); }
SInt8 HGetState(Handle h) { (void)h; return sLockState; }
void HLock(Handle h) { (void)h; sLockState = 100; }
void HSetState(Handle h, SInt8 state) { (void)h; sLockState = state; }

/* ---- Regions ---- */

RgnHandle NewRgn(void) { return (RgnHandle)NewHandleClear((long)sizeof(struct Region)); }
void DisposeRgn(RgnHandle r) { Gone(r); }
RgnHandle LMGetGrayRgn(void) { return &sGreyAt; }
void CopyRgn(RgnHandle from, RgnHandle to) { **to = **from; }

#define EACH(y, x) for (y = 0; y < CELLS_H; y++) for (x = 0; x < CELLS_W; x++)

static void Fill_Rgn(RgnHandle r, short left, short top, short right, short bottom)
{
    int x, y;

    EACH(y, x) (**r).at[y][x] = 2 * x >= left && 2 * x < right && 2 * y >= top && 2 * y < bottom;
}

/* It may move memory, and a device does not stay in its place. */
void RectRgn(RgnHandle r, const Rect *b) { CHECK(b != &sDevice.gdRect); Fill_Rgn(r, b->left, b->top, b->right, b->bottom); }

static void Combine(RgnHandle a, RgnHandle b, RgnHandle to, int way)
{
    int x, y;

    EACH(y, x) {
        int p = (**a).at[y][x], q = (**b).at[y][x];

        (**to).at[y][x] = (unsigned char)(way == '+' ? p || q : way == '-' ? p && !q : p && q);
    }
}

void SectRgn(RgnHandle a, RgnHandle b, RgnHandle to) { Combine(a, b, to, '&'); }
void UnionRgn(RgnHandle a, RgnHandle b, RgnHandle to) { Combine(a, b, to, '+'); }
void DiffRgn(RgnHandle a, RgnHandle b, RgnHandle to) { Combine(a, b, to, '-'); }
Boolean EqualRgn(RgnHandle a, RgnHandle b) { return !memcmp(*a, *b, sizeof(**a)); }

void OffsetRgn(RgnHandle r, short h, short v)
{
    static struct Region was;
    int x, y;

    CHECK(h % 2 == 0 && v % 2 == 0);
    was = **r;
    EACH(y, x) {
        int fx = x - h / 2, fy = y - v / 2;

        (**r).at[y][x] = fx >= 0 && fy >= 0 && fx < CELLS_W && fy < CELLS_H && was.at[fy][fx];
    }
}

/* ---- The screen ---- */

static int Dot(const unsigned char *row, int x, int deep) { return deep ? row[x] : row[x >> 3] >> (7 - (x & 7)) & 1; }

static int Seen(int x, int y)
{
    if (sTube.pixelSize != 1) return sGlass[y * 832L + x];
    return Dot(sGlass + y * (long)qd.screenBits.rowBytes, x, 0);
}

static void Paint(int x, int y, int colour)
{
    unsigned char *at = sGlass + y * (long)qd.screenBits.rowBytes + (x >> 3);

    CHECK(x >= 0 && y >= 0 && x < sDevice.gdRect.right && y < sDevice.gdRect.bottom);
    if (sTube.pixelSize != 1) sGlass[y * 832L + x] = (unsigned char)colour;
    else if (colour) *at |= (unsigned char)(0x80 >> (x & 7));
    else *at &= (unsigned char)~(0x80 >> (x & 7));
}

/* What PaintRect leaves there */
static int Black(int x, int y) { return Seen(x, y) == (sTube.pixelSize == 1 ? 1 : 255); }

static GkPic sFrom;             /* the game's own picture, if it shows one */

/* What a copy comes out of is told whole: the platform's picture, or the game's. */
static void Whole_Map(const BitMap *from, int deep)
{
    const int own = from->baseAddr == (Ptr)sFrom.bits;

    CHECK(from->bounds.right == (own ? sFrom.w : deep ? 640 : 512) && from->bounds.bottom == (own ? sFrom.h : deep ? 480 : 320));
    CHECK(!from->bounds.left && !from->bounds.top && (!deep || !((const PixMap *)from)->pmVersion));
}

/* Only from colours to the same colours it is quick. */
void CopyBits(const BitMap *from, const BitMap *to, const Rect *f, const Rect *t, short mode, RgnHandle mask)
{
    int x, y, deep = (from->rowBytes & 0x8000) != 0;

    CHECK(to == &sOurs.portBits && mode == srcCopy && !mask);
    Whole_Map(from, deep);
    CHECK(sFore == blackColor && sBack == whiteColor && sShown);
    CHECK(f->right - f->left == t->right - t->left && f->bottom - f->top == t->bottom - t->top);
    CHECK(qd.thePort == &sOurs);
    sCopies++;
    sSlow += deep && (**((const PixMap *)from)->pmTable).ctSeed != sTubeColours.ctSeed;
    for (y = f->top; y < f->bottom; y++)
        for (x = f->left; x < f->right; x++) {
            const unsigned char *row = (const unsigned char *)from->baseAddr + y * (long)(from->rowBytes & 0x3FFF);

            Paint(sOurs.portRect.left + t->left + x - f->left - sOurs.portBits.bounds.left,
                  t->top + y - f->top - sOurs.portBits.bounds.top,
                  Dot(row, x, deep));
        }
}

void PaintRect(const Rect *r)
{
    int x, y;

    CHECK(qd.thePort == &sOurs && r == &sOurs.portRect && sShown && sFore == blackColor);
    for (y = 0; y < r->bottom; y++)
        for (x = 0; x < r->right; x++) Paint(x - sOurs.portBits.bounds.left, y - sOurs.portBits.bounds.top, 255);
}

void ForeColor(long c) { sFore = c; }
void BackColor(long c) { sBack = c; }
void SetRect(Rect *r, short l, short t, short right, short b) { r->left = l; r->top = t; r->right = right; r->bottom = b; }
void OffsetRect(Rect *r, short h, short v) { r->left += h; r->right += h; r->top += v; r->bottom += v; }

/* ---- Colours ---- */

long GetCTSeed(void) { static long seed = 5000; return ++seed; }
GDHandle GetMainDevice(void) { return &sDeviceAt; }

OSErr NewGWorld(GWorldPtr *w, short depth, const Rect *r, CTabHandle t, GDHandle d, long flags)
{
    CHECK(depth == 8 && !d && !flags && r->right == 640 && r->bottom == 480);
    sPixels.baseAddr = (Ptr)New(656L * 480);
    if (!sPixels.baseAddr) return -108;
    *w = &sWorldIs;
    sPixels.rowBytes = (short)(656 | 0x8000);
    sPixels.pmVersion = 4;              /* an address of 32 bits */
    sWorldColours = **t;                /* a copy, as the system makes */
    sPixels.pmTable = &sWorldColoursAt;
    return noErr;
}

void DisposeGWorld(GWorldPtr w) { CHECK(w == &sWorldIs); Gone(sPixels.baseAddr); }

/* As the system's is: wrong up to 32-Bit QuickDraw 1.2 */
PixMapHandle GetGWorldPixMap(GWorldPtr w)
{
    static PixMap none, *noneAt = &none;

    return sMac->quickdraw <= 0x220 ? &noneAt : w->portPixMap;
}

Boolean LockPixels(PixMapHandle pm) { CHECK(pm == &sPixelsAt); return !sUnlockable; }
Ptr GetPixBaseAddr(PixMapHandle pm) { return (**pm).baseAddr; }

PaletteHandle NewPalette(short n, CTabHandle t, short usage, short tolerance)
{
    CHECK(n == 256 && usage == pmTolerant + pmExplicit && !tolerance);
    sPalette = **t;
    return (PaletteHandle)New(1);
}

void DisposePalette(PaletteHandle p) { Gone(p); }
void SetPalette(WindowPtr w, PaletteHandle p, Boolean updates) { CHECK(w == &sOurs && p && updates); sHasPalette = 1; }

void CTab2Palette(CTabHandle t, PaletteHandle p, short usage, short tolerance)
{
    CHECK(p != NULL && usage == pmTolerant + pmExplicit && !tolerance);
    sPalette = **t;
}

static GDHandle sNow;           /* what is drawn on */

GDHandle GetGDevice(void) { return sNow; }
void SetGDevice(GDHandle d) { sNow = d; }

void SetEntries(short first, short last, ColorSpec *colours)
{
    CHECK(sNow == &sDeviceAt && !first && last == 255 && sLockState == 100 && sTube.pixelSize == 8);
    memcpy(sTubeColours.ctTable, colours, 256 * sizeof(ColorSpec));
    sTubeColours.ctSeed = GetCTSeed();
    sSet++;
}

void ActivatePalette(WindowPtr w)
{
    int i;

    CHECK(w == &sOurs);
    if (sTube.pixelSize != 8 || !sHasPalette) return;
    for (i = 0; i < 256; i++) {
        const RGBColor *c = &sPalette.ctTable[i].rgb;
        const int black = !(c->red | c->green | c->blue), white = (c->red & c->green & c->blue) == 65535;

        /* the system's own black and white are enough for it */
        if ((black && i < 255) || (white && i > 0)) continue;
        sTubeColours.ctTable[i].rgb = *c;
        /* System 6 has the last word on what is nearly black */
        if (sMac->quickdraw <= 0x220 && c->red == 1) sTubeColours.ctTable[i].rgb.red = 0;
    }
    sTubeColours.ctSeed = GetCTSeed();
}

/* ---- The window ---- */

void CalcVisBehind(WindowPeek w, RgnHandle r)
{
    (void)r;
    SectRgn(w->contRgn, LMGetGrayRgn(), w->visRgn);
    OffsetRgn(w->visRgn, w->portBits.bounds.left, w->portBits.bounds.top);
}

/* Only the strip of the menu bar changed hands. */
void PaintBehind(WindowPeek w, RgnHandle r) { CHECK(w == sFront && (**r).at[0][5] && !(**r).at[100][100]); sPainted++; }

WindowPtr NewWindow(void *room, const Rect *r, ConstStr255Param title, Boolean seen,
                    short kind, WindowPtr behind, Boolean box, long refCon)
{
    /* #lizard forgives: the Toolbox wants eight parameters */
    static struct Region vis, cont, *visAt = &vis, *contAt = &cont;
    size_t n = strlen(sTitle);

    CHECK(!room && !seen && kind == 2 && behind == (WindowPtr)-1L && !box && !refCon);
    CHECK(title[0] == (n < 255 ? n : 255) && !memcmp(title + 1, sTitle, title[0]));
    CHECK(r->right <= sDevice.gdRect.right && r->bottom <= sDevice.gdRect.bottom);
    if (sFailAt > 0 && --sFailAt == 0) return NULL;
    sLive++;
    sFore = blackColor;
    memset(&vis, 0, sizeof(vis));
    memset(&cont, 0, sizeof(cont));
    sOurs.visRgn = &visAt;
    sOurs.contRgn = &contAt;
    SetRect(&sOurs.portRect, 0, 0, (short)(r->right - r->left), (short)(r->bottom - r->top));
    sOurs.portBits.bounds.left = (short)-r->left;
    sOurs.portBits.bounds.top = (short)-r->top;
    RectRgn(&contAt, r);
    CalcVisBehind(&sOurs, NULL);
    return &sOurs;
}

WindowPtr NewCWindow(void *room, const Rect *r, ConstStr255Param title, Boolean seen,
                     short kind, WindowPtr behind, Boolean box, long refCon)
{
    /* #lizard forgives */
    CHECK(sMac->quickdraw);
    return NewWindow(room, r, title, seen, kind, behind, box, refCon);
}

void ShowWindow(WindowPtr w) { CHECK(w == &sOurs); sShown = 1; }
void SelectWindow(WindowPtr w) { sFront = w; }
WindowPtr FrontWindow(void) { return sFront; }
void DisposeWindow(WindowPtr w) { CHECK(w == &sOurs); CHECK(qd.thePort == &sManager); sFront = NULL; sHasPalette = 0; sShown = 0; sLive--; }
void GetWMgrPort(GrafPtr *w) { *w = &sManager; }
void SetPort(GrafPtr w) { CHECK(w == &sOurs || w == &sManager); qd.thePort = w; }
Boolean Button(void) { return (Boolean)sButton; }
void LocalToGlobal(Point *p) { CHECK(qd.thePort == &sOurs); p->h -= sOurs.portBits.bounds.left; p->v -= sOurs.portBits.bounds.top; }
void GlobalToLocal(Point *p) { CHECK(qd.thePort == &sOurs); p->h += sOurs.portBits.bounds.left; p->v += sOurs.portBits.bounds.top; }
void GetMouse(Point *p) { p->h = 300; p->v = (short)sMouseV; GlobalToLocal(p); }

/* ---- Pointer, menu bar, Control Strip ---- */

void ShowCursor(void) { sPointer++; CHECK(sPointer <= 0); }
void HideCursor(void) { sPointer--; }

static Rect sDrawn;             /* where the pointer is */
static UInt8 sBusy;             /* and that nobody may draw it */
static int sHeld;

Ptr LowMem(long address) { CHECK(address == 0x083C); return (Ptr)&sDrawn; }
void LMSetCrsrBusy(UInt8 busy) { sHeld += busy; sBusy = busy; }

void ShieldCursor(const Rect *r, Point offset)
{
    CHECK(!sBusy);
    CHECK(!offset.h && !offset.v && r->left >= 0 && r->top >= BAR && r->bottom <= sMac->h);
    sShielded = *r;
    sShields++;
    sPointer--;
}

short LMGetMBarHeight(void) { return sBar; }
short GetMBarHeight(void) { return sBar; }
void LMSetMBarHeight(short h) { sBar = h; }
void DrawMenuBar(void) { CHECK(sBar == BAR); sBarDrawn++; }
Boolean SBIsControlStripVisible(void) { CHECK(!sNoStrip); return sStrip; }
void SBShowHideControlStrip(Boolean show) { sStrip = show; }

/* ---- The monitor ---- */

short LMGetROM85(void) { return sMac->quickdraw ? 0x3FFF : 0x7FFF; }

/* Mode 1 is what the Mac was started with, 2 is 640 x 480 in 256 colours. */
static void Set_Mode(short mode)
{
    sMode = mode;
    SetRect(&sDevice.gdRect, 0, 0, (short)(mode == 2 ? 640 : sMac->w), (short)(mode == 2 ? 480 : sMac->h));
    sTube.pixelSize = (short)(mode == 2 ? 8 : sMac->depth);
}

DMDisplayModeListIteratorUPP NewDMDisplayModeListIteratorUPP(DMDisplayModeListIteratorUPP each)
{
    if (sFailAt > 0 && --sFailAt == 0) return NULL;
    sLive++;
    return each;
}

void DisposeDMDisplayModeListIteratorUPP(DMDisplayModeListIteratorUPP each) { CHECK(each != NULL); sLive--; }
OSErr DMGetDisplayIDByGDevice(GDHandle d, DisplayIDType *id, Boolean fail) { CHECK(d == &sDeviceAt && !fail); *id = 9; return noErr; }

OSErr DMNewDisplayModeList(DisplayIDType id, unsigned long flags, unsigned long reserved,
                           DMListIndexType *n, DMListType *list)
{
    CHECK(id == 9 && !flags && !reserved);
    if (sNoList) return -1;
    *n = 5;
    *list = (DMListType)New(1);
    return (OSErr)(*list ? noErr : -108);
}

OSErr DMDisposeList(DMListType list) { Gone(list); return noErr; }

/* Five sizes: one without depths, one unknown, 800 x 600, 640 x 480 in too few
 * colours, in 256 */
OSErr DMGetIndexedDisplayModeFromList(DMListType list, DMListIndexType i, unsigned long flags,
                                      DMDisplayModeListIteratorUPP each, void *user)
{
    static VPBlock four = { 4 }, eight = { 8 };
    static VDSwitchInfoRec wrong = { 0x80, 66 }, right = { 0x83, 2 }, low = { 0x83, 67 };
    static DMDepthInfoRec few[2], many[3], other[1];
    static DMDepthInfoBlockRec fewIs = { 2, few }, manyIs = { 3, many }, otherIs = { 1, other };
    static VDResolutionInfoRec large = { 800, 600 }, wide = { 640, 400 }, want = { 640, 480 };
    DMDisplayModeListEntryRec e;

    CHECK(list && i < 5 && !flags);
    if (sBackwards) i = 4 - i;
    few[0].depthSwitchInfo = many[1].depthSwitchInfo = &wrong;
    few[0].depthVPBlock = many[1].depthVPBlock = &four;
    few[1].depthSwitchInfo = NULL;              /* a driver that says little */
    few[1].depthVPBlock = &eight;
    many[0].depthSwitchInfo = &wrong;
    many[0].depthVPBlock = NULL;
    many[2].depthSwitchInfo = &right;
    many[2].depthVPBlock = &eight;
    if (sBackwards) {                           /* the first of the depths */
        many[0] = many[2];
        many[2] = many[1];
    }
    other[0].depthSwitchInfo = &low;
    other[0].depthVPBlock = &eight;
    e.displayModeResolutionInfo = i == 1 ? NULL : i == 0 || i >= 3 ? &want : &large;
    e.displayModeDepthBlockInfo = i == 0 ? NULL : i == 3 ? &fewIs : i == 2 ? &otherIs : &manyIs;
    if (i == 2) {
        (*each)(user, i, &e);
        e.displayModeResolutionInfo = &wide;
    }
    (*each)(user, i, &e);
    return noErr;
}

OSErr DMCheckDisplayMode(GDHandle d, unsigned long data, unsigned long mode,
                         unsigned long *flags, unsigned long reserved, Boolean *ok)
{
    CHECK(d == &sDeviceAt && !reserved && data == 2 && mode == 0x83);
    *flags = sMac->safe ? 1 : 0;
    *ok = true;
    return noErr;
}

OSErr DMGetDisplayMode(GDHandle d, VDSwitchInfoPtr mode)
{
    CHECK(d == &sDeviceAt);
    mode->csMode = 0x82;
    mode->csData = (unsigned long)sMode;
    return noErr;
}

static int sSets;               /* the monitor goes black for a moment each time */
OSErr DMSetDisplayMode(GDHandle d, unsigned long data, unsigned long *depth,
                       unsigned long mode, Handle state)
{
    CHECK(d == &sDeviceAt && mode && !state && *depth == (data == 2 ? 0x83UL : 0x82UL));
    if (sSetFails) return -1;
    sSets++;
    Set_Mode((short)data);
    return noErr;
}

#ifdef __ppc__
static int sNoLibrary, sStripAsked;

static int Named(const unsigned char *name, const char *want)
{
    return strlen(want) == name[0] && !memcmp(name + 1, want, name[0]);
}

OSErr GetSharedLibrary(ConstStr63Param name, OSType arch, int flags, CFragConnectionID *id,
                       Ptr *entry, Str255 why)
{
    (void)entry;
    (void)why;
    CHECK(arch == kPowerPCCFragArch && flags == kReferenceCFrag);
    *id = Named(name, "DisplayLib") ? 1 : Named(name, "ControlStripLib") ? 2 : 0;
    CHECK(*id != 0);
    sStripAsked += *id == 2;
    return (OSErr)(sNoLibrary ? -2804 : noErr);
}

OSErr FindSymbol(CFragConnectionID id, ConstStr255Param name, Ptr *at, CFragSymbolClass *kind)
{
    static const struct { int id; const char *name; void *call; } kCall[6] = {
        { 1, "DMGetDisplayMode", (void *)DMGetDisplayMode },
        { 1, "DMNewDisplayModeList", (void *)DMNewDisplayModeList },
        { 1, "DMGetIndexedDisplayModeFromList", (void *)DMGetIndexedDisplayModeFromList },
        { 1, "DMDisposeList", (void *)DMDisposeList },
        { 2, "SBIsControlStripVisible", (void *)SBIsControlStripVisible },
        { 2, "SBShowHideControlStrip", (void *)SBShowHideControlStrip }
    };
    int i;

    *kind = 0;
    if (sFailAt > 0 && --sFailAt == 0) return -2802;
    for (i = 0; i < 6; i++)
        if (kCall[i].id == id && Named(name, kCall[i].name)) {
            *at = (Ptr)kCall[i].call;
            return noErr;
        }
    CHECK(i < 6);                       /* a name the library has */
    return -2802;
}
#endif

/* ---- Before and after ---- */

static struct Region sGreyWas;

static void Switch_On(const Machine *m)
{
    sMac = m;
    sBar = BAR;
    sPointer = 0;
    sLockState = 5;
    sStrip = m->strip;
    sDevice.gdPMap = &sTubeAt;
    sTube.pmTable = &sTubeColoursAt;
    sTubeColours.ctSeed = 77;
    sTubeColours.ctSize = 255;
    memset(sTubeColours.ctTable, 0x33, 256 * sizeof(ColorSpec));
    Set_Mode(1);
    qd.screenBits.baseAddr = (Ptr)sGlass;
    qd.screenBits.rowBytes = (short)(m->w / 8);
    qd.screenBits.bounds = sDevice.gdRect;
    memset(&sGreyIs, 0, sizeof(sGreyIs));
    Fill_Rgn(LMGetGrayRgn(), 0, BAR, m->w, m->h);
    sGreyIs.at[m->h / 2 - 1][0] = 0;            /* round corners */
    sGreyWas = sGreyIs;
    memset(sGlass, 0x55, sizeof(sGlass));
}

static int As_It_Was(void)
{
    return sBar == BAR && sPointer == 0 && sStrip == sMac->strip && sMode == 1
        && sLive == 0 && sLockState == 5 && !memcmp(&sGreyIs, &sGreyWas, sizeof(sGreyIs));
}

/* ---- The tests ---- */

static short sX, sY;            /* the picture's place on the screen */

/* The rectangle is on the glass as in the picture. */
static int Same(const GkPic *p, int x, int y, int w, int h)
{
    int i, j, bad = 0;

    for (j = y; j < y + h; j++)
        for (i = x; i < x + w; i++) {
            const unsigned char *row = p->bits + j * (long)p->rowBytes;

            bad += Seen(sX + i, sY + j) != Dot(row, i, p->deep);
        }
    return !bad;
}

/* A pointer beside or in an area of 16 x 2 dots; whether that hides it */
static void By_The_Pointer(void)
{
    static const struct { short x, y, hides; } kAt[] = {
        { 0, 0, 1 }, { 16 + 31, 0, 1 }, { 16 + 32, 0, 0 }, { -16 - 31, 0, 1 }, { -16 - 32, 0, 0 },
        { 0, 1, 1 }, { 0, 2, 0 }, { 0, -15, 1 }, { 0, -16, 0 }
    };
    int i;

    for (i = 0; i < 9; i++) {
        SetRect(&sDrawn, (short)(sX + 64 + kAt[i].x), (short)(sY + 50 + kAt[i].y),
                (short)(sX + 80 + kAt[i].x), (short)(sY + 66 + kAt[i].y));
        sShields = sHeld = 0;
        GkScreen_Touched(64, 50, 16, 2);
        GkScreen_Show();
        CHECK(sShields == kAt[i].hides && sPointer == 0 && sHeld == 1 && !sBusy);
        if (!sShields) continue;
        CHECK(sShielded.left == sX + 64 && sShielded.top == sY + 50);
        CHECK(sShielded.right == sX + 80 && sShielded.bottom == sY + 52);
    }
    SetRect(&sDrawn, (short)(sX + 64), (short)(sY + 50), (short)(sX + 80), (short)(sY + 66));
    GkScreen_Pointer(0);
    sShields = 0;
    GkScreen_Touched(64, 50, 16, 2);
    GkScreen_Show();
    CHECK(!sShields);
    GkScreen_Pointer(1);
}

static void Showing(GkPic *p, int direct)
{
    int y;

    for (y = 0; y < p->h; y++)
        memset(p->bits + y * (long)p->rowBytes, (y * 37 + 1) & 0xFF, (size_t)(p->deep ? p->w : p->w / 8));
    if (direct) {
        CHECK(Same(p, 0, 0, p->w, p->h));
        GkScreen_Touched(0, 0, 100, 100);
        GkScreen_Show();
        CHECK(!sCopies && !sShields);
        return;
    }
    CHECK(!Same(p, 64, 50, 16, 2));
    GkScreen_Touched(64, 50, 16, 2);
    GkScreen_Show();
    CHECK(Same(p, 64, 50, 16, 2) && !Same(p, 0, 52, p->w, 2) && !Same(p, 0, 48, p->w, 2));
    CHECK(!Same(p, 48, 50, 16, 2) && !Same(p, 80, 50, 16, 2));
    if (!sMac->quickdraw) By_The_Pointer();
    GkScreen_Touched(0, 0, p->w, p->h);
    GkScreen_Show();
    CHECK(Same(p, 0, 0, p->w, p->h));
    sCopies = 0;
    GkScreen_Show();
    CHECK(!sCopies && !sSlow);
}

/* Somebody else drew last. */
static void Others_Port(void)
{
    qd.thePort = NULL;
    sFore = sBack = 0;
}

/* Another program came and drew everywhere. */
static void Away_And_Back(const GkPic *p, int direct)
{
    int hidden = sBar != BAR;

    GkScreen_Pointer(0);
    GkScreen_Pointer(0);
    CHECK(sPointer == -1);
    CHECK(!GkScreen_Covered());
    GkMac_Suspend(1);
    CHECK(GkScreen_Covered() && sPointer == 0 && sBar == BAR && sStrip == sMac->strip);
    CHECK(!memcmp(&sGreyIs, &sGreyWas, sizeof(sGreyIs)));
    memset(sGlass, 0x99, sizeof(sGlass));
    Others_Port();
    GkMac_Suspend(0);
    CHECK(!GkScreen_Covered() && (sBar != BAR) == hidden && !(hidden && sStrip));
    sShields = 0;
    CHECK(GkMac_Exposed() == direct);
    GkMac_Mend();
    if (!direct) CHECK(Same(p, 0, 0, p->w, p->h));
    else CHECK(!sShields && Black(sX + 7, sY + 2));         /* the game draws all of it */
    if (sX >= 2) CHECK(Black(sX - 2, sY));          /* black around it */
    if (sY - (hidden ? 0 : BAR) >= 2) CHECK(Black(sX, sY - 2));
}

static void In_Front(const GkPic *p)
{
    struct Window other;

    sFront = &other;
    CHECK(GkScreen_Covered());
    sFront = &sOurs;
    CHECK(!GkScreen_Covered());
    if (sMac->quickdraw) return;        /* CopyBits minds by itself */
    sOurs.visRgn[0]->at[40][40] = 0;            /* a balloon of help */
    CHECK(GkScreen_Covered());
    memset(sGlass, 0x99, sizeof(sGlass));
    (void)GkMac_Exposed();
    GkMac_Mend();
    if (!GkScreen_Direct()) CHECK(!Same(p, 0, 0, p->w, p->h));  /* not over it */
    sOurs.visRgn[0]->at[40][40] = 1;
    if (GkScreen_Direct()) return;
    GkMac_Mend();                       /* the update ends, and it is gone */
    CHECK(Same(p, 0, 0, p->w, p->h));
    memset(sGlass, 0x99, sizeof(sGlass));
    GkMac_Mend();
    CHECK(!Same(p, 0, 0, p->w, p->h));  /* once is enough */
    sFront = &other;                    /* a box of the game's over it, and then a Show */
    (void)GkMac_Exposed();
    sFront = &sOurs;
    GkScreen_Show();
    CHECK(Same(p, 0, 0, p->w, p->h));
    GkMac_Suspend(1);                   /* its window goes while another program is there */
    memset(sGlass, 0x99, sizeof(sGlass));
    (void)GkMac_Exposed();
    CHECK(!Same(p, 0, 0, p->w, p->h));
    GkMac_Suspend(0);
    CHECK(Same(p, 0, 0, p->w, p->h));
}

/* Parts of a picture that is not the platform's, which is larger than the screen's */
static void From_Its_Own(int deep)
{
    static const struct { short x, y; GkArea to; } kPart[] = {
        { 0, 0, { 0, 0, 16, 1 } }, { 48, 7, { 64, 50, 32, 20 } },
        { 16, 330, { 480, 3, 32, 10 } }, { 688, 90, { 0, 319, 16, 1 } }
    };
    static unsigned char bits[340 * 704];
    unsigned i;
    int x, y, bad = 0;

    for (i = 0; i < sizeof(bits); i++) bits[i] = (unsigned char)Roll(256);
    sFrom.bits = bits;
    sFrom.w = 704;
    sFrom.h = 340;
    sFrom.deep = (short)deep;
    sFrom.rowBytes = (short)(deep ? 704 : 88);
    sSlow = 0;
    Others_Port();
    for (i = 0; i < 4; i++) {
        const GkArea *to = &kPart[i].to;

        GkScreen_Show_From(&sFrom, kPart[i].x, kPart[i].y, to);
        for (y = 0; y < to->h; y++)
            for (x = 0; x < to->w; x++) {
                const unsigned char *row = bits + (kPart[i].y + y) * (long)sFrom.rowBytes;

                bad += Seen(sX + to->x + x, sY + to->y + y) != Dot(row, kPart[i].x + x, deep);
            }
    }
    CHECK(!bad && !sSlow && sWorldColours.ctSeed != sTubeColours.ctSeed);
    sCopies = 0;
    CHECK(GkMac_Exposed() == 1 && !sCopies);    /* the game alone has it now */
    sFrom.bits = NULL;
}

/* The place is black, not white, until the game shows something. */
static void Black_At_First(int direct)
{
    const int x = sX + 100, y = sY + 101;

    CHECK(direct ? Seen(x, y) == (0x55 >> (7 - (x & 7)) & 1) : Black(x, y));
}

static void One(const Machine *m, int direct)
{
    GkPic pic;
    Point p;

    Switch_On(m);
    sSlow = sCopies = sShields = 0;
    CHECK(Open(direct, &pic));
    CHECK(pic.deep == m->big && sDevice.gdRect.right == m->wAfter);
    CHECK(pic.w == (m->big ? 640 : 512) && pic.h == (m->big ? 480 : 320));
    CHECK(GkScreen_Direct() == (direct && !m->quickdraw));
    CHECK(pic.rowBytes == (m->big ? 656 : GkScreen_Direct() ? m->w / 8 : 64));
    CHECK((sBar == 0) == m->big && GkMac_Window() == &sOurs);
    CHECK(sStrip == (m->strip && !m->big));
    p.h = p.v = 0;
    Others_Port();
    GkMac_ToPicture(&p);
    sX = (short)-p.h;
    sY = (short)-p.v;
    CHECK(sX >= 0 && sX % 16 == 0 && sY >= sBar && sY + pic.h <= sDevice.gdRect.bottom);
    CHECK(abs(2 * sX + pic.w - sDevice.gdRect.right) <= 32);    /* in the middle */
    CHECK(abs(2 * sY + pic.h - sDevice.gdRect.bottom - sBar) <= 1);
    Others_Port();
    GkMac_Mouse(&p);
    CHECK(p.h == 300 - sX && p.v == 200 - sY);
    Others_Port();
    Black_At_First(GkScreen_Direct());
    Showing(&pic, GkScreen_Direct());
    Away_And_Back(&pic, GkScreen_Direct());
    In_Front(&pic);
    From_Its_Own(pic.deep);
    GkScreen_Pointer(0);
    GkScreen_Close();
    CHECK(As_It_Was() && !GkScreen_Direct());
}

static unsigned char sEvening[256][3];

static const unsigned char (*Evening(void))[3]
{
    int i;

    for (i = 0; i < 256; i++) {
        sEvening[i][0] = (unsigned char)(255 - i);
        sEvening[i][1] = (unsigned char)i;
        sEvening[i][2] = 9;
    }
    return (const unsigned char (*)[3])sEvening;
}

/* The n-th thing that is asked for is not to be had, for every n. */
static void Without_Memory(const Machine *m, int direct)
{
    GkPic pic;
    int n, refused = 0;

    for (n = 1; n < 100; n++) {
        Switch_On(m);
        sFailAt = n;
        if (Open(direct, &pic)) {
            CHECK(pic.bits != NULL && GkMac_Window() == &sOurs);
            GkScreen_Colours(Evening());        /* without a palette too */
            GkScreen_Show();
            GkScreen_Close();
        } else {
            refused++;
        }
        CHECK(As_It_Was());
        if (sFailAt > 0) break;
    }
    CHECK(refused > 0 && n < 100);
    sFailAt = 0;
}

/* A game without colours has the small picture on a colour Mac too, and the
 * monitor and the menu bar are left alone. */
static void No_Colours(void)
{
    GkScreenAsk ask;
    GkPic p;

    Switch_On(&kMachine[7]);
    ask.title = "Test";
    ask.colours = NULL;
    ask.direct = 1;
    CHECK(GkScreen_Open(&ask, &p));
    CHECK(!GkScreen_Why()[0]);
    CHECK(!p.deep && p.w == GK_SMALL_W && p.h == GK_SMALL_H && !GkScreen_Direct());
    CHECK(sMode == 1 && sBar == BAR);
    sX = 160;
    sY = (short)(BAR + (624 - BAR - 320) / 2);
    sShields = sSlow = 0;
    Showing(&p, 0);
    GkScreen_Close();
}

/* The picture's colours are those that were asked for. */
static void Colours(void)
{
    const ColorTable *t;
    GkPic pic;
    int i, bad = 0;

    Switch_On(&kMachine[4]);
    CHECK(Open(0, &pic));
    CHECK(GetGWorldPixMap(&sWorldIs) != &sPixelsAt);    /* what nobody may call */
    t = *sPixels.pmTable;
    CHECK(t->ctSeed > 5000 && t->ctSize == 255);
    for (i = 0; i < 256; i++) {
        const ColorSpec *c = &t->ctTable[i];

        bad += c->value != i || c->rgb.red != sColours[i][0] * 257
            || c->rgb.green != sColours[i][1] * 257 || c->rgb.blue != sColours[i][2] * 257;
    }
    CHECK(!bad);
    GkScreen_Close();
}

/* Evening falls: the picture's numbers get other colours with the next Show. In 256
 * colours nothing is copied for it, else all is. */
static void Other_List(void)
{
    GkPic pic;
    long seed;
    int i, bad = 0;

    Switch_On(&kMachine[4]);
    CHECK(Open(0, &pic));
    sX = sY = 0;
    GkScreen_Touched(0, 0, 640, 480);
    GkScreen_Show();
    seed = sWorldColours.ctSeed;
    sSet = sCopies = sSlow = 0;
    GkScreen_Colours(Evening());
    memset(sEvening, 0, sizeof(sEvening));      /* it was copied */
    GkMac_Suspend(1);
    GkScreen_Show();                            /* another program's colours are left alone */
    CHECK(!sSet);
    GkMac_Suspend(0);
    GkScreen_Show();
    CHECK(sSet == 1 && !sCopies && sNow == NULL && sLockState == 5);
    CHECK(!memcmp(&sPalette.ctTable, &sTubeColours.ctTable, sizeof(sPalette.ctTable)));
    for (i = 0; i < 256; i++) {
        const RGBColor *seen = &sTubeColours.ctTable[i].rgb, *ours = &sWorldColours.ctTable[i].rgb;

        bad += seen->red != (255 - i) * 257 || seen->green != i * 257 || seen->blue != 9 * 257;
        bad += memcmp(seen, ours, sizeof(*seen)) != 0;
    }
    CHECK(!bad && sWorldColours.ctSeed > seed);         /* the system must look again */
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    CHECK(sSet == 1 && sCopies == 1 && !sSlow);
    GkScreen_Colours(Evening());
    GkScreen_Close();
    CHECK(As_It_Was());
    Switch_On(&kThousands);
    CHECK(Open(0, &pic));
    sSet = sCopies = 0;
    GkScreen_Show();
    CHECK(!sCopies);
    memset(pic.bits, 5, 480L * pic.rowBytes);
    GkScreen_Colours(Evening());
    GkScreen_Show();
    CHECK(!sSet && sCopies == 1 && Same(&pic, 0, 0, 640, 480));
    GkScreen_Show();
    CHECK(sCopies == 1);
    GkScreen_Close();
}

/* A window's name has 255 letters at most. */
static void Long_Title(void)
{
    static char title[301];
    GkPic pic;

    memset(title, 'x', 300);
    sTitle = title;
    Switch_On(&kMachine[0]);
    CHECK(Open(0, &pic));
    GkScreen_Close();
    sTitle = "Test";
}

/* Other colours, and the screen has the number that it had */
static void Same_Seed(void)
{
    GkPic pic;
    long seed;

    Switch_On(&kMachine[4]);
    CHECK(Open(0, &pic));
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    seed = sTubeColours.ctSeed;
    GkMac_Suspend(1);
    GkScreen_Colours(Evening());                /* the screen's stay as they are */
    sSlow = 0;
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    CHECK(sTubeColours.ctSeed == seed && sSlow == 1);
    GkMac_Suspend(0);
    GkScreen_Close();
}

/* What a game gives as yes need not be 1. */
static void Any_Yes(void)
{
    GkPic pic;

    Switch_On(&kMachine[4]);
    CHECK(Open(0, &pic));
    CHECK(GkScreen_Pointer(2) == 1 && GkScreen_Pointer(4) == 1 && GkScreen_Pointer(0) == 1);
    CHECK(sPointer == -1);
    GkScreen_Close();
    CHECK(sPointer == 0);
}

/* No room for the picture, or none that stays in its place */
static void No_Room(void)
{
    static const Machine narrow = { "a narrow one", 320, 400, 1, 0, 0, 0, 0, 0, 320, 0 };
    GkPic pic;

    Switch_On(&kMachine[4]);
    sUnlockable = 1;
    CHECK(!Open(0, &pic) && As_It_Was() && strstr(GkScreen_Why(), "memory"));
    sUnlockable = 0;
    Switch_On(&narrow);
    CHECK(!Open(1, &pic) && sLive == 0);
    Switch_On(&kMachine[0]);
    sBar = 23;                          /* a system with a higher menu bar */
    CHECK(!Open(1, &pic) && sLive == 0 && !GkScreen_Direct());
    CHECK(strstr(GkScreen_Why(), "340") != NULL);
    Switch_On(&kMachine[0]);
    CHECK(Open(0, &pic) && !GkScreen_Why()[0]); /* what was then is no longer so */
    GkScreen_Close();
    Switch_On(&kMachine[3]);            /* a Mac II with System 6 */
    CHECK(Open(0, &pic) && !pic.deep && strstr(GkScreen_Why(), "32-Bit QuickDraw"));
    GkScreen_Close();
    Switch_On(&kMachine[2]);            /* a Color Classic */
    CHECK(Open(0, &pic) && !pic.deep && strstr(GkScreen_Why(), "640 x 480"));
    GkScreen_Close();
}

/* System 6 before 6.0.4 has no Gestalt: black and white, and a Mac II's screen is
 * not taken for memory of 1 bit a pixel. */
static void Before_Gestalt(void)
{
    GkPic pic;

    sNoGestalt = 1;
    Switch_On(&kMachine[3]);
    CHECK(Open(1, &pic) && !pic.deep && !GkScreen_Direct() && sBar == BAR);
    CHECK(strstr(GkScreen_Why(), "32-Bit QuickDraw") != NULL);
    GkScreen_Close();
    Switch_On(&kMachine[0]);
    CHECK(Open(1, &pic) && !pic.deep && GkScreen_Direct());
    GkScreen_Close();
    Switch_On(&kMachine[7]);
    CHECK(GkFull_Enter() == GK_FULL_NONE && sMode == 1 && sStrip);
    GkFull_Leave();
    CHECK(As_It_Was());
    sNoGestalt = 0;
}

/* What the player can do for the colours */
static void Hints(void)
{
    GkPic pic;

    Switch_On(&kMachine[5]);
    CHECK(Open(0, &pic) && !pic.deep && strstr(GkScreen_Why(), "256 colours: now"));
    GkScreen_Close();
    Switch_On(&kSixteen);
    CHECK(Open(0, &pic) && pic.deep && strstr(GkScreen_Why(), "256 colours: now"));
    GkScreen_Close();
    Switch_On(&kThousands);
    CHECK(Open(0, &pic) && pic.deep);
#ifdef __ppc__
    CHECK(!GkScreen_Why()[0]);
#else
    CHECK(strstr(GkScreen_Why(), "256 colours: that"));
#endif
    GkScreen_Close();
    Switch_On(&kMachine[8]);            /* it was set to 256 */
    CHECK(Open(0, &pic) && !GkScreen_Why()[0]);
    GkScreen_Close();
}

/* Black and white once more in the list, as two games have them: still quick */
static void Black_Twice(void)
{
    GkScreenAsk ask;
    GkPic pic;
    int i, zeros = 0;

    Switch_On(&kMachine[4]);
    memset(sColours[0], 255, 3);
    memset(sColours[1], 0, 3);
    memset(sColours[254], 255, 3);
    memset(sColours[255], 0, 3);
    memset(sColours[20], 0, 3 * 8);             /* a game had nine */
    ask.title = "Test";
    ask.colours = (const unsigned char (*)[3])sColours;
    ask.direct = 0;
    CHECK(GkScreen_Open(&ask, &pic) && !GkScreen_Why()[0]);
    for (i = 1; i < 255; i++) zeros += sTubeColours.ctTable[i].rgb.red == 0 && sPalette.ctTable[i].rgb.red == 1;
    CHECK(zeros == 9);
    sSlow = 0;
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    CHECK(!sSlow);
    CHECK(sPalette.ctTable[0].rgb.red == 65535 && sPalette.ctTable[255].rgb.red == 0);
    CHECK(sPalette.ctTable[1].rgb.red == 1 && sPalette.ctTable[1].rgb.green == 0);
    CHECK(sTubeColours.ctTable[254].rgb.red == 65534 && sTubeColours.ctTable[254].rgb.green == 65535);
    GkScreen_Colours(ask.colours);              /* these the screen has as we say them */
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    CHECK(!sSlow && sTubeColours.ctTable[20].rgb.red == 1);
    ActivatePalette(&sOurs);                    /* back from another program */
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    CHECK(!sSlow && sTubeColours.ctTable[20].rgb.red == 0);
    GkScreen_Close();
}

/* The screen's 256 colours are another program's: CopyBits has to look. */
static void Other_Colours(void)
{
    GkPic pic;
    long seed;
    int i;

    Switch_On(&kMachine[4]);
    CHECK(Open(0, &pic));
    seed = (**sPixels.pmTable).ctSeed;
    sSlow = 0;
    GkScreen_Touched(0, 0, 16, 16);
    GkScreen_Show();
    CHECK(sSlow == 0 && (**sPixels.pmTable).ctSeed == seed);
    for (i = 0; i < 4; i++) {           /* one part of one colour, the last or the first */
        RGBColor *c = &sTubeColours.ctTable[i & 1 ? 0 : 255].rgb;
        unsigned short *part = i == 0 ? &c->red : i == 1 ? &c->green : &c->blue;

        *part ^= 0x100;
        sTubeColours.ctSeed++;
        GkScreen_Touched(0, 0, 16, 16);
        GkScreen_Show();
        CHECK(sSlow == i + 1);
        *part ^= 0x100;
    }
    GkScreen_Close();
}

/* The menu bar at the upper edge of a page that is not busy */
static void Bar_Comes(void)
{
    GkPic pic;

    Switch_On(&kMachine[4]);
    sStrip = 1;
    CHECK(Open(0, &pic) && !sStrip);
    GkMac_Bar(0);
    sMouseV = 1;
    GkMac_Bar(0);
    CHECK(sBar == 0);
    sMouseV = 0;
    GkMac_Bar(1);                       /* in play */
    CHECK(sBar == 0);
    sButton = 1;                        /* something is dragged there */
    GkMac_Bar(0);
    CHECK(sBar == 0);
    sButton = 0;
    GkScreen_Pointer(0);                /* a game without the mouse */
    GkMac_Bar(0);
    CHECK(sBar == 0);
    GkScreen_Pointer(1);
    Others_Port();
    GkMac_Bar(0);
    CHECK(sBar == BAR && !sStrip);
    sMouseV = BAR;
    GkMac_Bar(0);
    CHECK(sBar == BAR);
    GkMac_Suspend(1);
    CHECK(sBar == BAR && sStrip);       /* all is the other program's */
    sMouseV = 200;
    GkMac_Bar(0);
    CHECK(sBar == BAR);
    GkMac_Suspend(0);
    CHECK(sBar == 0 && !sStrip);
    sMouseV = 0;
    GkMac_Bar(0);
    sButton = 1;
    GkMac_Bar(1);                       /* play begins, with a click */
    CHECK(sBar == 0);
    sButton = 0;
    GkMac_Bar(0);
    sMouseV = BAR + 1;
    GkMac_Bar(0);
    CHECK(sBar == 0);
    sMouseV = 200;
    GkScreen_Close();
    GkMac_Bar(0);
    CHECK(sStrip && sBar == BAR);
    Switch_On(&kMachine[0]);
    CHECK(Open(0, &pic));
    Others_Port();
    GkMac_Bar(0);                       /* it is always there */
    CHECK(sBar == BAR && qd.thePort == NULL);
    GkScreen_Close();
}

/* The Control Strip comes up while the game runs: with the next whole page it
 * goes. */
static void Strip_Comes(void)
{
    GkPic pic;

    Switch_On(&kMachine[4]);
    sStrip = 0;
    CHECK(Open(0, &pic) && !sStrip);
    sStrip = 1;
    GkScreen_Touched(0, 0, 640, 300);
    GkScreen_Show();
    CHECK(sStrip);
    GkScreen_Touched(0, 0, 640, 480);
    GkScreen_Show();
    CHECK(!sStrip);
    GkScreen_Close();
    CHECK(sStrip && As_It_Was());
}

/* gk_full.h for a game with windows of its own */
static void Full(void)
{
    static struct Region vis, cont, *visAt = &vis, *contAt = &cont;
    int i, drawn, sets;

    sOurs.visRgn = &visAt;              /* a window over all of the screen */
    sOurs.contRgn = &contAt;
    memset(&cont, 1, sizeof(cont));
    sOurs.portBits.bounds.left = sOurs.portBits.bounds.top = 0;
    sFront = &sOurs;
    for (i = 2; i < MACHINES; i++) {
        sBackwards = !sBackwards;
        Switch_On(&kMachine[i]);
        sPainted = 0;
        CHECK(GkFull_Enter() == kMachine[i].size && sBar == 0 && !sStrip);
        CHECK(sPainted == 1 && sOurs.visRgn[0]->at[0][5]);
        CHECK(sGreyIs.at[0][0] && sGreyIs.at[5][100]);
        drawn = sBarDrawn;
        GkFull_MenuBar(1);
        GkFull_MenuBar(2);              /* any number but 0 is yes */
        GkFull_MenuBar(0);
        drawn = sBarDrawn;
        GkFull_MenuBar(4);
        CHECK(sBar == BAR && sBarDrawn == drawn + 1 && sStrip == kMachine[i].strip);
        GkFull_MenuBar(0);
        GkFull_Leave();
        CHECK(As_It_Was() && sTrap == &sExit);
        (void)GkFull_Enter();
        ExitToShell();                  /* without a word */
        CHECK(As_It_Was() && sExits == i - 1);
        sets = sSets;
        GkFull_Leave();                 /* once more does nothing */
        CHECK(As_It_Was() && sSets == sets);
    }
    Switch_On(&kMachine[7]);
    sSetFails = 1;
    CHECK(GkFull_Enter() == GK_FULL_FAILED && sBar == 0);
    sSetFails = 0;
    GkFull_Leave();
    sNoList = 1;
    CHECK(GkFull_Enter() == GK_FULL_NONE);
    sNoList = 0;
    GkFull_Leave();
    CHECK(As_It_Was());
    Switch_On(&kMachine[6]);
    sNoStrip = 1;
    CHECK(GkFull_Enter() == GK_FULL_NONE);
    GkFull_Leave();
    sNoStrip = 0;
    Switch_On(&kMachine[7]);
}

#ifdef __ppc__
/* First of all: what is there once is not looked for again. */
static void No_Library(void)
{
    Switch_On(&kMachine[7]);
    sNoLibrary = 1;
    CHECK(GkFull_Enter() == GK_FULL_NONE && sStrip);
    GkFull_Leave();
    CHECK(As_It_Was());
    sNoLibrary = 0;
}
#endif

TESTS(Mac_Screen)
{
    int i;

#ifdef __ppc__
    No_Library();
#endif
    for (i = 0; i < MACHINES; i++) One(&kMachine[i], 0);
    One(&kMachine[0], 1);
    One(&kMachine[1], 1);
    One(&kMachine[4], 1);               /* only a black and white one does it */
    Without_Memory(&kMachine[0], 0);
    Without_Memory(&kMachine[0], 1);
    Without_Memory(&kMachine[4], 0);
    Without_Memory(&kMachine[7], 0);
    Colours();
    Other_List();
    No_Colours();
    No_Room();
    Hints();
    Before_Gestalt();
    Same_Seed();
    Any_Yes();
    Long_Title();
    Black_Twice();
    Other_Colours();
    Strip_Comes();
    Bar_Comes();
    Full();
#ifdef __ppc__
    CHECK(sStripAsked == 2);            /* in vain, then once for all of them */
#endif
}
