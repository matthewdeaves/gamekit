/*
 * tune_data.h -- A bank and a tune small enough to reckon by hand; the format is
 * in src/core/tune.c. A wave here is one height all along, so that a sample is
 * the sum of what sounds: at full level 64 and -32, and a drum 10.
 */
#ifndef TUNE_DATA_H
#define TUNE_DATA_H

#include <string.h>

#define HITS 200                /* samples of the drum */
#define KEY  37                 /* C4 */
#define LOUD 128                /* accent: not one level less */
#define SOFT 128                /* in a 3, of the length: three levels less */
#define SHORT 64                /* and let go at half of it */

static const unsigned char kBankHead[] = {
    'T', 'B', 2, 1, 2, 2, 1, 1,         /* instruments, waves, drums, figures */
    255, 0, 0, 15, 255, 0, 0, 0, 0, 3, 1, 0,    /* there at once, gone at once */
    64, 1, 0, 8, 128, 2, 8, 2, 1, 3, 1, 0,      /* 4 levels a tick, 8 to end */
    0, 0, 0, HITS,
    1, 0, 1 + 3 * 8, 6, 1 + 3 * 8 + 3, 4, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0
};
static const unsigned char kTune[] = {
    'T', 'U', 2, 1, 3, 1, 2, 4, 2, 1, 12, 1,    /* steps of 4 and 2, bars of 12 */
    0, 0x00, 0, 0x11, 255, 0x20,        /* a voice a layer; the second softer */
    0, 1,
    0, 24, 0, 40, 0, 44, 0, 50, 0, 52,
    0, 12, 0, 0, 0, 0, 0, 54, 0, 0,
    0, 4, 16 + 9, 4,                    /* C, A minor */
    KEY | LOUD, 4, 0, 2, KEY, 2,
    KEY, 8,
    1 | LOUD, 8,
    KEY | LOUD, 4
};
static unsigned char sBankBytes[sizeof(kBankHead) + 2 * 256 + HITS];

static void Make_Bank(void)
{
    unsigned char *at = sBankBytes + sizeof(kBankHead);

    memcpy(sBankBytes, kBankHead, sizeof(kBankHead));
    memset(at, 64, 256);
    memset(at + 256, 256 - 32, 256);
    memset(at + 512, 10, HITS);
}

#endif
