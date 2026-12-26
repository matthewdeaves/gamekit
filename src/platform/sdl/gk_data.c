/* gk_data.c -- see gk_data.h. */
#include <SDL.h>
#include "gk_data.h"

/* What is loaded: the same twice is one, as on a Mac, where the system sees to it */
typedef struct Piece { struct Piece *next; unsigned long type; long size; short id; void *bytes; } Piece;
static Piece *sPieces;

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    const char *own = SDL_getenv("GAMEKIT_DATA");
    char *base;
    char path[1024];
    size_t got = 0;             /* mull-ignore: cxx_init_const, a newer SDL sets it too */
    Piece *p;

    for (p = sPieces; p && (p->type != type || p->id != id); p = p->next) {}
    if (p) {
        *size = p->size;
        return (unsigned char *)p->bytes;
    }
    base = own ? NULL : SDL_GetBasePath();
    SDL_snprintf(path, sizeof(path), "%s%s/%c%c%c%c-%d",
                 own ? own : base ? base : "", own ? "" : "data",
                 (int)(type >> 24 & 0xFF), (int)(type >> 16 & 0xFF),
                 (int)(type >> 8 & 0xFF), (int)(type & 0xFF), (int)id);
    SDL_free(base);
    p = (Piece *)SDL_calloc(1, sizeof(*p));
    if (p) p->bytes = SDL_LoadFile(path, &got);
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
