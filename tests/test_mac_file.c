/* test_mac_file.c -- A small file on a Mac: in which folder, and whole or not
 * at all. One file is pretended. */
#include <string.h>
#include "check.h"
#include "gk_data.h"
#include "gk_file.h"
#include "toolbox.h"

static char sFile[100];
static long sLength = -1, sAt, sFolder;
static int sSystem7, sOpen, sNoFolder, sFull, sFlushed;
static OSType sCreator;
static long sBits = 1, sWritten; /* what Gestalt answers; the last write */
static int sLetters;             /* of the last name */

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

static int Named(ConstStr255Param name)
{
    return name[0] == 9 && !memcmp(name + 1, "Test File", 9);
}

OSErr HCreate(short volume, long dir, ConstStr255Param name, OSType creator, OSType type)
{
    CHECK(Named(name) && type == 'pref');
    sFolder = dir * 10 - volume;
    sCreator = creator;
    if (sLength < 0) sLength = 0;
    return noErr;
}

OSErr HOpen(short volume, long dir, ConstStr255Param name, int permission, short *f)
{
    CHECK(permission == fsRdPerm || permission == fsWrPerm);
    sLetters = name[0];
    if (!Named(name) || sLength < 0 || dir * 10 - volume != sFolder) return fnfErr;
    sOpen++;
    sAt = 0;
    *f = 5;
    return noErr;
}

OSErr FSRead(short f, long *n, void *p)
{
    long left = sLength - sAt, want = *n;

    CHECK(f == 5 && sOpen == 1);
    if (*n > left) *n = left;
    memcpy(p, sFile + sAt, (size_t)*n);
    return (OSErr)(want > left ? eofErr : noErr);
}

OSErr FSWrite(short f, long *n, const void *p)
{
    CHECK(f == 5 && sOpen == 1);
    if (sFull) return -34;
    memcpy(sFile + sAt, p, (size_t)*n);
    sAt += *n;
    sWritten = *n;
    if (sAt > sLength) sLength = sAt;
    return noErr;
}

OSErr SetEOF(short f, long size) { CHECK(f == 5); sLength = size; return noErr; }
OSErr FSClose(short f) { CHECK(f == 5); sOpen--; return noErr; }
OSErr FlushVol(void *name, short v) { CHECK(!name && v < 0); sFlushed++; return noErr; }

TESTS(Mac_File)
{
    char b[20];

    GkFile_Open("Test", GK_TYPE('T', 'e', 's', 't'));
    CHECK(GkFile_Read("Test File", b, 20) == 0);
    CHECK(GkFile_Write("Test File", "0123456789", 10));
    CHECK(sFolder == 602 && sCreator == 'Test' && sFlushed == 1 && sOpen == 0);
    CHECK(GkFile_Write("Test File", "abc", 3) && sLength == 3 && sWritten == 3);
    CHECK(GkFile_Read("Test File", b, 20) == 3 && !memcmp(b, "abc", 3));
    CHECK(GkFile_Read("Test File", b, 2) == 2);
    sFull = 1;
    CHECK(!GkFile_Write("Test File", "x", 1) && sOpen == 0);
    sFull = 0;

    sSystem7 = sNoFolder = 1;
    GkFile_Open("Test", 0);
    CHECK(GkFile_Read("Test File", b, 20) == 3);
    sNoFolder = 0;
    GkFile_Open("Test", 0);
    CHECK(GkFile_Read("Test File", b, 20) == 0);
    CHECK(GkFile_Write("Test File", "new", 3) && sFolder == 701);
    sBits = 2;                          /* a System that has no FindFolder */
    GkFile_Open("Test", 0);
    CHECK(GkFile_Read("Test File", b, 20) == 0);
    CHECK(GkFile_Read("A name of more than 31 letters, too long", b, 20) == 0);
    CHECK(sLetters == 31);
}
