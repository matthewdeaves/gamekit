/* gk_mem.c -- see gk_mem.h. From a racing game, whose posters took the network's memory. */
#include <Memory.h>
#include "gk_mem.h"

int GkMem_Spare(long bytes)
{
    Ptr piece = NewPtr(bytes);          /* what lies in its way is moved, as for a real one */

    if (piece) DisposePtr(piece);
    return piece != NULL;
}
