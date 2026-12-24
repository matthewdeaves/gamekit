/* gk_time.c -- see gk_time.h. From FuseBots src/platform_posix.c bf49db3 and
 * main_posix.c. */
#include <SDL.h>
#include "gk_time.h"

unsigned long GkTime_Ticks(void)
{
    return (unsigned long)((Uint64)SDL_GetTicks() * GK_TICKS_A_SEC / 1000);
}

unsigned long GkTime_Ms(void)
{
    return SDL_GetTicks();
}

/* In two parts: the whole counter times a million overflows once a machine has
 * been up for five hours. */
unsigned long GkTime_Micros(void)
{
    Uint64 rate = SDL_GetPerformanceFrequency();
    Uint64 now = SDL_GetPerformanceCounter();

    return (unsigned long)(now / rate * 1000000 + now % rate * 1000000 / rate);
}
