/*
 * gk_moment.h -- What is shown for a time, a splash, a card, a notice: counted from its first
 * whole picture, and never so fast that a slow Mac leaves out a part of it. Of gk_extra.
 */
#ifndef GK_MOMENT_H
#define GK_MOMENT_H

typedef struct { unsigned long last; short left, seen; } GkMoment;      /* all 0: it is over */

/* So many ticks from the picture on that comes next. */
void GkMoment_Begin(GkMoment *m, short ticks);
/* Once after each picture of it, with GkTime_Ticks: the ticks that are left, 0: it is over.
 * After the first picture all are left; then one picture takes off at most `most`, so that
 * whatever moves on the card moves on by no more. */
short GkMoment_Left(GkMoment *m, unsigned long now, short most);

#endif
