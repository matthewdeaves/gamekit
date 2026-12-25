/* gk_file.c -- see gk_file.h. From PeerChess mac/files.c 82bf55c; Deep Ping
 * has the like. */
#include <Files.h>
#include <Folders.h>
#include <Gestalt.h>
#include "gk_file.h"
#include "gk_mac.h"

static short sVolume;
static long sFolder;
static OSType sCreator;
static short sOpen;

void GkFile_Open(const char *program, unsigned long creator)
{
    long folder;
    short volume;

    (void)program;
    sCreator = (OSType)creator;
    sOpen = 1;
    HGetVol(NULL, &sVolume, &sFolder);
    if ((GkMac_Gestalt(gestaltFindFolderAttr) & 1)
        && FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder,
                      &volume, &folder) == noErr) {
        sVolume = volume;
        sFolder = folder;
    }
}

/* The name cut to GK_FILE_NAME letters, with something after it: at most the
 * 31 that a disk takes. */
static void Pascal(unsigned char *p, const char *name, const char *after)
{
    short n;

    for (n = 0; n < GK_FILE_NAME && name[n]; n++) p[n + 1] = (unsigned char)name[n];
    while (*after) p[++n] = (unsigned char)*after++;
    p[0] = (unsigned char)n;
}

/* A save's three files: the one itself, what is being written, and the one before.
 * With these calls in this order a Mac may stop between any two of them, or refuse
 * any, and one of the three is whole:
 *     write .new;  the old one becomes .old;  .new takes its name;  .old goes
 * So .new is whole if the file itself is not there. */
typedef struct { unsigned char itself[32], fresh[32], old[32]; } Names;

static void Name(Names *n, const char *name)
{
    Pascal(n->itself, name, "");
    Pascal(n->fresh, name, ".new");
    Pascal(n->old, name, ".old");
}

static OSErr Becomes(const unsigned char *from, const unsigned char *to)
{
    return HRename(sVolume, sFolder, from, to);
}

long GkFile_Read(const char *name, void *bytes, long size)
{
    Names n;
    short f;
    OSErr err;

    if (!sOpen) return 0;
    Name(&n, name);
    if (HOpen(sVolume, sFolder, n.itself, fsRdPerm, &f) != noErr
        && HOpen(sVolume, sFolder, n.fresh, fsRdPerm, &f) != noErr
        && HOpen(sVolume, sFolder, n.old, fsRdPerm, &f) != noErr) return 0;
    err = FSRead(f, &size, (Ptr)bytes);
    FSClose(f);
    return err == noErr || err == eofErr ? size : 0;
}

/* All of an existing file; 0: the disk is full, or locked. */
static int Fill(short volume, long folder, const unsigned char *file,
                const void *bytes, long size)
{
    long n = size;
    short f;
    OSErr err;

    if (HOpen(volume, folder, file, fsWrPerm, &f) != noErr) return 0;
    err = FSWrite(f, &n, (Ptr)bytes);
    if (err == noErr) err = SetEOF(f, size);
    if (FSClose(f) != noErr) err = ioErr;       /* mull-ignore: cxx_assign_const, any error will do */
    return FlushVol(NULL, volume) == noErr && err == noErr;
}

/* What a stop in the last save left is put right. 0: the disk will not have it. */
static int Settled(const Names *n)
{
    OSErr err = Becomes(n->fresh, n->itself);

    if (err == fnfErr) err = Becomes(n->old, n->itself);
    if (err != noErr && err != fnfErr && err != dupFNErr) return 0;
    HDelete(sVolume, sFolder, n->old);
    return 1;
}

/* The first save of all has an empty one before it, for what is said at Names. */
int GkFile_Write(const char *name, const void *bytes, long size)
{
    Names n;

    if (!sOpen) return 0;
    Name(&n, name);
    if (!Settled(&n)) return 0;
    HCreate(sVolume, sFolder, n.itself, sCreator, 'pref');
    HCreate(sVolume, sFolder, n.fresh, sCreator, 'pref');
    if (Fill(sVolume, sFolder, n.fresh, bytes, size)
        && Becomes(n.itself, n.old) == noErr) {         /* not if it is locked, say */
        if (Becomes(n.fresh, n.itself) == noErr) {
            HDelete(sVolume, sFolder, n.old);
            return FlushVol(NULL, sVolume) == noErr;
        }                                   /* else it is read, and put back, from .old */
    }
    HDelete(sVolume, sFolder, n.fresh);
    return 0;
}

int GkFile_Text(const char *name, const char *text, long size, int make)
{
    unsigned char file[32];
    short volume;
    long folder;

    HGetVol(NULL, &volume, &folder);
    Pascal(file, name, "");
    if (make) HCreate(volume, folder, file, 'ttxt', 'TEXT');
    return Fill(volume, folder, file, text, size);
}
