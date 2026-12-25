/*
 * gk_clock.h -- One time for all machines of a game: one of them tells how many
 * steps it has made, say every two seconds, and the others make theirs a little
 * shorter or longer until they agree.
 *
 *   GkClock_Open(&clock, 200, GkTime_Ms());        five steps a second
 *   when he tells:  GkClock_Apart(&clock, his_steps - my_steps);
 *   each pass:      for (n = 0; n < 3 && GkClock_Due(&clock, ms); n++) Step();
 */
#ifndef GK_CLOCK_H
#define GK_CLOCK_H

typedef struct {
    short step, now;            /* ms: a step, and the one that runs now */
    long ahead;                 /* ms that the other clock is ahead of ours */
    unsigned long begun;        /* when the step that runs now did */
} GkClock;

/* The first step ends so many ms from now. */
void GkClock_Open(GkClock *c, short step, unsigned long ms);

/* The other is so many steps ahead of us, or behind us below 0. He who is very
 * far off, just come perhaps, sets his own steps instead and calls this with 0. */
void GkClock_Apart(GkClock *c, long steps);

/* 1: a step is over, make it and ask again. A machine held up for longer than
 * ten steps lets go of that time. */
int GkClock_Due(GkClock *c, unsigned long ms);

/* How much of the step that runs now is over, 0 to 256: to draw in between. */
short GkClock_Part(const GkClock *c, unsigned long ms);

#endif
