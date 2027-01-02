/* test_quiet.c -- Sounds that nobody hears, out of pretended data. */
#include <string.h>
#include "check.h"
#include "gk_data.h"
#include "gk_quiet.h"
#include "gk_snd.h"

enum { HEAD = 20 + GK_SND_HEAD, SAMPLES = 50 };
static unsigned char sData[3][HEAD + SAMPLES + 1];      /* and one that is no sample */
static int sLoads;

unsigned char *GkData_Load(unsigned long type, short id, long *size)
{
    CHECK(type == GK_TYPE('s', 'n', 'd', ' ') && id >= 200 && id < 203);
    sLoads++;
    *size = HEAD + SAMPLES;
    return id == 201 ? NULL : sData[id - 200];      /* one is not there */
}

static int All(const unsigned char *at, int value)
{
    int i;

    for (i = 0; i < SAMPLES && at[i] == value; i++) { }
    return i == SAMPLES;
}

TESTS(Quiet)
{
    unsigned char head[HEAD];
    GkSnd s;
    int i;

    for (i = 0; i < 3; i++) {
        memset(sData[i], 77, sizeof(sData[i]));
        memset(sData[i] + 24, 0, 3);
        sData[i][27] = SAMPLES;
    }
    memcpy(head, sData[0], HEAD);
    GkQuiet_Sounds(200, 0);
    CHECK(sLoads == 0);
    GkQuiet_Sounds(200, 2);
    CHECK(sLoads == 2 && All(sData[0] + HEAD, 128) && All(sData[2] + HEAD, 77));
    CHECK(memcmp(sData[0], head, HEAD) == 0 && sData[0][HEAD + SAMPLES] == 77);
    CHECK(GkSnd_Read(&s, sData[0], HEAD + SAMPLES) && s.length == SAMPLES);
    GkQuiet_Sounds(200, 3);
    CHECK(sLoads == 5 && All(sData[2] + HEAD, 128));
}
