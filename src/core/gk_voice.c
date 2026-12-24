/* gk_voice.c -- see gk_voice.h. From Deep Ping mac/sound.c eb48e4a. */
#include "gk_voice.h"

short GkVoice_Take(GkVoice *v, short n, short rank, unsigned long now,
                   unsigned long ticks)
{
    short i, best = 0;

    for (i = 0; i < n; i++) {
        /* mull-ignore-next: cxx_assign_const, below all ranks */
        if ((long)(v[i].end - now) <= 0) v[i].rank = -1;
        if (v[i].rank < v[best].rank
            || (v[i].rank == v[best].rank
                && (long)(v[i].end - v[best].end) < 0)) best = i;
    }
    if (n <= 0 || v[best].rank > rank) return -1;
    v[best].rank = rank;
    v[best].end = now + ticks;
    return best;
}
