/*
 * gk_clock.c -- see gk_clock.h. After Midnight Freight src/session/session.c
 * f835504. It pulls by a share of what is wrong and not by a fixed amount: an
 * emulated SE on a busy PC went 15 % slow, and 5 % never caught that up.
 */
#include "gk_clock.h"

#define SHARE 4                 /* of what is wrong, made good in one step */

void GkClock_Open(GkClock *c, short step, unsigned long ms)
{
    c->step = c->now = step;
    c->ahead = 0;
    c->begun = ms;
}

void GkClock_Apart(GkClock *c, long steps)
{
    c->ahead = steps * c->step;
}

/* At most three tenths of a step, which nobody sees */
static short Pull(const GkClock *c)
{
    const short most = (short)(c->step * 3L / 10);
    const long pull = c->ahead / SHARE;

    if (pull > most) return most;               /* mull-ignore: cxx_gt_to_ge, equal is equal */
    if (pull < -most) return (short)-most;      /* mull-ignore: cxx_lt_to_le, equal is equal */
    return (short)pull;
}

int GkClock_Due(GkClock *c, unsigned long ms)
{
    if (ms - c->begun < (unsigned long)c->now) return 0;
    if (ms - c->begun > 10UL * (unsigned long)c->step) c->begun = ms - (unsigned long)c->now;
    c->begun += (unsigned long)c->now;
    c->ahead -= c->step - c->now;
    c->now = (short)(c->step - Pull(c));
    return 1;
}

short GkClock_Part(const GkClock *c, unsigned long ms)
{
    const unsigned long gone = ms - c->begun, all = (unsigned long)c->now;

    return (short)(gone < all ? gone * 256 / all : 256);        /* mull-ignore: cxx_lt_to_le, equal is equal */
}
