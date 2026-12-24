/* gk_time.c -- see gk_time.h. From FuseBots src/platform_posix.c bf49db3 and
 * main_posix.c. */
#include <SDL.h>
#include "gk_time.h"

/* In two parts: the whole counter times a million overflows once a machine has
 * been up for five hours. All from this one: SDL_GetTicks() begins again at 0
 * after 49 days, where an unsigned long of 64 bits does not. */
static unsigned long Clock(Uint64 a_second)
{
    Uint64 rate = SDL_GetPerformanceFrequency();
    Uint64 now = SDL_GetPerformanceCounter();

    return (unsigned long)(now / rate * a_second + now % rate * a_second / rate);
}

unsigned long GkTime_Ticks(void) { return Clock(GK_TICKS_A_SEC); }
unsigned long GkTime_Ms(void) { return Clock(1000); }
unsigned long GkTime_Micros(void) { return Clock(1000000); }
