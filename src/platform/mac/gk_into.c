/* gk_into.c -- GkData_Into of gk_data.h. New: a racing game's packs cut an SE's heap up.
 * Not with ReadPartialResource, which came with System 7. */
#include <Files.h>
#include <Resources.h>
#include "gk_data.h"

static int Read_At(short file, long at, void *to, long size)
{
    long n = size;

    return SetFPos(file, fsFromStart, at) == noErr && FSRead(file, &n, (Ptr)to) == noErr;
}

/* The file begins with where its data and its map are. The map's line about the resource
 * has, after 4 bytes, one of flags and three that say where in the data it lies, behind
 * its length. */
static int Read_Out(Handle h, void *to, long size)
{
    const short file = HomeResFile(h);
    const long line = RsrcMapEntry(h);
    int start[2], place;
    long was;
    int ok;

    if (GetFPos(file, &was) != noErr) return 0;
    ok = Read_At(file, 0, start, sizeof(start))
        && Read_At(file, start[1] + line + 4, &place, sizeof(place))
        && Read_At(file, start[0] + (place & 0xFFFFFF) + 4, to, size);
    (void)SetFPos(file, fsFromStart, was);
    return ok;
}

long GkData_Into(unsigned long type, short id, void *to, long room)
{
    Handle h;
    long size;

    SetResLoad(false);
    h = GetResource((ResType)type, id);
    SetResLoad(true);
    if (h == NULL) return 0;
    size = GetResourceSizeOnDisk(h);    /* -1: the disk is out */
    /* mull-ignore-next: cxx_lt_to_le, none of 0 bytes */
    if (size < 0 || (to && (size > room || !Read_Out(h, to, size)))) size = 0;
    if (*h == NULL) ReleaseResource(h); /* else somebody has it, and keeps it */
    return size;
}
