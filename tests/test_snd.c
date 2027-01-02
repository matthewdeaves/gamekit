/* test_snd.c -- The samples of a 'snd ' as its header says, but never more than
 * there are. */
#include <string.h>
#include "check.h"
#include "gk_se_words.h"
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
    CHECK(s.at == sData.b + 42 && s.tick == 185);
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

/* Each sample twice, as if by GkSnd_Words, but the front begins 6 words later */
static void Doubled(void)
{
    static union { short even; unsigned char b[2 * GK_SND_TICK + 2]; } in;
    static unsigned char words[2 * 370 + 1];
    GkSnd s;
    int i, wrong = 0;

    memset(in.b, 9, sizeof(in.b));
    for (i = 0; i < GK_SND_TICK; i++) in.b[i] = (unsigned char)(i * 7 + 1);
    s.at = in.b;
    s.length = s.tick = GK_SND_TICK;
    GkSnd_Double(&s);
    CHECK(s.at == in.b && s.length == 370 && s.tick == 370 && in.b[370] == 9);
    for (i = 0; i < 370; i++) wrong += in.b[i] != (unsigned char)(i / 2 * 7 + 1);
    memset(words, 99, sizeof(words));
    for (i = 0; i < 370; i++) in.b[i] = (unsigned char)(i * 3 + i / 256);
    GkSe_Words(words, in.b);
    for (i = 0; i < 370; i++) {
        wrong += words[2 * ((i + 12) % 370)] != in.b[i];
        wrong += words[2 * i + 1] != 99;
    }
    CHECK(wrong == 0 && words[740] == 99);
}

/* A tick for the Sound Manager, at the sound's own rate and at twice that */
static void Mixed(void)
{
    static unsigned char sum[371], in[GK_SND_TICK + 20];
    GkSnd s;
    int i, wrong = 0;

    for (i = 0; i < GK_SND_TICK + 20; i++) in[i] = (unsigned char)(i * 7 + 1);
    memset(sum, 130, sizeof(sum));
    s.at = in;
    s.length = GK_SND_TICK + 20;
    s.tick = GK_SND_TICK;
    CHECK(GkSnd_Mix(sum, GK_SND_TICK, &s) == GK_SND_TICK);
    for (i = 0; i < GK_SND_TICK; i++) {
        const int loud = 2 + in[i];

        wrong += sum[i] != (loud > 255 ? 255 : loud);
    }
    CHECK(wrong == 0 && sum[GK_SND_TICK] == 130);
    memset(sum, 126, 1);
    in[0] = 1;
    CHECK(GkSnd_Mix(sum, GK_SND_TICK, &s) == GK_SND_TICK && sum[0] == 0);
    memset(sum, 128, sizeof(sum));
    CHECK(GkSnd_Mix(sum, 2 * GK_SND_TICK, &s) == GK_SND_TICK);
    for (i = 0; i < GK_SND_TICK; i++) {
        wrong += sum[2 * i] != in[i];
        wrong += sum[2 * i + 1] != (in[i] + in[i + 1]) / 2;
    }
    CHECK(wrong == 0 && sum[370] == 128);
    s.length = GK_SND_TICK + 1;                 /* the last one has no next */
    CHECK(GkSnd_Mix(sum, GK_SND_TICK, &s) == GK_SND_TICK + 1);
    s.length = 3;
    sum[0] = sum[1] = sum[2] = 128;
    CHECK(GkSnd_Mix(sum, GK_SND_TICK, &s) == 3);
    CHECK(sum[0] == 1 && sum[1] == 8 && sum[2] == 128);
}

static int Half(int v, int times)
{
    while (times-- > 0) v = (v - (v & 1)) / 2;  /* down, also below 0 */
    return v;
}

static void Softer(void)
{
    signed char in[GK_SND_TICK];
    unsigned char out[GK_SND_TICK + 1];
    int i, halves, wrong = 0;

    for (halves = 0; halves < 8; halves++) {
        for (i = 0; i < GK_SND_TICK; i++) in[i] = (signed char)(Roll(256) - 128);
        out[GK_SND_TICK] = 77;
        GkSnd_Soft(out, in, (short)halves);
        for (i = 0; i < GK_SND_TICK; i++) wrong += out[i] != 128 + Half(in[i], halves);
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
    Doubled();
    Mixed();
    Softer();
}
