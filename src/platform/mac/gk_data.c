/* gk_data.c -- see gk_data.h. As in Crown and Tusk mac/main.c 15eb569. */
#include <Memory.h>
#include <Resources.h>
#include "gk_data.h"

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    Handle h = GetResource((ResType)type, id);

    if (h == NULL || *h == NULL) return NULL;   /* there, but no room to load it */
    HNoPurge(h);
    MoveHHi(h);
    HLock(h);
    *size = GetHandleSize(h);
    return (unsigned char *)*h;
}

void GkData_Free(unsigned char *bytes)
{
    Handle h = bytes ? RecoverHandle((Ptr)bytes) : NULL;

    if (h == NULL) return;
    HUnlock(h);
    ReleaseResource(h);
}
