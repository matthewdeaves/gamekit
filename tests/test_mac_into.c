/* test_mac_into.c -- A resource read into the game's own memory, out of a pretended file
 * whose map and bytes lie as Inside Macintosh I says. */
#include <string.h>
#include "check.h"
#include "gk_into.h"
#include "toolbox.h"

/* The file: a header of 16 bytes, the data from 20 on, the map from 60 on. The second
 * resource is ours: 6 bytes. Its line in the map is 38 bytes behind the map's start. */
enum { DATA = 20, MAP = 60, LINE = 38, OURS = 9, SIZE = 6, WAS = 33 };
static unsigned char sFile[128];
static Ptr sIn;                 /* the bytes if somebody has loaded them; NULL: nobody */
static int sLoads = 1, sReleased, sFailsAt, sCalls, sNoSize;
static long sAt = WAS;

static void Put(int at, unsigned int v) { memcpy(sFile + at, &v, sizeof(v)); }

static void Make_File(void)
{
    memset(sFile, 0xEE, sizeof(sFile));
    Put(0, DATA);
    Put(4, MAP);
    Put(MAP + LINE + 4, 0x24000000U | OURS);    /* flags before the place */
    memcpy(sFile + DATA + OURS + 4, "sprite", SIZE);
}

void SetResLoad(Boolean load) { sLoads = load; }
Handle GetResource(ResType type, short id)
{
    CHECK(type == 'PACK' && !sLoads);           /* no memory for it, not for a moment */
    return id == 128 ? &sIn : NULL;
}
void ReleaseResource(Handle h) { CHECK(h == &sIn && sLoads && !sIn); sReleased++; }
long GetResourceSizeOnDisk(Handle h) { CHECK(h == &sIn); return sNoSize ? -1 : SIZE; }
long RsrcMapEntry(Handle h) { CHECK(h == &sIn); return LINE; }
short HomeResFile(Handle h) { CHECK(h == &sIn && !sReleased); return 7; }

static int Fails(void) { return ++sCalls == sFailsAt; }

OSErr GetFPos(short f, long *at)
{
    CHECK(f == 7);
    if (Fails()) return -35;
    *at = sAt;
    return noErr;
}

OSErr SetFPos(short f, short from, long at)
{
    CHECK(f == 7 && from == fsFromStart && at >= 0 && at < (long)sizeof(sFile));
    if (Fails()) return -35;
    sAt = at;
    return noErr;
}

OSErr FSRead(short f, long *n, void *to)
{
    CHECK(f == 7);
    if (Fails()) return ioErr;
    memcpy(to, sFile + sAt, (size_t)*n);
    sAt += *n;
    return noErr;
}

#define PACK GK_TYPE('P', 'A', 'C', 'K')
static char sTo[10];

/* What a call gives, with room for so much, and nothing written behind it */
static long Into(short id, long room)
{
    long n;

    memset(sTo, '.', sizeof(sTo));
    sCalls = sReleased = 0;
    n = GkData_Into(PACK, id, sTo, room);
    CHECK(sLoads && !memcmp(sTo + SIZE, "....", 4));
    return n;
}

static int Untouched(void) { return !memcmp(sTo, "......", SIZE); }

static void Fits_Or_Not(void)
{
    CHECK(Into(128, 10) == SIZE && !memcmp(sTo, "sprite", SIZE) && sReleased == 1 && sAt == WAS);
    CHECK(Into(128, SIZE) == SIZE && !memcmp(sTo, "sprite", SIZE));
    CHECK(Into(128, SIZE - 1) == 0 && Untouched() && sReleased == 1 && sCalls == 0);
    CHECK(Into(129, 10) == 0 && Untouched() && !sReleased);
    sReleased = sCalls = 0;
    CHECK(GkData_Into(PACK, 128, NULL, 0) == SIZE && sReleased == 1 && sCalls == 0);
    sNoSize = 1;                                /* the disk is out */
    CHECK(Into(128, 10) == 0 && Untouched() && sReleased == 1 && sCalls == 0);
    CHECK(GkData_Into(PACK, 128, NULL, 0) == 0);
    sNoSize = 0;
}

/* Any call on the way may fail: 0, and the file's place is what it was. */
static void Cannot_Be_Read(void)
{
    int i;

    for (i = 1; i <= 7; i++) {                  /* the place, and three times go and read */
        sFailsAt = i;
        CHECK(Into(128, 10) == 0 && Untouched() && sReleased == 1 && sAt == WAS);
    }
    sFailsAt = 0;
    CHECK(Into(128, 10) == SIZE);
}

/* Somebody has it in memory, changed perhaps: what ships is read, and he keeps his. */
static void Loaded_Already(void)
{
    static char mine[] = "SPRITE";

    sIn = mine;
    CHECK(Into(128, 10) == SIZE && !memcmp(sTo, "sprite", SIZE) && !sReleased);
    CHECK(Into(128, 2) == 0 && Untouched() && !sReleased);
    sIn = NULL;
}

TESTS(Mac_Into)
{
    Make_File();
    Fits_Or_Not();
    Cannot_Be_Read();
    Loaded_Already();
}
