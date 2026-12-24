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
#ifndef OLD_MAC
#define __powerpc__
#endif

typedef char *Ptr;
typedef Ptr *Handle;
typedef unsigned int UInt32;
typedef short OSErr;
typedef unsigned char Boolean, Str255[256];
typedef const unsigned char *ConstStr255Param;
typedef unsigned char **StringHandle;
typedef unsigned int OSType, ResType;
typedef void *UniversalProcPtr;
typedef struct { UInt32 hi, lo; } UnsignedWide;
enum { false, true };
enum { noErr = 0, eofErr = -39, fnfErr = -43 };

/* Memory Manager, low memory */
Ptr  GetApplLimit(void);
void SetApplLimit(void *limit);
void MaxApplZone(void);
Ptr  LMGetCurStackBase(void);
UInt32 LMGetTicks(void);

/* Traps, Time Manager */
enum { OSTrap, ToolTrap };
#define _Unimplemented 0xA89F
#define _SoundDispatch 0xA800
UniversalProcPtr NGetTrapAddress(unsigned short trap, int type);
void Microseconds(UnsignedWide *now);

/* Handles and resources */
Handle GetResource(ResType type, short id);
void ReleaseResource(Handle h);
Handle RecoverHandle(Ptr p);
void HNoPurge(Handle h);
void MoveHHi(Handle h);
void HLock(Handle h);
void HUnlock(Handle h);
long GetHandleSize(Handle h);

/* Files */
enum { fsRdPerm = 1, fsWrPerm = 2 };
#define gestaltFindFolderAttr 'fold'
#define kPreferencesFolderType 'pref'
#define kOnSystemDisk (-32768)
#define kCreateFolder 1
OSErr Gestalt(OSType what, long *answer);
OSErr FindFolder(short volume, OSType type, Boolean create, short *v, long *dir);
OSErr HGetVol(void *name, short *volume, long *dir);
OSErr HCreate(short volume, long dir, ConstStr255Param name, OSType creator, OSType type);
OSErr HOpen(short volume, long dir, ConstStr255Param name, int permission, short *f);
OSErr FSRead(short f, long *n, void *p);
OSErr FSWrite(short f, long *n, const void *p);
OSErr SetEOF(short f, long size);
OSErr FSClose(short f);
OSErr FlushVol(void *name, short volume);

/* Events, windows, menus */
typedef struct { short v, h; } Point;
typedef struct Window *WindowPtr;
typedef struct Menu *MenuHandle;
typedef unsigned int KeyMap[4];
typedef struct {
    short what;
    unsigned long message, when;
    Point where;
    unsigned short modifiers;
} EventRecord;
typedef struct EvQEl { struct EvQEl *qLink; short evtQWhat; } EvQEl;
typedef struct { EvQEl *qHead; } QHdr;
enum { mouseDown = 1, keyDown = 3, autoKey = 5, updateEvt = 6, osEvt = 15 };
enum { everyEvent = 0xFFFF, autoKeyMask = 0x20 };
enum { cmdKey = 0x100, shiftKey = 0x200, optionKey = 0x800, controlKey = 0x1000 };
enum { charCodeMask = 0xFF, keyCodeMask = 0xFF00, resumeFlag = 1, suspendResumeMessage = 1 };
enum { inDesk, inMenuBar, inSysWindow, inContent };
QHdr *GetEvQHdr(void);
Boolean WaitNextEvent(int mask, EventRecord *e, UInt32 sleep, void *region);
void GetKeys(KeyMap map);
void GetMouse(Point *p);
void LocalToGlobal(Point *p);
Boolean Button(void);
void SetPort(WindowPtr w);
short FindWindow(Point p, WindowPtr *w);
WindowPtr FrontWindow(void);
void SelectWindow(WindowPtr w);
void SystemClick(const EventRecord *e, WindowPtr w);
void BeginUpdate(WindowPtr w);
void EndUpdate(WindowPtr w);
long MenuSelect(Point p);
long MenuKey(char c);
void HiliteMenu(short id);
MenuHandle GetMenuHandle(short id);
void GetMenuItemText(MenuHandle m, short item, Str255 name);
short OpenDeskAcc(ConstStr255Param name);

/* Starting up */
#define gestaltProcessorType 'proc'
#define gestalt68000 1
extern struct { void *thePort; } qd;
void MoreMasters(void);
void InitGraf(void *port);
void InitFonts(void);
void FlushEvents(int which, int until);
void InitWindows(void);
void InitMenus(void);
void TEInit(void);
void InitDialogs(void *resume);
void InitCursor(void);
MenuHandle GetMenu(short id);
void AppendResMenu(MenuHandle m, ResType type);
void InsertMenu(MenuHandle m, short before);
void DrawMenuBar(void);
void CheckItem(MenuHandle m, short item, Boolean on);
StringHandle GetString(short id);
void ExitToShell(void);

/* Sound */
typedef struct SndChannel *SndChannelPtr;
typedef struct { unsigned short cmd; short param1; long param2; } SndCommand;
typedef struct { unsigned char majorRev, minorRev; } NumVersion;
typedef struct {
    struct {
        volatile short ioResult;
        short ioRefNum;
        Ptr ioBuffer;
        long ioReqCount;
    } ioParam;
} ParamBlockRec;
enum { quietCmd = 3, flushCmd = 4, bufferCmd = 81, sampledSynth = 5, initMono = 0x80 };
NumVersion SndSoundManagerVersion(void);
OSErr SndNewChannel(SndChannelPtr *c, short synth, long init, void *callback);
OSErr SndDisposeChannel(SndChannelPtr c, Boolean now);
OSErr SndDoImmediate(SndChannelPtr c, const SndCommand *what);
OSErr PBWriteAsync(ParamBlockRec *p);
OSErr KillIO(short driver);

#endif
