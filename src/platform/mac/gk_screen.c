/* gk_screen.c -- see gk_screen.h. From Crown and Tusk mac/video.c c1dbaad and
 * Deep Ping mac/video.c 7e38ec0; the look at the visible region from FuseBots
 * src/renderer.c. The palette and the colour table's seed are used so that
 * CopyBits need not translate colours. */
#include <Events.h>
#include <Gestalt.h>
#include <LowMem.h>
#include <Memory.h>
#include <Menus.h>
#include <Palettes.h>
#include <QDOffscreen.h>
#include <Quickdraw.h>
#include <string.h>
#include "gk_bits1.h"
#include "gk_dirty.h"
#include "gk_full.h"
#include "gk_mac.h"
#include "gk_screen.h"

#define PLAIN_BOX 2

static WindowPtr sWindow;
static GkPic sPic;
static GkDirty sChanged;
static short sColourQD;
static short sLeft, sTop;       /* of the picture in the window */
static short sAway, sHidden;    /* the program; the pointer */
static short sPassed;           /* some of the screen did not come out of sPic */
static short sHoles;            /* an update came, and is not mended yet */

/* one of these: a colour picture, a black and white one for CopyBits, or the
 * screen's own memory with or without sPic a buffer before it */
static GWorldPtr sWorld;
static Ptr sBuffer;
static unsigned char *sGlass;
static RgnHandle sWhole;        /* what is seen of the window with none before it */

static const char *sWhy = "", *sHint;
static CTabHandle sColours;
static PaletteHandle sPalette;
static short sOthers;           /* colours the screen has not got yet */

WindowPtr GkMac_Window(void) { return sWindow; }
int GkScreen_Direct(void) { return sGlass != NULL && sPic.bits == sGlass; }

/* ---- Opening ---- */

typedef const unsigned char (*Colours)[3];

/* The Palette Manager leaves an entry of the screen alone that is to be black or
 * white, but for the first and the last: with one such colour more in a game's
 * list all of CopyBits was translated, 20 times slower. One 65,536th of red
 * beside it nobody sees, and the system takes it. */
static long sSeen;              /* the screen's colours that ours were compared with */

static void Set_Colours(Colours rgb)
{
    ColorTable *t = *sColours;
    short i;

    sSeen = 0;                  /* mull-ignore: cxx_assign_const, no list has the number 1 either */
    for (i = 0; i < 256; i++) {                 /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
        ColorSpec *c = &t->ctTable[i];
        const short all = (short)(rgb[i][0] + rgb[i][1] + rgb[i][2]);

        c->value = i;
        c->rgb.red = (unsigned short)(rgb[i][0] * 257U);
        c->rgb.green = (unsigned short)(rgb[i][1] * 257U);
        c->rgb.blue = (unsigned short)(rgb[i][2] * 257U);
        if (i < 255 && all == 0) c->rgb.red = 1;
        if (i > 0 && all == 3 * 255) c->rgb.red--;
    }
}

/* The system's own call for this gives a wrong one up to 32-Bit QuickDraw 1.2, so
 * with every System 6 that has colours: the health rules allow it nowhere. */
static PixMapHandle World_Map(void)
{
    return sWorld->portPixMap;
}

static int Open_World(Colours rgb)
{
    Rect r;
    PixMapHandle pm;

    SetRect(&r, 0, 0, GK_BIG_W, GK_BIG_H);
    sColours = (CTabHandle)NewHandleClear(
        (long)sizeof(ColorTable) + 255L * (long)sizeof(ColorSpec));
    if (sColours == NULL) return 0;
    (**sColours).ctSeed = GetCTSeed();
    (**sColours).ctSize = 255;
    Set_Colours(rgb);
    if (NewGWorld(&sWorld, 8, &r, sColours, NULL, 0) != noErr
        || sWorld == NULL) return 0;
    pm = World_Map();
    if (!LockPixels(pm)) return 0;
    sPic.bits = (unsigned char *)GetPixBaseAddr(pm);
    sPic.rowBytes = (short)((**pm).rowBytes & 0x3FFF);
    sPalette = NewPalette(256, sColours, pmTolerant + pmExplicit, 0);
    return 1;
}

static int Open_Buffer(void)
{
    sBuffer = NewPtrClear((long)(GK_SMALL_W / 8) * GK_SMALL_H);
    sPic.bits = (unsigned char *)sBuffer;
    sPic.rowBytes = GK_SMALL_W / 8;
    return sBuffer != NULL;
}

/* A plain black and white Mac: its screen is memory like any other. */
static void Find_Glass(const Rect *all)
{
    const BitMap *screen = &qd.screenBits;

    sGlass = (unsigned char *)screen->baseAddr
           + (long)(all->top + sTop) * screen->rowBytes + (sLeft >> 3);
}

static int Open_Window(const char *title, const Rect *all)
{
    Str255 name;
    short n;

    for (n = 0; n < 255 && title[n]; n++) name[n + 1] = (unsigned char)title[n];
    name[0] = (unsigned char)n;
    if (sColourQD) sWindow = NewCWindow(NULL, all, name, false, PLAIN_BOX,
                                        (WindowPtr)-1L, false, 0);
    else sWindow = NewWindow(NULL, all, name, false, PLAIN_BOX,
                             (WindowPtr)-1L, false, 0);
    if (sWindow == NULL) return 0;
    ShowWindow(sWindow);
    SelectWindow(sWindow);
    SetPort(sWindow);
    if (sPalette) {
        SetPalette(sWindow, sPalette, true);
        ActivatePalette(sWindow);
    }
    /* white until the game has its first picture ready, for seconds, else */
    if (!GkScreen_Direct()) PaintRect(&sWindow->portRect);
    return 1;
}

/* Not a plain rectangle: the desktop of a Mac SE has round corners. */
static void Find_Whole(void)
{
    Point at;

    sWhole = NewRgn();
    if (sWhole == NULL) return;
    at.h = at.v = 0;
    GlobalToLocal(&at);
    SectRgn(((WindowPeek)sWindow)->contRgn, LMGetGrayRgn(), sWhole);
    OffsetRgn(sWhole, at.h, at.v);
}

/* Bits a pixel of a monitor that has room for the large picture, else 0 */
static short Big_Depth(void)
{
    const GDHandle main = GetMainDevice();      /* its top left is 0, 0 */

    if ((**main).gdRect.right < GK_BIG_W || (**main).gdRect.bottom < GK_BIG_H) return 0;
    return (**(**main).gdPMap).pixelSize;
}

/* What the player can do about the colours, "" if nothing. A 68020 took 336 ms to
 * turn a frame into thousands, and 45 to copy it. */
static const char *Hint(long quickdraw)
{
    const short depth = Big_Depth();

    if (quickdraw < gestalt32BitQD) return "Black and white: colours need System 7 or 32-Bit QuickDraw.";
    if (depth > 0 && depth < 8) return "Set the monitor to 256 colours: now it shows fewer.";
#if !defined(__powerpc__) && !defined(__ppc__)
    if (depth > 8) return "Set the monitor to 256 colours: that is much faster.";
#endif
    return "";
}

/* The picture in the middle of the window, on a word of it */
static void Place(const Rect *all)
{
    sLeft = (short)(((all->right - sPic.w) / 2) & ~15);
    sTop = (short)((all->bottom - all->top - sPic.h) / 2);
}

/* What the Mac can show, and all of its screen for the window */
static void Choose(Rect *all, int colours)
{
    const long version = GkMac_Gestalt(gestaltQuickdrawVersion);

    /* the ROM says it too, to a System 6 without Gestalt: with colours the screen may
     * have 8 bits a pixel, and is no memory for us */
    /* mull-ignore-next: cxx_ge_to_gt, the ROM of a Mac that has just that one says it */
    sColourQD = version >= gestalt8BitQD || (LMGetROM85() & 0x4000) == 0;
    sPic.deep = (short)(colours && sColourQD && version >= gestalt32BitQD && Big_Depth() > 1);
    if (sPic.deep) (void)GkFull_Enter();
    sHint = colours && sColourQD ? Hint(version) : "";
    *all = sColourQD ? (**GetMainDevice()).gdRect : qd.screenBits.bounds;
    if (!sPic.deep) all->top = (short)(all->top + GetMBarHeight());
    sPic.w = (short)(sPic.deep ? GK_BIG_W : GK_SMALL_W);
    sPic.h = (short)(sPic.deep ? GK_BIG_H : GK_SMALL_H);
}

static int Open_All(const GkScreenAsk *ask, GkPic *out)
{
    Rect all;
    Colours rgb;

    Choose(&all, ask->colours != NULL);
    rgb = sPic.deep ? ask->colours : NULL;
    sWhy = "The game needs a screen of 512 x 340.";
    if (all.bottom - all.top < sPic.h
        || all.right - all.left < sPic.w) return 0;     /* mull-ignore: cxx_sub_to_add, the left edge is 0 */
    sWhy = "There is not enough memory.";
    Place(&all);
    if (!sColourQD) Find_Glass(&all);
    if (sGlass != NULL && ask->direct) {
        sPic.bits = sGlass;
        sPic.rowBytes = qd.screenBits.rowBytes;
    } else if (!(rgb ? Open_World(rgb) : Open_Buffer())) {
        return 0;
    }
    sChanged.w = sPic.w;
    sChanged.h = sPic.h;
    *out = sPic;
    if (!Open_Window(ask->title, &all)) return 0;
    if (sGlass) Find_Whole();
    return !sGlass || sWhole != NULL;
}

int GkScreen_Open(const GkScreenAsk *ask, GkPic *out)
{
    if (Open_All(ask, out)) {
        sWhy = sHint;
        return 1;
    }
    GkScreen_Close();                   /* the menu bar, and what there was */
    return 0;
}

const char *GkScreen_Why(void) { return sWhy; }

void GkScreen_Close(void)
{
    GrafPtr none;

    (void)GkScreen_Pointer(1);
    if (sWindow) {
        GetWMgrPort(&none);             /* ours goes away with it */
        SetPort(none);
        DisposeWindow(sWindow);
        sWindow = NULL;
    }
    if (sWhole) DisposeRgn(sWhole);
    sWhole = NULL;
    if (sWorld) DisposeGWorld(sWorld);
    if (sPalette) DisposePalette(sPalette);
    if (sColours) DisposeHandle((Handle)sColours);
    if (sBuffer) DisposePtr(sBuffer);
    sWorld = NULL;
    sPalette = NULL;
    sColours = NULL;
    sBuffer = NULL;
    sGlass = NULL;
    sChanged.n = sOthers = sPassed = sHoles = 0;
    GkFull_Leave();
}

/* ---- Showing ---- */

/* The 8-bit screen holds our colours: no translation is needed. Its seed then, or
 * 0. The upper 8 bits decide, more it cannot show: System 6 makes a 0 of the 1 that
 * Set_Colours gives a second black, and all was translated, ten times as slow. */
static long Same_Colours(void)
{
    static short same;
    PixMapHandle screen = (**GetMainDevice()).gdPMap;
    CTabHandle dev;

    if ((**screen).pixelSize != 8) return 0;
    dev = (**screen).pmTable;
    if ((**dev).ctSeed != sSeen) {
        short i;

        sSeen = (**dev).ctSeed;
        same = 1;
        for (i = 0; same && i < 256; i++) {     /* mull-ignore: cxx_lt_to_le, the sanitizer stops */
            const RGBColor *a = &(**dev).ctTable[i].rgb;
            const RGBColor *b = &(**sColours).ctTable[i].rgb;

            same = ((a->red ^ b->red) | (a->green ^ b->green) | (a->blue ^ b->blue)) < 256;
        }
    }
    return same ? sSeen : 0;
}

/* A picture, sPic or one of the game's own, and how far right of and below the places
 * on the screen the dots for them are in it */
typedef struct { const GkPic *pic; short right, down; } Source;

static void Copy_Bits(const BitMap *bits, const Source *from, const GkArea *a, short n)
{
    for (; n > 0; n--, a++) {
        Rect f, t;

        SetRect(&t, a->x, a->y, (short)(a->x + a->w), (short)(a->y + a->h));
        f = t;
        OffsetRect(&f, from->right, from->down);
        OffsetRect(&t, sLeft, sTop);
        CopyBits(bits, &sWindow->portBits, &f, &t, srcCopy, NULL);
    }
}

/* Without a look at the colours where the screen has ours. Memory in steps of 16
 * bytes a row, or longs into the card ourselves, are no quicker on a Mac II. */
static void Copy_World(const Source *from, const GkArea *a, short n)
{
    PixMap map = **World_Map();         /* here CopyBits, which moves memory, finds it */
    CTabHandle table = map.pmTable;
    long seed = (**table).ctSeed, theirs = Same_Colours();

    map.baseAddr = (Ptr)from->pic->bits;
    map.rowBytes = (short)(from->pic->rowBytes | 0x8000);
    map.pmVersion = 0;                  /* an address as we use it */
    SetRect(&map.bounds, 0, 0, from->pic->w, from->pic->h);
    if (theirs) (**table).ctSeed = theirs;
    Copy_Bits((const BitMap *)&map, from, a, n);
    (**table).ctSeed = seed;    /* cppcheck-suppress[redundantAssignment,unreadVariable] ; CopyBits reads it */
}

static void Copy_Small(const Source *from, const GkArea *a, short n)
{
    BitMap map;

    map.baseAddr = (Ptr)from->pic->bits;
    map.rowBytes = from->pic->rowBytes;
    SetRect(&map.bounds, 0, 0, from->pic->w, from->pic->h);
    Copy_Bits(&map, from, a, n);
}

/* The pointer goes where an area in its way is copied, and stands still while any
 * is: the interrupt that draws it leaves it alone while CrsrBusy is set. Where it
 * is drawn the system keeps in CrsrRect. It puts back whole words around it, so
 * its way is wider. ShieldCursor gets the screen's coordinates and no offset:
 * with a wrong one the pixels behind the pointer come back stale. */
#define POINTER ((const Rect *)LowMem(0x083C))
#define AROUND  32

static void Copy_One(const Source *from, const GkArea *a, Point origin)
{
    const short row = qd.screenBits.rowBytes;
    const Rect *pointer = POINTER;
    Rect r;                     /* no SetRect, a trap: this is every cell */
    Point none;
    int near;

    r.left = (short)(origin.h + a->x);
    r.top = (short)(origin.v + a->y);
    r.right = (short)(r.left + a->w);
    r.bottom = (short)(r.top + a->h);
    LMSetCrsrBusy(1);
    near = !sHidden && r.top < pointer->bottom && r.bottom > pointer->top
        && r.left < pointer->right + AROUND && r.right > pointer->left - AROUND;
    if (near) {
        LMSetCrsrBusy(0);
        none.h = none.v = 0;
        ShieldCursor(&r, none);
    }
    GkBits1_Copy(sGlass + (long)a->y * row, row,
                 from->pic->bits + (long)(a->y + from->down) * from->pic->rowBytes
                     + (from->right >> 3), from->pic->rowBytes,
                 (short)(a->x >> 3), (short)((a->x + a->w) >> 3), a->h);
    if (near) ShowCursor();
    else LMSetCrsrBusy(0);
}

static void Copy_Glass(const Source *from, const GkArea *a, short n)
{
    Point origin;

    origin.h = sLeft;
    origin.v = sTop;
    LocalToGlobal(&origin);
    for (; n > 0; n--, a++) Copy_One(from, a, origin);
}

static void Show(const Source *from, const GkArea *a, short n)
{
    SetPort(sWindow);
    if (sGlass) {
        Copy_Glass(from, a, n);
        return;
    }
    ForeColor(blackColor);
    BackColor(whiteColor);
    if (sWorld) Copy_World(from, a, n);
    else Copy_Small(from, a, n);
}

static const Source kOurs = { &sPic, 0, 0 };

/* All of the picture after an update, sHoles. CopyBits minds what is in front, and for which part
 * the update is; for the glass it is time when nothing is there and the update is over. */
static void Mend(void)
{
    GkArea all;

    if (sGlass && GkScreen_Covered()) return;
    sHoles = 0;
    all.x = all.y = 0;
    all.w = sPic.w;
    all.h = sPic.h;
    Show(&kOurs, &all, 1);
}

void GkScreen_Show_From(const GkPic *from, short x, short y, const GkArea *to)
{
    Source s;

    s.pic = from;
    s.right = (short)(x - to->x);
    s.down = (short)(y - to->y);
    Show(&s, to, 1);
    sPassed = 1;
}

void GkScreen_Touched(short x, short y, short w, short h)
{
    if (!GkScreen_Direct()) GkDirty_Add(&sChanged, x, y, w, h);
}

void GkScreen_Colours(Colours colours)
{
    CTabHandle copy;                    /* the system made one with the picture */

    if (sWorld == NULL) return;
    Set_Colours(colours);
    copy = (**World_Map()).pmTable;
    memcpy((**copy).ctTable, (**sColours).ctTable, sizeof((**copy).ctTable[0]) * 256);
    (**copy).ctSeed = GetCTSeed();      /* cppcheck-suppress unreadVariable ; CopyBits reads it */
    sOthers = 1;
}

/* The screen's own entries, all in one go: 3 ms on a Mac II, where the palette's
 * way takes 330. The palette gets them too: from it the system puts them back after
 * another program, and it knows whose they are. The picture's dots stay; but where
 * the screen has not these colours, all are copied. */
static void Change_Colours(void)
{
    const GDHandle screen = GetMainDevice(), was = GetGDevice();
    SInt8 state = HGetState((Handle)sColours);

    if (sPalette) CTab2Palette(sColours, sPalette, pmTolerant + pmExplicit, 0);
    if ((**(**screen).gdPMap).pixelSize == 8) {
        HLock((Handle)sColours);
        SetGDevice(screen);
        SetEntries(0, 255, (**sColours).ctTable);
        SetGDevice(was);
        HSetState((Handle)sColours, state);
    }
    if (!Same_Colours()) GkScreen_Touched(0, 0, sPic.w, sPic.h);
    sOthers = 0;
}

void GkScreen_Show(void)
{
    if (sHoles) Mend();
    if (sOthers && !GkScreen_Covered()) Change_Colours();      /* not another's */
    /* a new page: time to see to it that nothing floats above it */
    if (sPic.deep && sChanged.n == 1 && sChanged.a[0].h == sPic.h) GkFull_Keep();
    if (sChanged.n) Show(&kOurs, sChanged.a, sChanged.n);
    sChanged.n = 0;
}

/* ---- Other windows and programs ---- */

int GkScreen_Covered(void)
{
    if (sAway || FrontWindow() != sWindow) return 1;
    /* CopyBits minds what lies over the window, as help does; we must look. The trap
     * is quick: to compare the bytes ourselves took a Mac SE 988 us, not 366. */
    return sGlass != NULL && !EqualRgn(sWindow->visRgn, sWhole);
}

int GkScreen_Pointer(int show)
{
    const int was = !sHidden;

    if (!show == !was) return was;
    if (show) ShowCursor();
    else HideCursor();
    sHidden = (short)!show;
    return was;
}

void GkMac_ToPicture(Point *p)
{
    SetPort(sWindow);
    GlobalToLocal(p);
    p->h = (short)(p->h - sLeft);
    p->v = (short)(p->v - sTop);
}

void GkMac_Mouse(Point *p)
{
    SetPort(sWindow);
    GetMouse(p);
    p->h = (short)(p->h - sLeft);
    p->v = (short)(p->v - sTop);
}

/* On a colour screen the menu bar is away. On a page that is not busy it comes
 * when the pointer touches the upper edge, and goes when that has left it. */
void GkMac_Bar(int busy)
{
    Point p;
    int show = 0;

    if (sHoles) Mend();
    if (sWorld == NULL || sAway || (!busy && Button())) return;
    if (!busy && !sHidden) {
        SetPort(sWindow);
        GetMouse(&p);                   /* the window has all of the screen */
        show = p.v <= GetMBarHeight();
    }
    GkFull_Bar(show);
}

/* Black, and on it the picture, unless the game must draw it. */
int GkMac_Exposed(void)
{
    SetPort(sWindow);
    ForeColor(blackColor);
    PaintRect(&sWindow->portRect);
    if (GkScreen_Direct() || sPassed) return 1;
    sHoles = 1;
    Mend();
    return 0;
}

void GkMac_Suspend(int away)
{
    sAway = (short)away;
    GkFull_MenuBar(away);
    if (away) (void)GkScreen_Pointer(1);
    if (sHoles) Mend();
}
