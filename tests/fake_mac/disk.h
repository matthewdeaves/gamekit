/* disk.h -- A pretended disk of four files, for one test program: where a Mac may stop,
 * and what may go wrong. For a game's tests too: include check.h and toolbox.h first. */
#ifndef FAKE_DISK_H
#define FAKE_DISK_H

#include <setjmp.h>
#include <string.h>

typedef struct { char name[32]; long folder, length; OSType creator, type; char bytes[100]; } File;
static File sDisk[4];           /* an empty name: free */
static File *sOpened;
static long sAt, sAsked;
static int sFull, sBroken, sFlushed, sLocked;
static int sGood, sRefused;     /* so many renames that go well, and then so many that do not */
static const char *sFailing;    /* a call by its name that gives ioErr, */
static int sFailsAfter;         /* after going well so many times */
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

/* Whether this call is to go wrong now: sFailing = "FSClose", sFailsAfter = 0 */
static int Fails(const char *call)
{
    return sFailing && !strcmp(sFailing, call) && sFailsAfter-- == 0;
}

static int Files(void)
{
    int i, n = 0;

    for (i = 0; i < 4; i++) n += sDisk[i].name[0] != 0;
    return n;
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
    if (Fails("SetEOF")) return ioErr;
    sOpened->length = size;
    return noErr;
}

OSErr FSClose(short f)
{
    CHECK(f == 5 && sOpened);
    sOpened = NULL;
    return (OSErr)(sBroken || Fails("FSClose") ? ioErr : noErr);
}

OSErr FlushVol(void *name, short v)
{
    CHECK(!name && v < 0);
    sFlushed++;
    return (OSErr)(Fails("FlushVol") ? ioErr : noErr);
}

OSErr GetFPos(short f, long *at)
{
    CHECK(f == 5);
    *at = sAt;
    return (OSErr)(Fails("GetFPos") ? ioErr : noErr);
}

#endif
