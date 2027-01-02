/* test_record.c -- Settings that are kept: whole, or as new. */
#include <string.h>
#include "check.h"
#include "gk_file.h"
#include "gk_record.h"

static const GkNumbers kOf[] = { { 1, 0, 1, 1 }, { 3, 2, 500, 7 }, { 1, 0, 65535U, 0 }, { 0, 0, 0, 0 } };
static const GkRecord kOurs = { "Ours", 3, kOf };
static unsigned char sDisk[600];
static long sLong;
static int sFull;

long GkFile_Read(const char *name, void *bytes, long size)
{
    const long n = size < sLong ? size : sLong;

    CHECK(!strcmp(name, "Ours"));
    memcpy(bytes, sDisk, (size_t)n);
    return n;
}

int GkFile_Write(const char *name, const void *bytes, long size)
{
    CHECK(!strcmp(name, "Ours"));
    if (sFull) return 0;
    memcpy(sDisk, bytes, (size_t)size);
    sLong = size;
    return 1;
}

/* As a new game has them */
static int New(const GkRecord *r)
{
    static const unsigned short kStart[6] = { 1, 7, 7, 7, 0, 0xBEEF };
    unsigned short got[6] = { 9, 9, 9, 9, 9, 0xBEEF };

    return !GkRecord_Read(r, got, 5) && !memcmp(got, kStart, sizeof(got));
}

static void Kept(void)
{
    static const unsigned short kMine[5] = { 0, 2, 500, 258, 65535U };
    static const unsigned char kBytes[14] = { 0, 3, 7, 233, 0, 0, 0, 2, 1, 244, 1, 2, 255, 255 };
    unsigned short got[5];

    CHECK(GkRecord_Write(&kOurs, GK_NUMBERS(kMine)) && sLong == 14);
    CHECK(!memcmp(sDisk, kBytes, 14));
    CHECK(GkRecord_Read(&kOurs, GK_NUMBERS(got)) && !memcmp(got, kMine, sizeof(got)));
    sFull = 1;
    CHECK(!GkRecord_Write(&kOurs, GK_NUMBERS(kMine)));
    sFull = 0;
}

/* Any byte that is another, any other length, any other version: as new. */
static void Damaged(void)
{
    GkRecord other = kOurs;
    long i, whole = sLong;

    for (i = 0; i < whole; i++) {
        sDisk[i] ^= 4;
        CHECK(New(&kOurs));
        sDisk[i] ^= 4;
    }
    for (sLong = 0; sLong < whole; sLong++) CHECK(New(&kOurs));
    sLong = whole + 1;
    CHECK(New(&kOurs));
    sLong = whole;
    other.version = 4;
    CHECK(New(&other));
    sDisk[4] = sDisk[7];                /* two that changed places */
    sDisk[7] = 0;
    CHECK(New(&kOurs));
}

/* Whole, but not what the game can use */
static void Out_Of_Limits(void)
{
    static const unsigned short kWrong[5] = { 2, 1, 501, 300, 12 }, kSeen[5] = { 1, 7, 7, 300, 12 };
    unsigned short got[5];

    CHECK(GkRecord_Write(&kOurs, GK_NUMBERS(kWrong)) && GkRecord_Read(&kOurs, GK_NUMBERS(got)));
    CHECK(!memcmp(got, kSeen, sizeof(got)));
}

static void Largest(void)
{
    static const GkNumbers kAll[2] = { { GK_RECORD_MOST, 0, 9999, 5 }, { 0, 0, 0, 0 } };
    static const GkRecord kLarge = { "Ours", 1, kAll };
    unsigned short out[GK_RECORD_MOST], got[GK_RECORD_MOST];
    int i;

    for (i = 0; i < GK_RECORD_MOST; i++) out[i] = (unsigned short)(i * 39);
    CHECK(GkRecord_Write(&kLarge, GK_NUMBERS(out)) && GkRecord_Read(&kLarge, GK_NUMBERS(got)) && !memcmp(out, got, sizeof(got)));
}

/* The rows say another count than the array has: nothing is written behind it, and nothing
 * is ever saved, which the game sees at its first try. */
static void Do_Not_Fit(void)
{
    static const GkNumbers kMany[2] = { { GK_RECORD_MOST + 1, 0, 9, 5 }, { 0, 0, 0, 0 } };
    static const GkRecord kTooMany = { "Ours", 1, kMany };
    unsigned short got[GK_RECORD_MOST + 1];

    sLong = 0;
    got[3] = got[6] = 99;
    CHECK(!GkRecord_Read(&kOurs, got, 3) && got[2] == 7 && got[3] == 99);
    CHECK(!GkRecord_Read(&kOurs, got, 6) && got[4] == 0 && got[6] == 99);
    CHECK(!GkRecord_Write(&kOurs, got, 4) && !GkRecord_Write(&kOurs, got, 6) && sLong == 0);
    CHECK(!GkRecord_Read(&kTooMany, GK_NUMBERS(got)) && got[GK_RECORD_MOST] == 5);
    CHECK(!GkRecord_Write(&kTooMany, GK_NUMBERS(got)) && sLong == 0);
}

TESTS(Record)
{
    CHECK(New(&kOurs));
    Kept();
    Damaged();
    Out_Of_Limits();
    Largest();
    Do_Not_Fit();
}
