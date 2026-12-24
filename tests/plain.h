/* plain.h -- The slow, plain reference for what draws: one pixel; and memory
 * after whose end nothing may be touched, not even to read. */
#ifndef PLAIN_H
#define PLAIN_H

#include "gk_pic.h"
#ifndef SIMULATED
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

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

/* `size` bytes with a forbidden page after them; the simulator, which stops
 * at odd addresses instead, has a plain array. */
static unsigned char *Up_To_The_Edge(size_t size)
{
#ifdef SIMULATED
    static short array[600];

    (void)size;
    return (unsigned char *)array;
#else
    size_t page = (size_t)sysconf(_SC_PAGESIZE), room = (size / page + 1) * page;
    char *all = (char *)mmap(NULL, room + page, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANON, -1, 0);

    if (all == MAP_FAILED || mprotect(all + room, page, PROT_NONE)) abort();
    return (unsigned char *)all + room - size;
#endif
}

#endif
