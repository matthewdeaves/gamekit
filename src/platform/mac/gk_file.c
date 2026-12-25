/* gk_file.c -- see gk_file.h. From PeerChess mac/files.c 82bf55c; Deep Ping
 * has the like. */
#include <Files.h>
#include <Folders.h>
#include <Gestalt.h>
#include "gk_file.h"

static short sVolume;
static long sFolder;
static OSType sCreator;
static short sOpen;

void GkFile_Open(const char *program, unsigned long creator)
{
    long answer, folder;
    short volume;

    (void)program;
    sCreator = (OSType)creator;
    sOpen = 1;
    HGetVol(NULL, &sVolume, &sFolder);
    if (Gestalt(gestaltFindFolderAttr, &answer) == noErr && (answer & 1)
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

long GkFile_Read(const char *name, void *bytes, long size)
{
    unsigned char file[32], fresh[32];
    short f;
    OSErr err;

    if (!sOpen) return 0;
    Pascal(file, name, "");
    Pascal(fresh, name, ".new");
    if (HOpen(sVolume, sFolder, file, fsRdPerm, &f) != noErr
        && HOpen(sVolume, sFolder, fresh, fsRdPerm, &f) != noErr) return 0;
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

/* Into a new file, which then takes the old one's place. If the Mac stops
 * between the last two calls, the new one is all there is: the reader takes it,
 * and the next save gives it its name before it writes another. Never is it
 * written without an old one, an empty one the first time: so the reader never
 * gets the half of it. */
int GkFile_Write(const char *name, const void *bytes, long size)
{
    unsigned char file[32], fresh[32];
    OSErr err;

    if (!sOpen) return 0;
    Pascal(file, name, "");
    Pascal(fresh, name, ".new");
    err = HRename(sVolume, sFolder, fresh, file);
    if (err != noErr && err != fnfErr && err != dupFNErr) return 0;
    HCreate(sVolume, sFolder, file, sCreator, 'pref');
    HCreate(sVolume, sFolder, fresh, sCreator, 'pref');
    if (!Fill(sVolume, sFolder, fresh, bytes, size)) {
        HDelete(sVolume, sFolder, fresh);
        return 0;
    }
    err = HDelete(sVolume, sFolder, file);
    if (err != noErr && err != fnfErr) {        /* locked, say: the old one stays */
        HDelete(sVolume, sFolder, fresh);
        return 0;
    }
    return HRename(sVolume, sFolder, fresh, file) == noErr
        && FlushVol(NULL, sVolume) == noErr;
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
