/* gk_moment.c -- see gk_moment.h. Out of FuseBots, whose card after a round no Mac of 16 MHz
 * showed: its time was over before its first picture was drawn. */
#include "gk_moment.h"

void GkMoment_Begin(GkMoment *m, short ticks)
{
    m->left = ticks;
    m->seen = 0;
}

short GkMoment_Left(GkMoment *m, unsigned long now, short most)
{
    const unsigned long gone = m->seen ? now - m->last : 0;
    /* mull-ignore-next: cxx_lt_to_le, equal is equal */
    const short step = (short)(gone < (unsigned long)most ? gone : (unsigned long)most);

    m->seen = 1;
    m->last = now;
    m->left = (short)(m->left > step ? m->left - step : 0);       /* mull-ignore: cxx_gt_to_ge, 0 is 0 */
    return m->left;
}
