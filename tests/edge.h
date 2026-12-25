/* edge.h -- Memory after whose end nothing may be touched, not even to read. */
#ifndef EDGE_H
#define EDGE_H

#ifndef SIMULATED
#include <stdlib.h>
#include <sys/mman.h>
#include <unistd.h>
#endif

/* `size` bytes with a forbidden page after them, or with the end of the simulator's
 * memory */
static unsigned char *Up_To_The_Edge(size_t size)
{
#ifdef SIMULATED
    return (unsigned char *)SIM_END - size;
#else
    size_t page = (size_t)sysconf(_SC_PAGESIZE), room = (size / page + 1) * page;
    char *all = (char *)mmap(NULL, room + page, PROT_READ | PROT_WRITE,
                             MAP_PRIVATE | MAP_ANON, -1, 0);

    if (all == MAP_FAILED || mprotect(all + room, page, PROT_NONE)) abort();
    return (unsigned char *)all + room - size;
#endif
}

#endif
