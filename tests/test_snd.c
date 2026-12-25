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

static void Words(void)
{
    unsigned char words[4 * 20 + 1], in[20];
    int i, n, wrong = 0;

    for (i = 0; i < 20; i++) in[i] = (unsigned char)(i + 1);
    for (n = 0; n <= 20; n++) {
        memset(words, 99, sizeof(words));
        GkSnd_Words(words, in, (short)n);
        for (i = 0; i < 20; i++) {
            const int want = i < n ? in[i] : 99;

            if (words[4 * i] != want || words[4 * i + 2] != want) wrong++;
            if (words[4 * i + 1] != 99 || words[4 * i + 3] != 99) wrong++;
        }
        if (words[80] != 99) wrong++;
    }
    CHECK(wrong == 0);                  /* the low bytes are the disk drive's */
}

static int Half(int v, int times)
{
    while (times-- > 0) v = (v - (v & 1)) / 2;  /* down, also below 0 */
    return v;
}

static void Two_Loops(void)
{
    signed char a[GK_SND_TICK], b[GK_SND_TICK];
    unsigned char out[GK_SND_TICK + 1];
    int i, k, wrong = 0;

    for (k = 0; k < 16; k++) {
        const int soft_a = k & 3, soft_b = k >> 2;

        for (i = 0; i < GK_SND_TICK; i++) {
            a[i] = (signed char)(Roll(256) - 128);
            b[i] = (signed char)(Roll(256) - 128);
        }
        out[GK_SND_TICK] = 77;
        GkSnd_Add(out, a, (short)soft_a, b, (short)soft_b);
        for (i = 0; i < GK_SND_TICK; i++)
            wrong += out[i] != ((128 + Half(a[i], soft_a) + Half(b[i], soft_b)) & 255);
        wrong += out[GK_SND_TICK] != 77;
    }
    CHECK(wrong == 0);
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
    Words();
    Two_Loops();
}
