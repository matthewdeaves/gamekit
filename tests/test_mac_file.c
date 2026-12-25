/* test_mac_file.c -- Small files on a Mac: in which folder, and whole or not
 * at all, on a pretended disk of four. */
#include <setjmp.h>
#include <string.h>
#include "check.h"
#include "gk_data.h"
#include "gk_file.h"
#include "toolbox.h"

typedef struct { char name[32]; long folder, length; OSType creator, type; char bytes[100]; } File;
static File sDisk[4];           /* an empty name: free */
static File *sOpened;
static long sAt, sAsked;
static int sSystem7, sNoFolder, sFull, sBroken, sFlushed, sLocked;
static int sRefused;            /* so many renames from now on, the first of them after sGood that go well */
static int sGood;
static long sBits = 1;          /* what Gestalt answers */
static jmp_buf sStart;          /* where the Mac starts again */
static int sLeft = -1;          /* changes to the disk until it stops; -1: never */

/* Before each change: the Mac may stop here. */
static void Step(void)
{
    if (sLeft == 0) longjmp(sStart, 1);
    if (sLeft > 0) sLeft--;
}

/* The file, or with make a free place for it */
static File *Find(short volume, long dir, ConstStr255Param name, int make)
{
    long folder = dir * 10 - volume;
    int i;

    CHECK(name[0] > 0 && name[0] <= 31);
    for (i = 0; i < 4; i++)
        if (strlen(sDisk[i].name) == name[0] && sDisk[i].folder == folder
            && !memcmp(sDisk[i].name, name + 1, name[0])) return &sDisk[i];
    for (i = 0; make && i < 4; i++) {
        if (sDisk[i].name[0]) continue;
        memcpy(sDisk[i].name, name + 1, name[0]);
        sDisk[i].name[name[0]] = 0;
        sDisk[i].folder = folder;
        sDisk[i].length = 0;
        return &sDisk[i];
    }
    return NULL;
}

static int Files(void)
{
    int i, n = 0;

    for (i = 0; i < 4; i++) n += sDisk[i].name[0] != 0;
    return n;
}

#define GESTALT(what) ((what) == gestaltFindFolderAttr && sSystem7 ? sBits : 0L)
#include "traps.h"

OSErr FindFolder(short volume, OSType type, Boolean create, short *v, long *dir)
{
    CHECK(volume == (short)kOnSystemDisk && type == 'pref' && create);
    *v = -1;
    *dir = 70;
    return (OSErr)(sNoFolder ? fnfErr : noErr);
}

OSErr HGetVol(void *name, short *volume, long *dir)
{
    CHECK(name == NULL);
    *volume = -2;
    *dir = 60;
    return noErr;
}

OSErr HCreate(short volume, long dir, ConstStr255Param name, OSType creator, OSType type)
{
    File *f = Find(volume, dir, name, 0);

    Step();
    if (f) return dupFNErr;             /* it is there, and stays as it is */
    f = Find(volume, dir, name, 1);
    f->creator = creator;
    f->type = type;
    return noErr;
}

OSErr HOpen(short volume, long dir, ConstStr255Param name, int permission, short *f)
{
    CHECK(permission == fsRdPerm || permission == fsWrPerm);
    CHECK(!sOpened);
    sOpened = Find(volume, dir, name, 0);
    if (!sOpened) return fnfErr;
    sAt = 0;
    *f = 5;
    return noErr;
}

OSErr HDelete(short volume, long dir, ConstStr255Param name)
{
    File *f = Find(volume, dir, name, 0);

    CHECK(!sOpened);
    Step();
    if (!f) return fnfErr;
    if (sLocked && !strchr(f->name, '.')) return -45;   /* fLckdErr */
    f->name[0] = 0;
    return noErr;
}

OSErr HRename(short volume, long dir, ConstStr255Param from, ConstStr255Param to)
{
    File *f = Find(volume, dir, from, 0);

    Step();
    if (!f) return fnfErr;
    if (Find(volume, dir, to, 0)) return dupFNErr;
    if (sBroken) return ioErr;
    if (sLocked && !strchr(f->name, '.')) return -45;
    if (sGood > 0) sGood--;
    else if (sRefused > 0) return (OSErr)(sRefused--, ioErr);
    memcpy(f->name, to + 1, to[0]);
    f->name[to[0]] = 0;
    return noErr;
}

OSErr FSRead(short f, long *n, void *p)
{
    long left = sOpened->length - sAt, want = *n;

    CHECK(f == 5);
    if (*n > left) *n = left;
    memcpy(p, sOpened->bytes + sAt, (size_t)*n);
    return (OSErr)(want > left ? eofErr : noErr);
}

OSErr FSWrite(short f, long *n, const void *p)
{
    long i;

    sAsked = *n;
    CHECK(f == 5);
    for (i = 0; i < *n; i++) {
        if (i < 2) Step();              /* before it, and in the middle of it */
        sOpened->bytes[sAt++] = ((const char *)p)[i];
        if (sAt > sOpened->length) sOpened->length = sAt;
    }
    return (OSErr)(sFull ? -34 : noErr);        /* full: only a part of it */
}

OSErr SetEOF(short f, long size)
{
    CHECK(f == 5);
    Step();
    sOpened->length = size;
    return noErr;
}

OSErr FSClose(short f)
{
    CHECK(f == 5 && sOpened);
    sOpened = NULL;
    return (OSErr)(sBroken ? ioErr : noErr);
}

OSErr FlushVol(void *name, short v) { CHECK(!name && v < 0); sFlushed++; return noErr; }

/* ---- */

static int Holds(const char *name, const char *want)
{
    char b[20];
    long n = GkFile_Read(name, b, 20);

    return n == (long)strlen(want) && !memcmp(b, want, (size_t)n);
}

static void Beside_The_Program(void)
{
    char b[20];
    File *f;

    CHECK(!GkFile_Write("Test File", "0", 1) && GkFile_Read("Test File", b, 20) == 0 && Files() == 0);
    GkFile_Open("Test", GK_TYPE('T', 'e', 's', 't'));
    CHECK(GkFile_Read("Test File", b, 20) == 0);
    CHECK(GkFile_Write("Test File", "0123456789", 10));
    f = Find(-2, 60, (ConstStr255Param)"\011Test File", 0);
    CHECK(Files() == 1 && f && sFlushed > 0);
    if (f) CHECK(f->creator == 'Test' && f->type == 'pref');
    sFlushed = 0;
    CHECK(GkFile_Write("Test File", "abc", 3) && Holds("Test File", "abc"));
    CHECK(Files() == 1 && sFlushed == 2 && sAsked == 3);
    CHECK(GkFile_Read("Test File", b, 2) == 2);
}

/* Whatever goes wrong, the old one or the new one is there. */
static void Never_Lost(void)
{
    sFull = 1;
    CHECK(!GkFile_Write("Test File", "xy", 2) && Holds("Test File", "abc"));
    CHECK(Files() == 1);
    sFull = 0;
    sBroken = 1;
    CHECK(!GkFile_Write("Test File", "xy", 2) && Holds("Test File", "abc"));
    sBroken = 0;
    CHECK(GkFile_Write("Test File", "new", 3));
    strcpy(sDisk[0].name[0] ? sDisk[0].name : sDisk[1].name, "Test File.new");
    CHECK(Holds("Test File", "new"));   /* the Mac stopped before the last call */
    CHECK(GkFile_Write("Test File", "abc", 3) && Files() == 1);
}

/* The disk refuses a name to one of a save's files, or to two: what was, is. */
static void Refused(void)
{
    int good, refused;

    for (good = 0; good < 2; good++)
        for (refused = 1; refused < 3; refused++) {
            sGood = good;
            sRefused = refused;
            CHECK(!GkFile_Write("Test File", "xy", 2) && Holds("Test File", "abc") && Files() == 1);
            sGood = sRefused = 0;
            CHECK(Holds("Test File", "abc") && GkFile_Write("Test File", "abc", 3) && Files() == 1);
            CHECK(Holds("Test File", "abc"));
        }
}

/* A save that ends after so many changes, by a stop or by itself (1) */
static int Save(const char *text, int changes, int full)
{
    int ended = 0;

    sFull = full;
    sLeft = changes;
    if (!setjmp(sStart)) {
        (void)GkFile_Write("Test File", text, (long)strlen(text));
        ended = 1;
    }
    sFull = 0;
    sLeft = -1;
    sOpened = NULL;
    return ended;
}

/* The Mac stops at any step of a save, and at any of the next one, whose disk
 * may be full too: there is always a whole one. */
static void Never_Lost_Twice(void)
{
    File old[4], between[4];
    int one, two, full, ended = 0;

    memcpy(old, sDisk, sizeof(old));
    for (one = 0; !ended; one++) {
        const char *now;

        memcpy(sDisk, old, sizeof(old));
        ended = Save("the first", one, 0);
        now = Holds("Test File", "abc") ? "abc" : "the first";
        CHECK(Holds("Test File", now));
        memcpy(between, sDisk, sizeof(between));
        for (full = 0; full < 2; full++) {
            int done = 0;

            for (two = 0; !done; two++) {
                memcpy(sDisk, between, sizeof(between));
                done = Save("second", two, full);
                CHECK(Holds("Test File", now)
                      || (!full && Holds("Test File", "second")));
            }
            CHECK(two > 4 && Files() == 1);
            CHECK(Holds("Test File", full ? now : "second"));
        }
    }
    CHECK(one > 6);
    memcpy(sDisk, old, sizeof(old));
}

/* The same for the first save of all: nothing or the whole of it, never a part. */
static void First_Save(void)
{
    static const char kText[] = "the first";
    File old[4], between[4];
    int one, two, ended = 0;

    memcpy(old, sDisk, sizeof(old));
    for (one = 0; !ended; one++) {
        int had;

        memset(sDisk, 0, sizeof(sDisk));
        ended = Save(kText, one, 0);
        had = Holds("Test File", kText);
        CHECK(had || Holds("Test File", ""));
        memcpy(between, sDisk, sizeof(between));
        for (two = 0; two < 40; two++) {        /* and of the next, on a full disk too */
            memcpy(sDisk, between, sizeof(between));
            (void)Save("second", two / 2, two & 1);
            CHECK(Holds("Test File", had ? kText : "") || Holds("Test File", "second"));
        }
    }
    CHECK(one > 7);
    memcpy(sDisk, old, sizeof(old));
}

/* The disk will not give the only one its name: nothing is written over it. */
static void Nameless(void)
{
    strcpy(Find(-2, 60, (ConstStr255Param)"\011Test File", 0)->name, "Test File.new");
    sBroken = 1;
    CHECK(!GkFile_Write("Test File", "xy", 2) && Holds("Test File", "abc"));
    sBroken = 0;
    CHECK(GkFile_Write("Test File", "abc", 3) && Files() == 1);
}

static void Preferences(void)
{
    sSystem7 = sNoFolder = 1;
    GkFile_Open("Test", 0);
    CHECK(Holds("Test File", "abc"));
    sNoFolder = 0;
    GkFile_Open("Test", 0);
    CHECK(Holds("Test File", ""));
    CHECK(GkFile_Write("Test File", "new", 3) && Holds("Test File", "new"));
    CHECK(Files() == 2 && (sDisk[0].folder == 701 || sDisk[1].folder == 701));
    sNoGestalt = 1;
    GkFile_Open("Test", 0);
    CHECK(Holds("Test File", "abc"));
    sNoGestalt = 0;
    sBits = 2;                          /* a System that has no FindFolder */
    GkFile_Open("Test", 0);
    CHECK(Holds("Test File", "abc"));
}

static void Long_Names(void)
{
    CHECK(GkFile_Write("A name of more than 27 letters", "long", 4));
    CHECK(Holds("A name of more than 27 lett", "long"));
    CHECK(Files() == 3);
}

/* For people: beside the program, wherever the settings are */
static void Text(void)
{
    File *f;

    sBits = 1;
    GkFile_Open("Test", 0);
    CHECK(!GkFile_Text("out", "hello", 5, 0) && Files() == 3);
    CHECK(GkFile_Text("out", "hello", 5, 1) && Files() == 4);
    f = Find(-2, 60, (ConstStr255Param)"\003out", 0);
    CHECK(f && f->length == 5 && f->type == 'TEXT' && f->creator == 'ttxt');
    CHECK(GkFile_Text("out", "bye", 3, 0) && f->length == 3 && f->bytes[0] == 'b');
    sFull = 1;
    CHECK(!GkFile_Text("out", "bye", 3, 0));
}

/* The old one is locked: it stays, and nothing is left beside it. */
static void Locked(void)
{
    char b[8];
    int before;

    memset(sDisk, 0, sizeof(sDisk));
    sFull = 0;
    CHECK(GkFile_Write("Locked", "old", 3));
    before = Files();
    sLocked = 1;
    CHECK(!GkFile_Write("Locked", "other", 5) && Files() == before);
    sLocked = 0;
    CHECK(GkFile_Read("Locked", b, 8) == 3);
}

TESTS(Mac_File)
{
    Beside_The_Program();
    Never_Lost();
    Refused();
    Never_Lost_Twice();
    First_Save();
    Nameless();
    Preferences();
    Long_Names();
    Text();
    Locked();
}
