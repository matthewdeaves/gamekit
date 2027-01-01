/* gk_data.c -- see gk_data.h. */
#include <stdlib.h>
#include <SDL.h>
#include "gk_data.h"

/* What is loaded: the same twice is one, as on a Mac, where the system sees to it */
typedef struct Piece { struct Piece *next; unsigned long type; long size; short id; void *bytes; } Piece;
static Piece *sPieces;

/* The file, open; NULL: there is none */
static SDL_RWops *Open_File(unsigned long type, short id)
{
    const char *own = getenv("GAMEKIT_DATA");     /* SDL 3 would tell what was at the start */
    char *base = own ? NULL : SDL_GetBasePath();
    char path[1024];

    SDL_snprintf(path, sizeof(path), "%s%s/%c%c%c%c-%d",
                 own ? own : base ? base : "", own ? "" : "data",
                 (int)(type >> 24 & 0xFF), (int)(type >> 16 & 0xFF),
                 (int)(type >> 8 & 0xFF), (int)(type & 0xFF), (int)id);
    SDL_free(base);
    return SDL_RWFromFile(path, "rb");
}

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    SDL_RWops *file;
    size_t got = 0;             /* mull-ignore: cxx_init_const, a newer SDL sets it too */
    Piece *p;

    for (p = sPieces; p && (p->type != type || p->id != id); p = p->next) {}
    if (p) {
        *size = p->size;
        return (unsigned char *)p->bytes;
    }
    p = (Piece *)SDL_calloc(1, sizeof(*p));
    file = p ? Open_File(type, id) : NULL;
    if (file) p->bytes = SDL_LoadFile_RW(file, &got, 1);
    *size = (long)got;
    if (!p || !p->bytes) {
        SDL_free(p);
        return NULL;
    }
    p->type = type;
    p->id = id;
    p->size = *size;
    p->next = sPieces;
    sPieces = p;
    return (unsigned char *)p->bytes;
}

void GkData_Free(unsigned char *bytes)
{
    Piece **at = &sPieces, *p;

    while (*at && (*at)->bytes != bytes) at = &(*at)->next;
    p = *at;
    if (!p) return;
    *at = p->next;
    SDL_free(bytes);
    SDL_free(p);
}

long GkData_Into(unsigned long type, short id, void *to, long room)
{
    SDL_RWops *file = Open_File(type, id);
    long size;

    if (!file) return 0;
    size = (long)SDL_RWsize(file);
    /* mull-ignore-next: cxx_lt_to_le, none of 0 bytes */
    if (size < 0 || (to && (size > room || SDL_RWread(file, to, 1, (size_t)size) != (size_t)size))) size = 0;
    SDL_RWclose(file);
    return size;
}
