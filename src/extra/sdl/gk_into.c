/* gk_into.c -- see gk_into.h. */
#include <SDL.h>
#include "../../platform/sdl/gk_sdl.h"
#include "gk_into.h"

long GkData_Into(unsigned long type, short id, void *to, long room)
{
    SDL_RWops *file = GkSdl_File(type, id);
    long size;

    if (!file) return 0;
    size = (long)SDL_RWsize(file);
    /* mull-ignore-next: cxx_lt_to_le, none of 0 bytes */
    if (size < 0 || (to && (size > room || SDL_RWread(file, to, 1, (size_t)size) != (size_t)size))) size = 0;
    SDL_RWclose(file);
    return size;
}
