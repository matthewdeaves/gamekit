/* gk_file.c -- see gk_file.h. */
#include <SDL.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include "gk_file.h"

#define PATH 1024

/* A name as a Mac takes it: two that differ later on are one file here too */
#define NAMED "%.*s"
#define CUT(name) GK_FILE_NAME, name

static char sFolder[PATH - 64];         /* "": there is none yet */

void GkFile_Open(const char *program, unsigned long creator)
{
    const char *own = SDL_getenv("GAMEKIT_SAVES");
    char *kept = own ? NULL : SDL_GetPrefPath("", program);

    (void)creator;
    if (own) SDL_snprintf(sFolder, sizeof(sFolder), "%s/", own);
    else if (kept) SDL_strlcpy(sFolder, kept, sizeof(sFolder));
    SDL_free(kept);
}

long GkFile_Read(const char *name, void *bytes, long size)
{
    char path[PATH];
    FILE *f;
    size_t n;

    if (!sFolder[0]) return 0;
    SDL_snprintf(path, sizeof(path), "%s" NAMED, sFolder, CUT(name));
    f = fopen(path, "rb");
    if (!f) return 0;
    n = fread(bytes, 1, (size_t)size, f);
    fclose(f);
    return (long)n;
}

/* 0: not all of it. On the disk itself when it comes back: else a machine that
 * loses its power has the new name and not what is in the file. */
static int Fill(const char *path, const void *bytes, long size)
{
    FILE *f = fopen(path, "wb");
    int ok;

    if (!f) return 0;
    ok = fwrite(bytes, 1, (size_t)size, f) == (size_t)size;
    if (fflush(f) != 0) ok = 0;
    if (ok && fsync(fileno(f)) != 0) ok = 0;
    return fclose(f) == 0 && ok;
}

/* The new name is in the folder, which must be on the disk too, if the disk can. */
static int Keep_Folder(void)
{
    int f = open(sFolder, O_RDONLY);
    int ok;

    if (f < 0) return 0;                /* mull-ignore: cxx_lt_to_le, 0 is the keyboard's */
    ok = fsync(f) == 0 || errno == EINVAL;
    close(f);
    return ok;
}

/* Into a new file, which then takes the old one's place: whoever stops in the
 * middle keeps the old one. */
int GkFile_Write(const char *name, const void *bytes, long size)
{
    char path[PATH], fresh[PATH];

    if (!sFolder[0]) return 0;
    SDL_snprintf(path, sizeof(path), "%s" NAMED, sFolder, CUT(name));
    SDL_snprintf(fresh, sizeof(fresh), "%s" NAMED ".new", sFolder, CUT(name));
    if (Fill(fresh, bytes, size) && rename(fresh, path) == 0) return Keep_Folder();
    remove(fresh);
    return 0;
}

int GkFile_Text(const char *name, const char *text, long size, int make)
{
    char path[GK_FILE_NAME + 1];
    FILE *f;

    SDL_snprintf(path, sizeof(path), NAMED, CUT(name));
    f = make ? NULL : fopen(path, "rb");
    if (f) fclose(f);
    return (make || f) && Fill(path, text, size);
}
