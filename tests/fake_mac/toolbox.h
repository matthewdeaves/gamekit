/*
 * toolbox.h -- The part of the Mac's Toolbox that src/platform/mac uses, as
 * far as the tests play it on a PC. The Mac's own header names lead here. A
 * test defines the calls its file needs.
 */
#ifndef FAKE_TOOLBOX_H
#define FAKE_TOOLBOX_H

#include <stddef.h>

#define pascal
#define FOURWORDINLINE(a, b, c, d)
#if !defined(OLD_MAC) && !defined(MAC_68K)
#define __ppc__ 1               /* what Retro68's compiler defines, and no other name */
#define __PPC__ 1
#define __POWERPC__ 1
#endif

typedef char *Ptr;
typedef Ptr *Handle;
typedef unsigned int UInt32;
typedef unsigned char UInt8;
typedef short OSErr;
typedef unsigned char Boolean, Str255[256];
typedef const unsigned char *ConstStr255Param;
typedef unsigned char **StringHandle;
typedef unsigned int OSType, ResType;
typedef void *UniversalProcPtr;
typedef void (*ProcPtr)(void);
typedef struct QElem *QElemPtr;
typedef struct { UInt32 hi, lo; } UnsignedWide;
enum { false, true };
enum { noErr = 0, ioErr = -36, eofErr = -39, fnfErr = -43, dupFNErr = -48 };

/* Memory Manager, low memory */
Ptr  GetApplLimit(void);
void SetApplLimit(void *limit);
void MaxApplZone(void);
Ptr  LMGetApplZone(void);
Ptr  LMGetCurrentA5(void);
Ptr  LMGetCurStackBase(void);
Ptr  LMGetUTableBase(void);
Ptr  LMGetROMBase(void);
Ptr  LowMem(long address);      /* in gk_mac.h on a Mac */
#define LowMem LowMem
UInt32 LMGetTicks(void);
short LMGetROM85(void);

/* Traps, Time Manager */
enum { OSTrap, ToolTrap };
#define _Unimplemented 0xA89F
#define _SoundDispatch 0xA800
UniversalProcPtr NGetTrapAddress(unsigned short trap, int type);
void NSetTrapAddress(UniversalProcPtr to, unsigned short trap, int type);
enum { kPascalStackBased = 0 };
#define GetCurrentArchitecture() 0
UniversalProcPtr NewRoutineDescriptor(ProcPtr p, int kind, int cpu);
long SetCurrentA5(void);
long SetA5(long a5);
void Microseconds(UnsignedWide *now);

/* Handles and resources */
Handle GetResource(ResType type, short id);
void ReleaseResource(Handle h);
void SetResLoad(Boolean load);
long GetResourceSizeOnDisk(Handle h);
long RsrcMapEntry(Handle h);
short HomeResFile(Handle h);
Handle RecoverHandle(Ptr p);
void HNoPurge(Handle h);
void MoveHHi(Handle h);
void HLock(Handle h);
void HUnlock(Handle h);
long GetHandleSize(Handle h);
void SetHandleSize(Handle h, long size);

/* Files */
enum { fsRdPerm = 1, fsWrPerm = 2, fsFromStart = 1 };
#define gestaltFindFolderAttr 'fold'
#define kPreferencesFolderType 'pref'
#define kOnSystemDisk (-32768)
#define kCreateFolder 1
OSErr Gestalt(OSType what, long *answer);
OSErr FindFolder(short volume, OSType type, Boolean create, short *v, long *dir);
OSErr HGetVol(void *name, short *volume, long *dir);
OSErr HCreate(short volume, long dir, ConstStr255Param name, OSType creator, OSType type);
OSErr HOpen(short volume, long dir, ConstStr255Param name, int permission, short *f);
OSErr HDelete(short volume, long dir, ConstStr255Param name);
OSErr HRename(short volume, long dir, ConstStr255Param from, ConstStr255Param to);
OSErr FSRead(short f, long *n, void *p);
OSErr FSWrite(short f, long *n, const void *p);
OSErr SetEOF(short f, long size);
OSErr GetFPos(short f, long *at);
OSErr SetFPos(short f, short from, long at);
OSErr FSClose(short f);
OSErr FlushVol(void *name, short volume);

/* Events, windows, menus */
typedef struct { short v, h; } Point;
typedef struct { short top, left, bottom, right; } Rect;
typedef struct { Ptr baseAddr; short rowBytes; Rect bounds; } BitMap;
typedef struct Region { Rect rgnBBox; unsigned char at[312][416]; } **RgnHandle;     /* of 2 x 2 pixels */
typedef struct Window {
    BitMap portBits;
    Rect portRect;
    RgnHandle visRgn, contRgn, updateRgn;
} *WindowPtr, *WindowPeek, *WindowRef;
typedef struct Menu *MenuHandle;
typedef unsigned int KeyMap[4];
typedef struct {
    short what;
    unsigned long message, when;
    Point where;
    unsigned short modifiers;
} EventRecord;
typedef struct EvQEl {
    struct EvQEl *qLink;
    short evtQWhat;
    Point evtQWhere;
    unsigned short evtQModifiers;
} EvQEl;
typedef struct { EvQEl *qHead; } QHdr;
enum { mouseDown = 1, mouseUp, keyDown = 3, autoKey = 5, updateEvt = 6, diskEvt = 7, osEvt = 15 };
enum { everyEvent = 0xFFFF, mDownMask = 2, keyDownMask = 8, autoKeyMask = 0x20 };
enum { cmdKey = 0x100, shiftKey = 0x200, optionKey = 0x800, controlKey = 0x1000 };
enum { charCodeMask = 0xFF, keyCodeMask = 0xFF00, resumeFlag = 1, suspendResumeMessage = 1 };
enum { inDesk, inMenuBar, inSysWindow, inContent };
QHdr *GetEvQHdr(void);
Boolean GetNextEvent(int mask, EventRecord *e);
Boolean EventAvail(int mask, EventRecord *e);
void SystemTask(void);
Boolean CheckUpdate(EventRecord *e);
Boolean GetOSEvent(int mask, EventRecord *e);
Boolean WaitNextEvent(int mask, EventRecord *e, UInt32 sleep, void *region);
void GetKeys(KeyMap map);
Boolean Button(void);
typedef WindowPtr GrafPtr;
void SetPort(GrafPtr w);
void GetPort(GrafPtr *w);
void GetWMgrPort(GrafPtr *w);
short FindWindow(Point p, WindowPtr *w);
WindowPtr FrontWindow(void);
void SelectWindow(WindowPtr w);
void SystemClick(const EventRecord *e, WindowPtr w);
void BeginUpdate(WindowPtr w);
void EndUpdate(WindowPtr w);
long MenuSelect(Point p);
typedef void (*MenuHookUPP)(void);
typedef MenuHookUPP DragGrayRgnUPP;
MenuHookUPP NewMenuHookUPP(MenuHookUPP p);
DragGrayRgnUPP NewDragGrayRgnUPP(DragGrayRgnUPP p);
MenuHookUPP LMGetMenuHook(void);
DragGrayRgnUPP LMGetDragHook(void);
void LMSetMenuHook(MenuHookUPP p);
void LMSetDragHook(DragGrayRgnUPP p);
long MenuKey(char c);
void HiliteMenu(short id);
MenuHandle GetMenuHandle(short id);
typedef short CharParameter;
void GetItemCmd(MenuHandle m, short item, CharParameter *key);
void GetMenuItemText(MenuHandle m, short item, Str255 name);
short OpenDeskAcc(ConstStr255Param name);

/* Starting up */
#define gestaltProcessorType 'proc'
#define gestalt68000 1
#define gestalt68020 3
#define gestalt68040 5
typedef struct { short data[16]; } Cursor;
typedef struct { void *thePort; BitMap screenBits; Cursor arrow; } QDGlobals;
extern QDGlobals qd;
void SetCursor(const Cursor *c);
Boolean SystemEdit(short what);
void MoreMasters(void);
void InitGraf(void *port);
void InitFonts(void);
void FlushEvents(int which, int until);
void InitWindows(void);
void InitMenus(void);
void TEInit(void);
void InitDialogs(void *resume);
void InitCursor(void);
short StopAlert(short id, void *filter);
MenuHandle GetMenu(short id);
void AppendResMenu(MenuHandle m, ResType type);
short CountMenuItems(MenuHandle m);
void InsertMenu(MenuHandle m, short before);
void DrawMenuBar(void);
void CheckItem(MenuHandle m, short item, Boolean on);
StringHandle GetString(short id);
void ExitToShell(void);

/* Regions, windows, the pointer */
RgnHandle NewRgn(void);
void DisposeRgn(RgnHandle r);
Boolean EqualRgn(RgnHandle a, RgnHandle b);
void CopyRgn(RgnHandle from, RgnHandle to);
void RectRgn(RgnHandle r, const Rect *b);
void OffsetRgn(RgnHandle r, short h, short v);
void SectRgn(RgnHandle a, RgnHandle b, RgnHandle to);
void UnionRgn(RgnHandle a, RgnHandle b, RgnHandle to);
void DiffRgn(RgnHandle a, RgnHandle b, RgnHandle to);
void PaintRect(const Rect *r);
RgnHandle LMGetGrayRgn(void);
short LMGetMBarHeight(void);
void LMSetCrsrBusy(UInt8 busy);
void LMSetMBarHeight(short h);
short GetMBarHeight(void);
void SetRect(Rect *r, short left, short top, short right, short bottom);
void OffsetRect(Rect *r, short h, short v);
WindowPtr NewWindow(void *room, const Rect *r, ConstStr255Param title, Boolean seen,
                    short kind, WindowPtr behind, Boolean box, long refCon);
WindowPtr NewCWindow(void *room, const Rect *r, ConstStr255Param title, Boolean seen,
                     short kind, WindowPtr behind, Boolean box, long refCon);
void ShowWindow(WindowPtr w);
void SizeWindow(WindowPtr w, short wide, short high, Boolean update);
void MoveWindow(WindowPtr w, short left, short top, Boolean front);
enum { dBoxProc = 1, teFlushDefault = 0 };
typedef struct { short nLines, lineHeight; } **TEHandle;
TEHandle TENew(const Rect *to, const Rect *seen);
void TESetText(const void *text, long length, TEHandle to);
void TEDispose(TEHandle t);
void TETextBox(const void *text, long length, const Rect *box, int just);
void DisposeWindow(WindowPtr w);
void CalcVisBehind(WindowPeek w, RgnHandle r);
void PaintBehind(WindowPeek w, RgnHandle r);
void GlobalToLocal(Point *p);
void LocalToGlobal(Point *p);
void GetMouse(Point *p);
void ShowCursor(void);
void HideCursor(void);
void ShieldCursor(const Rect *r, Point offset);

/* Colours */
enum { blackColor = 33, whiteColor = 30, srcCopy = 0, pmTolerant = 2, pmExplicit = 8 };
#define gestaltQuickdrawVersion 'qd  '
#define gestalt8BitQD 0x100
#define gestalt32BitQD 0x200
typedef signed char SInt8;
typedef struct { unsigned short red, green, blue; } RGBColor;
typedef struct { short value; RGBColor rgb; } ColorSpec;
typedef struct { long ctSeed; short ctFlags, ctSize; ColorSpec ctTable[256]; } ColorTable, **CTabHandle;
typedef struct {                /* begins like a BitMap */
    Ptr baseAddr;
    short rowBytes;
    Rect bounds;
    short pmVersion, pixelSize;
    CTabHandle pmTable;
} PixMap, **PixMapHandle;
typedef struct { Rect gdRect; PixMapHandle gdPMap; } GDevice, **GDHandle;
typedef struct World { PixMapHandle portPixMap; } *GWorldPtr;
typedef struct Palette **PaletteHandle;
GDHandle GetMainDevice(void);
GDHandle GetGDevice(void);
void SetGDevice(GDHandle d);
void SetEntries(short first, short last, ColorSpec *colours);
long GetCTSeed(void);
Handle NewHandleClear(long size);
void DisposeHandle(Handle h);
Ptr NewPtr(long size);
Ptr NewPtrSys(long size);
Ptr NewPtrClear(long size);
void DisposePtr(Ptr p);
SInt8 HGetState(Handle h);
void HSetState(Handle h, SInt8 state);
OSErr NewGWorld(GWorldPtr *w, short depth, const Rect *r, CTabHandle t, GDHandle d, long flags);
void DisposeGWorld(GWorldPtr w);
PixMapHandle GetGWorldPixMap(GWorldPtr w);
Boolean LockPixels(PixMapHandle pm);
Ptr GetPixBaseAddr(PixMapHandle pm);
PaletteHandle NewPalette(short n, CTabHandle t, short usage, short tolerance);
void DisposePalette(PaletteHandle p);
void SetPalette(WindowPtr w, PaletteHandle p, Boolean updates);
void ActivatePalette(WindowPtr w);
void CTab2Palette(CTabHandle t, PaletteHandle p, short usage, short tolerance);
void ForeColor(long c);
void BackColor(long c);
void CopyBits(const BitMap *from, const BitMap *to, const Rect *f, const Rect *t, short mode, RgnHandle mask);

/* The monitor, the Control Strip */
#define FALSE 0
#define TRUE 1
#define gestaltDisplayMgrVers 'dplv'
#define gestaltControlStripAttr 'sdev'
enum { gestaltControlStripExists = 0, kNoSwitchConfirmBit = 0 };
typedef int DisplayIDType;
typedef unsigned long DMListIndexType;
typedef struct Modes *DMListType;
typedef struct { unsigned short csMode; unsigned long csData; } VDSwitchInfoRec, *VDSwitchInfoPtr;
typedef struct { long csHorizontalPixels, csVerticalLines; } VDResolutionInfoRec;
typedef struct { long vpPixelSize; } VPBlock;
typedef struct { VDSwitchInfoRec *depthSwitchInfo; VPBlock *depthVPBlock; } DMDepthInfoRec;
typedef struct { unsigned long depthBlockCount; DMDepthInfoRec *depthVPBlock; } DMDepthInfoBlockRec;
typedef struct {
    VDResolutionInfoRec *displayModeResolutionInfo;
    DMDepthInfoBlockRec *displayModeDepthBlockInfo;
} DMDisplayModeListEntryRec, *DMDisplayModeListEntryPtr;
typedef void (*DMDisplayModeListIteratorUPP)(void *user, DMListIndexType i, DMDisplayModeListEntryPtr mode);
DMDisplayModeListIteratorUPP NewDMDisplayModeListIteratorUPP(DMDisplayModeListIteratorUPP each);
void DisposeDMDisplayModeListIteratorUPP(DMDisplayModeListIteratorUPP each);
OSErr DMGetDisplayIDByGDevice(GDHandle d, DisplayIDType *id, Boolean fail);
OSErr DMNewDisplayModeList(DisplayIDType id, unsigned long flags, unsigned long reserved,
                           DMListIndexType *n, DMListType *list);
OSErr DMGetIndexedDisplayModeFromList(DMListType list, DMListIndexType i, unsigned long flags,
                                      DMDisplayModeListIteratorUPP each, void *user);
OSErr DMDisposeList(DMListType list);
OSErr DMCheckDisplayMode(GDHandle d, unsigned long data, unsigned long mode,
                         unsigned long *flags, unsigned long reserved, Boolean *ok);
OSErr DMGetDisplayMode(GDHandle d, VDSwitchInfoPtr mode);
OSErr DMSetDisplayMode(GDHandle d, unsigned long data, unsigned long *depth,
                       unsigned long mode, Handle state);
Boolean SBIsControlStripVisible(void);
void SBShowHideControlStrip(Boolean show);

/* Calls looked up in a library, on a PowerPC */
typedef int CFragConnectionID, CFragSymbolClass;
typedef const unsigned char *ConstStr63Param;
enum { kPowerPCCFragArch = 'pwpc', kReferenceCFrag = 1 };
OSErr GetSharedLibrary(ConstStr63Param name, OSType arch, int flags, CFragConnectionID *id,
                       Ptr *entry, Str255 why);
OSErr FindSymbol(CFragConnectionID id, ConstStr255Param name, Ptr *at, CFragSymbolClass *kind);

/* Sound */
typedef struct SndChannel *SndChannelPtr;
#define rate22050hz 0x56220000UL
#define rate11025hz 0x2B110000UL
typedef struct { long dbNumFrames, dbFlags, dbUserInfo[2]; signed char dbSoundData[1]; } SndDoubleBuffer;
typedef SndDoubleBuffer *SndDoubleBufferPtr;
typedef void (*SndDoubleBackProcPtr)(SndChannelPtr c, SndDoubleBufferPtr b);
typedef SndDoubleBackProcPtr SndDoubleBackUPP;
typedef struct {
    short dbhNumChannels, dbhSampleSize, dbhCompressionID, dbhPacketSize;
    unsigned long dbhSampleRate;
    SndDoubleBufferPtr dbhBufferPtr[2];
    SndDoubleBackUPP dbhDoubleBack;
} SndDoubleBufferHeader;
enum { dbBufferReady = 1, dbLastBuffer = 4 };
typedef struct { unsigned short cmd; short param1; long param2; } SndCommand;
typedef struct { unsigned char majorRev, minorRev; } NumVersion;
typedef struct {
    struct {
        QElemPtr qLink;
        volatile short ioResult;
        short ioRefNum;
        Ptr ioBuffer;
        long ioReqCount;
    } ioParam;
} ParamBlockRec;
struct QElem { QElemPtr qLink; };
typedef struct DCtl {
    Ptr dCtlDriver;
    struct { QElemPtr qHead; } dCtlQHdr;
} *DCtlPtr, **DCtlHandle;
void Call_Fill(Ptr fill);       /* in gk_se.c on a Mac */
enum { quietCmd = 3, flushCmd = 4 };
enum { sampledSynth = 5, initMono = 0x80 };
#ifdef __ppc__              /* it returns a struct: see gk_speaker.c */
NumVersion SndSoundManagerVersion(void);
#endif
typedef void (*SndCallBackProcPtr)(SndChannelPtr c, SndCommand *what);
typedef SndCallBackProcPtr SndCallBackUPP;
SndDoubleBackUPP NewSndDoubleBackUPP(SndDoubleBackProcPtr p);
void DisposeSndDoubleBackUPP(SndDoubleBackUPP p);
OSErr SndNewChannel(SndChannelPtr *c, short synth, long init, SndCallBackUPP callback);
OSErr SndDisposeChannel(SndChannelPtr c, Boolean now);
OSErr SndPlayDoubleBuffer(SndChannelPtr c, SndDoubleBufferHeader *head);
OSErr SndDoImmediate(SndChannelPtr c, const SndCommand *what);
OSErr PBWriteAsync(ParamBlockRec *p);
OSErr KillIO(short driver);

#endif
