/* plain.h -- The slow, plain reference for what draws: one pixel. */
#ifndef PLAIN_H
#define PLAIN_H

#include "gk_pic.h"
#include "edge.h"

static void Dot(const GkPic *p, int x, int y, int colour)
{
    unsigned char *at = p->bits + y * p->rowBytes, bit;

    if (x < 0 || y < 0 || x >= p->w || y >= p->h) return;
    if (p->deep) {
        at[x] = (unsigned char)colour;
        return;
    }
    bit = (unsigned char)(0x80 >> (x & 7));
    at += x >> 3;
    *at = (unsigned char)(colour ? *at | bit : *at & ~bit);
}

/* From the first byte of a picture to its last: a part of another has no more of its
 * last row than its own width, in whole words. */
static int All_Of(const GkPic *p)
{
    return (p->h - 1) * p->rowBytes + (p->deep ? (p->w + 1) / 2 : (p->w + 15) / 16) * 2;
}

#endif
