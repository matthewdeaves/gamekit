/* gk_file.c -- see gk_file.h. From PeerChess mac/files.c 82bf55c; Deep Ping
 * has the like. */
#include <Files.h>
#include <Folders.h>
#include <Gestalt.h>
#include "gk_file.h"

static short sVolume;
static long sFolder;
static OSType sCreator;

void GkFile_Open(const char *program, unsigned long creator)
{
    long answer, folder;
    short volume;

    (void)program;
    sCreator = (OSType)creator;
    HGetVol(NULL, &sVolume, &sFolder);
    if (Gestalt(gestaltFindFolderAttr, &answer) == noErr && (answer & 1)
        && FindFolder(kOnSystemDisk, kPreferencesFolderType, kCreateFolder,
                      &volume, &folder) == noErr) {
        sVolume = volume;
        sFolder = folder;
    }
}

static const unsigned char *Pascal(const char *name)
{
    static unsigned char p[32];         /* no file's name is longer */
    short n;

    for (n = 0; n < 31 && name[n]; n++) p[n + 1] = (unsigned char)name[n];
    p[0] = (unsigned char)n;
    return p;
}

long GkFile_Read(const char *name, void *bytes, long size)
{
    short f;
    OSErr err;

    if (HOpen(sVolume, sFolder, Pascal(name), fsRdPerm, &f) != noErr) return 0;
    err = FSRead(f, &size, (Ptr)bytes);
    FSClose(f);
    return err == noErr || err == eofErr ? size : 0;
}

int GkFile_Write(const char *name, const void *bytes, long size)
{
    const unsigned char *file = Pascal(name);
    long n = size;
    short f;
    OSErr err;

    HCreate(sVolume, sFolder, file, sCreator, 'pref');
    if (HOpen(sVolume, sFolder, file, fsWrPerm, &f) != noErr) return 0;
    err = FSWrite(f, &n, (Ptr)bytes);
    if (err == noErr) err = SetEOF(f, size);
    if (FSClose(f) != noErr) return 0;
    return FlushVol(NULL, sVolume) == noErr && err == noErr;
}
