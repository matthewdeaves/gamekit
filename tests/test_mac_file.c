/* test_mac_file.c -- Small files on a Mac: in which folder, and whole or not
 * at all, on a pretended disk of four. */
#include <string.h>
#include "check.h"
#include "gk_data.h"
#include "gk_file.h"
#include "toolbox.h"

typedef struct { char name[32]; long folder, length; OSType creator, type; char bytes[100]; } File;
static File sDisk[4];           /* an empty name: free */
static File *sOpened;
static long sAt, sAsked;
static int sSystem7, sNoFolder, sFull, sBroken, sFlushed;
static long sBits = 1;          /* what Gestalt answers */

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

OSErr Gestalt(OSType what, long *answer)
{
    CHECK(what == gestaltFindFolderAttr);
    *answer = sBits;
    return (OSErr)(sSystem7 ? noErr : -1);
}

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

    if (f) return -48;                  /* it is there, and stays as it is */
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
    if (!f) return fnfErr;
    f->name[0] = 0;
    return noErr;
}

OSErr HRename(short volume, long dir, ConstStr255Param from, ConstStr255Param to)
{
    File *f = Find(volume, dir, from, 0);

    if (!f || Find(volume, dir, to, 0) || sBroken) return ioErr;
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
    sAsked = *n;
    CHECK(f == 5);
    memcpy(sOpened->bytes + sAt, p, (size_t)*n);
    sAt += *n;
    if (sAt > sOpened->length) sOpened->length = sAt;
    return (OSErr)(sFull ? -34 : noErr);        /* full: only a part of it */
}

OSErr SetEOF(short f, long size) { CHECK(f == 5); sOpened->length = size; return noErr; }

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

    GkFile_Open("Test", GK_TYPE('T', 'e', 's', 't'));
    CHECK(GkFile_Read("Test File", b, 20) == 0);
    CHECK(GkFile_Write("Test File", "0123456789", 10));
    CHECK(Files() == 1 && !strcmp(sDisk[0].name, "Test File"));
    CHECK(sDisk[0].folder == 602 && sFlushed > 0);
    CHECK(sDisk[0].creator == 'Test' && sDisk[0].type == 'pref');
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

TESTS(Mac_File)
{
    Beside_The_Program();
    Never_Lost();
    Preferences();
    Long_Names();
    Text();
}
