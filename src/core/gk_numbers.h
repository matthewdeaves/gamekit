/* gk_numbers.h -- Numbers of the platform's that a game's rules and pages need too, which
 * know no machine. gk_tune.h, gk_time.h and gk_screen.h bring them. */
#ifndef GK_NUMBERS_H
#define GK_NUMBERS_H

#define GK_SILENCE (-1)         /* the piece of music that is none */
#define GK_TICKS_A_SEC 60       /* 60.15 on a Mac */

/* The large picture in 256 colours, the small one in 1 bit */
enum { GK_BIG_W = 640, GK_BIG_H = 480, GK_SMALL_W = 512, GK_SMALL_H = 320 };

#endif
