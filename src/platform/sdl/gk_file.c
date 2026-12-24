/* gk_file.c -- see gk_file.h. */
#include <SDL.h>
#include <stdio.h>
#include "gk_file.h"

#define PATH 1024

static char sFolder[PATH - 64];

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

    SDL_snprintf(path, sizeof(path), "%s%s", sFolder, name);
    f = fopen(path, "rb");
    if (!f) return 0;
    n = fread(bytes, 1, (size_t)size, f);
    fclose(f);
    return (long)n;
}

/* Into a new file, which then takes the old one's place: whoever stops in the
 * middle keeps the old one. */
int GkFile_Write(const char *name, const void *bytes, long size)
{
    char path[PATH], fresh[PATH];
    FILE *f;
    int ok;

    SDL_snprintf(path, sizeof(path), "%s%s", sFolder, name);
    SDL_snprintf(fresh, sizeof(fresh), "%s%s.new", sFolder, name);
    f = fopen(fresh, "wb");
    if (!f) return 0;
    ok = fwrite(bytes, 1, (size_t)size, f) == (size_t)size;
    ok = fclose(f) == 0 && ok;
    if (ok && rename(fresh, path) == 0) return 1;
    remove(fresh);
    return 0;
}
