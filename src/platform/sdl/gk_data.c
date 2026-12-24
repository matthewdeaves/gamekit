/* gk_data.c -- see gk_data.h. */
#include <SDL.h>
#include "gk_data.h"

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    const char *own = SDL_getenv("GAMEKIT_DATA");
    char *base = own ? NULL : SDL_GetBasePath();
    char path[1024];
    size_t got = 0;             /* mull-ignore: cxx_init_const, a newer SDL sets it too */
    void *bytes;

    SDL_snprintf(path, sizeof(path), "%s%s/%c%c%c%c-%d",
                 own ? own : base ? base : "", own ? "" : "data",
                 (int)(type >> 24 & 0xFF), (int)(type >> 16 & 0xFF),
                 (int)(type >> 8 & 0xFF), (int)(type & 0xFF), (int)id);
    SDL_free(base);
    bytes = SDL_LoadFile(path, &got);
    *size = (long)got;
    return (unsigned char *)bytes;
}

void GkData_Free(unsigned char *bytes)
{
    SDL_free(bytes);
}
