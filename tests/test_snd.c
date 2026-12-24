/* test_snd.c -- The samples of a 'snd ' as its header says, but never more than
 * there are. */
#include <string.h>
#include "check.h"
#include "gk_snd.h"

static union { short even; unsigned char b[80]; } sData;

/* What a header that says `said` gives when there are `size` bytes in all */
static long Length(unsigned long said, long size)
{
    GkSnd s;

    memset(sData.b, 0x55, sizeof(sData.b));
    sData.b[24] = (unsigned char)(said >> 24);
    sData.b[25] = (unsigned char)(said >> 16);
    sData.b[26] = (unsigned char)(said >> 8);
    sData.b[27] = (unsigned char)said;
    if (!GkSnd_Read(&s, sData.b, size)) return -1;
    CHECK(s.at == sData.b + 42);
    CHECK(sData.b[24] == 0 && sData.b[25] == 0 && sData.b[26] == 0
          && sData.b[27] == s.length);          /* the header agrees now */
    CHECK(sData.b[23] == 0x55 && sData.b[28] == 0x55);
    return s.length;
}

TESTS(Snd)
{
    CHECK(Length(38, 80) == 38);
    CHECK(Length(37, 80) == 37);
    CHECK(Length(1, 80) == 1);
    CHECK(Length(39, 80) == 38);
    CHECK(Length(0xFFFFFFFFUL, 80) == 38 && Length(1UL << 16, 80) == 38);
    CHECK(Length(0, 80) == -1);
    CHECK(Length(5, 43) == 1);
    CHECK(Length(5, 42) == -1 && Length(5, 3) == -1 && Length(5, 0) == -1);
}
