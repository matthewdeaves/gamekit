/* chord.h -- For tune.c and the studio: the steps of a figure in half tones over
 * the root of a triad, major and minor; and the levels taken off a note: plain,
 * accent, soft, and both: a ghost. */
#ifndef CHORD_H
#define CHORD_H

static const signed char kChord[2][5] = { { 0, 4, 6, 7, 10 }, { 0, 3, 6, 7, 10 } };
static const unsigned char kTouch[4] = { 1, 0, 3, 5 };

#endif
