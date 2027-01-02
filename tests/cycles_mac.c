/* cycles_mac.c -- See cycles_mac.h. gk_screen.c is taken in whole, to have its window
 * open without opening it. */
#include "../src/platform/mac/gk_screen.c"
#include "cycles_mac.h"

__typeof__(qd) qd;

static struct Window sOne;
static Rect sNothing;           /* the beginning of a region is all that is looked at */
static struct Region *sLost = (struct Region *)(void *)&sNothing;
static Point sMouse;
static Rect sCrsr;
static QHdr sQueue;

void Mac_Is_Open(unsigned char *bits, unsigned char *glass)
{
    sPic.bits = bits;
    sPic.rowBytes = qd.screenBits.rowBytes = GK_SMALL_W / 8;
    sPic.w = sChanged.w = GK_SMALL_W;
    sPic.h = sChanged.h = GK_SMALL_H;
    sGlass = glass;
    sOne.updateRgn = &sLost;
    sWindow = &sOne;
}

void Mac_Mouse(short x, short y)
{
    sMouse.h = x;
    sMouse.v = y;
}

/* ---- The Toolbox ---- */

QHdr *GetEvQHdr(void) { return &sQueue; }
Boolean CheckUpdate(EventRecord *e) { (void)e; return 0; }
Boolean GetOSEvent(int mask, EventRecord *e) { (void)mask; (void)e; return 0; }
Boolean WaitNextEvent(int mask, EventRecord *e, UInt32 sleep, void *region) { (void)mask; (void)e; (void)sleep; (void)region; return 0; }
void GetKeys(KeyMap map) { map[0] = map[1] = map[2] = map[3] = 0; }
Boolean Button(void) { return 0; }
void GetMouse(Point *p) { *p = sMouse; }
WindowPtr FrontWindow(void) { return &sOne; }
Boolean EqualRgn(RgnHandle a, RgnHandle b) { (void)a; (void)b; return 1; }
void SetPort(GrafPtr w) { (void)w; }
void ForeColor(long c) { (void)c; }
void BackColor(long c) { (void)c; }
void SetRect(Rect *r, short l, short t, short right, short b) { r->left = l; r->top = t; r->right = right; r->bottom = b; }
void OffsetRect(Rect *r, short h, short v) { r->left += h; r->right += h; r->top += v; r->bottom += v; }
void LocalToGlobal(Point *p) { (void)p; }
void GlobalToLocal(Point *p) { (void)p; }
Ptr LowMem(long address) { (void)address; return (Ptr)&sCrsr; }
void LMSetCrsrBusy(UInt8 busy) { (void)busy; }
void ShieldCursor(const Rect *r, Point offset) { (void)r; (void)offset; }
void ShowCursor(void) { }
void HideCursor(void) { }
void CopyBits(const BitMap *from, const BitMap *to, const Rect *f, const Rect *t, short mode, RgnHandle mask)
{
    (void)from; (void)to; (void)f; (void)t; (void)mode; (void)mask;
}
